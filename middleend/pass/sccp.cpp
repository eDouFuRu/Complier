#include <middleend/pass/sccp.h>

#include <middleend/module/ir_block.h>
#include <middleend/module/ir_function.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>
#include <middleend/pass/remove_unreachable.h>

#include <algorithm>
#include <cstdint>
#include <deque>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ME
{
    namespace
    {
        static bool isReg(const Operand* op) { return op && op->getType() == OperandType::REG; }
        static bool isImmI32(const Operand* op) { return op && op->getType() == OperandType::IMMEI32; }
        static bool isImmF32(const Operand* op) { return op && op->getType() == OperandType::IMMEF32; }

        static Instruction* getTerminator(Block& b)
        {
            for (auto it = b.insts.rbegin(); it != b.insts.rend(); ++it)
            {
                if ((*it)->isTerminator()) return *it;
            }
            return nullptr;
        }

        enum class LatticeKind
        {
            UNDEF,
            CONST,
            OVERDEF,
        };

        struct LatticeVal
        {
            LatticeKind kind{LatticeKind::UNDEF};
            Operand*    c{nullptr};
        };

        static bool latticeEq(const LatticeVal& a, const LatticeVal& b)
        {
            if (a.kind != b.kind) return false;
            if (a.kind != LatticeKind::CONST) return true;
            // Compare constant by text; operands are factory-singletons for immediates.
            return a.c && b.c && a.c->toString() == b.c->toString() && a.c->getType() == b.c->getType();
        }

        static LatticeVal meet(const LatticeVal& a, const LatticeVal& b)
        {
            if (a.kind == LatticeKind::OVERDEF || b.kind == LatticeKind::OVERDEF) return {LatticeKind::OVERDEF, nullptr};
            if (a.kind == LatticeKind::UNDEF) return b;
            if (b.kind == LatticeKind::UNDEF) return a;
            // CONST vs CONST
            if (a.c && b.c && a.c->toString() == b.c->toString() && a.c->getType() == b.c->getType()) return a;
            return {LatticeKind::OVERDEF, nullptr};
        }

        static LatticeVal getVal(Operand* op, std::unordered_map<size_t, LatticeVal>& vals)
        {
            if (!op) return {LatticeKind::UNDEF, nullptr};
            if (isImmI32(op) || isImmF32(op)) return {LatticeKind::CONST, op};
            if (!isReg(op)) return {LatticeKind::OVERDEF, nullptr};
            auto it = vals.find(op->getRegNum());
            if (it == vals.end()) return {LatticeKind::UNDEF, nullptr};
            return it->second;
        }

        static Operand* defRegOperand(Instruction* inst)
        {
            if (!inst) return nullptr;
            if (auto* a = dynamic_cast<ArithmeticInst*>(inst)) return a->res;
            switch (inst->opcode)
            {
                case Operator::ICMP: return static_cast<IcmpInst*>(inst)->res;
                case Operator::FCMP: return static_cast<FcmpInst*>(inst)->res;
                case Operator::ZEXT: return static_cast<ZextInst*>(inst)->dest;
                case Operator::SITOFP: return static_cast<SI2FPInst*>(inst)->dest;
                case Operator::FPTOSI: return static_cast<FP2SIInst*>(inst)->dest;
                case Operator::GETELEMENTPTR: return static_cast<GEPInst*>(inst)->res;
                case Operator::PHI: return static_cast<PhiInst*>(inst)->res;
                case Operator::LOAD: return static_cast<LoadInst*>(inst)->res;
                case Operator::CALL: return static_cast<CallInst*>(inst)->res;
                case Operator::ALLOCA: return static_cast<AllocaInst*>(inst)->res;
                default: return nullptr;
            }
        }

        static std::optional<int> asI32Const(const LatticeVal& v)
        {
            if (v.kind != LatticeKind::CONST || !v.c) return std::nullopt;
            if (v.c->getType() != OperandType::IMMEI32) return std::nullopt;
            return static_cast<ImmeI32Operand*>(v.c)->value;
        }

        static std::optional<float> asF32Const(const LatticeVal& v)
        {
            if (v.kind != LatticeKind::CONST || !v.c) return std::nullopt;
            if (v.c->getType() != OperandType::IMMEF32) return std::nullopt;
            return static_cast<ImmeF32Operand*>(v.c)->value;
        }

        static LatticeVal evalArithmetic(ArithmeticInst* a,
            std::unordered_map<size_t, LatticeVal>& vals)
        {
            auto lv = getVal(a->lhs, vals);
            auto rv = getVal(a->rhs, vals);

            if (lv.kind == LatticeKind::OVERDEF || rv.kind == LatticeKind::OVERDEF) return {LatticeKind::OVERDEF, nullptr};
            if (lv.kind == LatticeKind::UNDEF || rv.kind == LatticeKind::UNDEF) return {LatticeKind::UNDEF, nullptr};

            // both CONST
            if (a->dt == DataType::I32 || a->dt == DataType::I1)
            {
                auto li = asI32Const(lv);
                auto ri = asI32Const(rv);
                if (!li || !ri) return {LatticeKind::OVERDEF, nullptr};
                int x = *li;
                int y = *ri;
                switch (a->opcode)
                {
                    case Operator::ADD: return {LatticeKind::CONST, getImmeI32Operand(x + y)};
                    case Operator::SUB: return {LatticeKind::CONST, getImmeI32Operand(x - y)};
                    case Operator::MUL: return {LatticeKind::CONST, getImmeI32Operand(x * y)};
                    case Operator::DIV: return {LatticeKind::OVERDEF, nullptr}; // avoid div-by-zero folding
                    case Operator::MOD: return {LatticeKind::OVERDEF, nullptr};
                    case Operator::BITAND: return {LatticeKind::CONST, getImmeI32Operand(x & y)};
                    case Operator::BITXOR: return {LatticeKind::CONST, getImmeI32Operand(x ^ y)};
                    case Operator::SHL: return {LatticeKind::CONST, getImmeI32Operand(x << y)};
                    case Operator::ASHR: return {LatticeKind::CONST, getImmeI32Operand(x >> y)};
                    case Operator::LSHR: return {LatticeKind::CONST, getImmeI32Operand(static_cast<unsigned>(x) >> y)};
                    default: return {LatticeKind::OVERDEF, nullptr};
                }
            }
            if (a->dt == DataType::F32)
            {
                auto lf = asF32Const(lv);
                auto rf = asF32Const(rv);
                if (!lf || !rf) return {LatticeKind::OVERDEF, nullptr};
                float x = *lf;
                float y = *rf;
                switch (a->opcode)
                {
                    case Operator::FADD: return {LatticeKind::CONST, getImmeF32Operand(x + y)};
                    case Operator::FSUB: return {LatticeKind::CONST, getImmeF32Operand(x - y)};
                    case Operator::FMUL: return {LatticeKind::CONST, getImmeF32Operand(x * y)};
                    case Operator::FDIV: return {LatticeKind::OVERDEF, nullptr};
                    default: return {LatticeKind::OVERDEF, nullptr};
                }
            }
            return {LatticeKind::OVERDEF, nullptr};
        }

        static LatticeVal evalIcmp(IcmpInst* i, std::unordered_map<size_t, LatticeVal>& vals)
        {
            auto lv = getVal(i->lhs, vals);
            auto rv = getVal(i->rhs, vals);
            if (lv.kind == LatticeKind::OVERDEF || rv.kind == LatticeKind::OVERDEF) return {LatticeKind::OVERDEF, nullptr};
            if (lv.kind == LatticeKind::UNDEF || rv.kind == LatticeKind::UNDEF) return {LatticeKind::UNDEF, nullptr};
            auto li = asI32Const(lv);
            auto ri = asI32Const(rv);
            if (!li || !ri) return {LatticeKind::OVERDEF, nullptr};

            bool res = false;
            switch (i->cond)
            {
                case ICmpOp::EQ: res = (*li == *ri); break;
                case ICmpOp::NE: res = (*li != *ri); break;
                case ICmpOp::SGT: res = (*li > *ri); break;
                case ICmpOp::SGE: res = (*li >= *ri); break;
                case ICmpOp::SLT: res = (*li < *ri); break;
                case ICmpOp::SLE: res = (*li <= *ri); break;
                default: return {LatticeKind::OVERDEF, nullptr};
            }
            return {LatticeKind::CONST, getImmeI32Operand(res ? 1 : 0)};
        }

        static LatticeVal evalZext(ZextInst* z, std::unordered_map<size_t, LatticeVal>& vals)
        {
            auto sv = getVal(z->src, vals);
            if (sv.kind != LatticeKind::CONST) return sv.kind == LatticeKind::OVERDEF ? LatticeVal{LatticeKind::OVERDEF, nullptr}
                                                                                      : LatticeVal{LatticeKind::UNDEF, nullptr};
            auto si = asI32Const(sv);
            if (!si) return {LatticeKind::OVERDEF, nullptr};
            return {LatticeKind::CONST, getImmeI32Operand(*si)};
        }

        static LatticeVal evalPhi(PhiInst* phi, size_t curBlockId, std::unordered_map<size_t, LatticeVal>& vals,
            const std::unordered_set<size_t>& reachableBlocks,
            const std::unordered_map<size_t, std::unordered_set<size_t>>& preds)
        {
            LatticeVal acc{LatticeKind::UNDEF, nullptr};
            // Only consider incoming from reachable predecessors.
            for (auto& [lblOp, valOp] : phi->incomingVals)
            {
                auto* lbl = dynamic_cast<LabelOperand*>(lblOp);
                if (!lbl) continue;
                size_t predId = lbl->lnum;
                if (reachableBlocks.find(predId) == reachableBlocks.end()) continue;
                auto pit = preds.find(curBlockId);
                if (pit != preds.end() && pit->second.find(predId) == pit->second.end()) continue;

                acc = meet(acc, getVal(valOp, vals));
                if (acc.kind == LatticeKind::OVERDEF) return acc;
            }
            return acc;
        }

        static void buildUseLists(Function& function,
            std::unordered_map<size_t, std::vector<Instruction*>>& users)
        {
            auto addUse = [&](Operand* op, Instruction* inst) {
                if (!isReg(op)) return;
                users[op->getRegNum()].push_back(inst);
            };

            for (auto& [bid, b] : function.blocks)
            {
                (void)bid;
                for (auto* inst : b->insts)
                {
                    if (auto* a = dynamic_cast<ArithmeticInst*>(inst))
                    {
                        addUse(a->lhs, inst);
                        addUse(a->rhs, inst);
                        continue;
                    }

                    switch (inst->opcode)
                    {
                        case Operator::LOAD:
                        {
                            auto* i = static_cast<LoadInst*>(inst);
                            addUse(i->ptr, inst);
                            break;
                        }
                        case Operator::STORE:
                        {
                            auto* i = static_cast<StoreInst*>(inst);
                            addUse(i->val, inst);
                            addUse(i->ptr, inst);
                            break;
                        }
                        case Operator::ICMP:
                        {
                            auto* i = static_cast<IcmpInst*>(inst);
                            addUse(i->lhs, inst);
                            addUse(i->rhs, inst);
                            break;
                        }
                        case Operator::FCMP:
                        {
                            auto* i = static_cast<FcmpInst*>(inst);
                            addUse(i->lhs, inst);
                            addUse(i->rhs, inst);
                            break;
                        }
                        case Operator::BR_COND:
                        {
                            auto* i = static_cast<BrCondInst*>(inst);
                            addUse(i->cond, inst);
                            break;
                        }
                        case Operator::CALL:
                        {
                            auto* i = static_cast<CallInst*>(inst);
                            for (auto& [t, a] : i->args)
                            {
                                (void)t;
                                addUse(a, inst);
                            }
                            break;
                        }
                        case Operator::RET:
                        {
                            auto* i = static_cast<RetInst*>(inst);
                            if (i->res) addUse(i->res, inst);
                            break;
                        }
                        case Operator::GETELEMENTPTR:
                        {
                            auto* i = static_cast<GEPInst*>(inst);
                            addUse(i->basePtr, inst);
                            for (auto* idx : i->idxs) addUse(idx, inst);
                            break;
                        }
                        case Operator::SITOFP:
                        {
                            auto* i = static_cast<SI2FPInst*>(inst);
                            addUse(i->src, inst);
                            break;
                        }
                        case Operator::FPTOSI:
                        {
                            auto* i = static_cast<FP2SIInst*>(inst);
                            addUse(i->src, inst);
                            break;
                        }
                        case Operator::ZEXT:
                        {
                            auto* i = static_cast<ZextInst*>(inst);
                            addUse(i->src, inst);
                            break;
                        }
                        case Operator::PHI:
                        {
                            auto* i = static_cast<PhiInst*>(inst);
                            for (auto& [lbl, val] : i->incomingVals)
                            {
                                (void)lbl;
                                addUse(val, inst);
                            }
                            break;
                        }
                        default: break;
                    }
                }
            }
        }

        static void dropPhiIncomingFromPred(Block& succ, size_t predLabel)
        {
            auto* predLblOp = getLabelOperand(predLabel);
            for (auto it = succ.insts.begin(); it != succ.insts.end(); ++it)
            {
                if ((*it)->opcode != Operator::PHI) break;
                auto* phi = static_cast<PhiInst*>(*it);
                auto  inIt = phi->incomingVals.find(predLblOp);
                if (inIt != phi->incomingVals.end()) phi->incomingVals.erase(inIt);
            }
        }

        static void cleanupPhiIncoming(Function& func)
        {
            std::unordered_set<size_t> existing;
            for (auto& [bid, b] : func.blocks)
            {
                (void)b;
                existing.insert(bid);
            }

            for (auto& [bid, b] : func.blocks)
            {
                (void)bid;
                for (auto it = b->insts.begin(); it != b->insts.end();)
                {
                    if ((*it)->opcode != Operator::PHI) break;
                    auto* phi = static_cast<PhiInst*>(*it);
                    for (auto inIt = phi->incomingVals.begin(); inIt != phi->incomingVals.end();)
                    {
                        auto* lbl = dynamic_cast<LabelOperand*>(inIt->first);
                        if (!lbl || existing.find(lbl->lnum) == existing.end())
                        {
                            inIt = phi->incomingVals.erase(inIt);
                            continue;
                        }
                        ++inIt;
                    }
                    ++it;
                }
            }
        }

        static Operand* resolveConstOp(Operand* op, std::unordered_map<size_t, LatticeVal>& vals)
        {
            if (!isReg(op)) return op;
            auto it = vals.find(op->getRegNum());
            if (it == vals.end()) return op;
            if (it->second.kind != LatticeKind::CONST || !it->second.c) return op;
            return it->second.c;
        }

        static void rewriteOperandsInInst(Instruction* inst, std::unordered_map<size_t, LatticeVal>& vals)
        {
            auto rewrite = [&](Operand*& op) {
                if (!isReg(op)) return;
                op = resolveConstOp(op, vals);
            };

            if (auto* a = dynamic_cast<ArithmeticInst*>(inst))
            {
                rewrite(a->lhs);
                rewrite(a->rhs);
                return;
            }

            switch (inst->opcode)
            {
                case Operator::LOAD:
                {
                    auto* i = static_cast<LoadInst*>(inst);
                    rewrite(i->ptr);
                    break;
                }
                case Operator::STORE:
                {
                    auto* i = static_cast<StoreInst*>(inst);
                    rewrite(i->val);
                    rewrite(i->ptr);
                    break;
                }
                case Operator::ICMP:
                {
                    auto* i = static_cast<IcmpInst*>(inst);
                    rewrite(i->lhs);
                    rewrite(i->rhs);
                    break;
                }
                case Operator::FCMP:
                {
                    auto* i = static_cast<FcmpInst*>(inst);
                    rewrite(i->lhs);
                    rewrite(i->rhs);
                    break;
                }
                case Operator::BR_COND:
                {
                    auto* i = static_cast<BrCondInst*>(inst);
                    rewrite(i->cond);
                    break;
                }
                case Operator::CALL:
                {
                    auto* i = static_cast<CallInst*>(inst);
                    for (auto& [t, a] : i->args)
                    {
                        (void)t;
                        rewrite(a);
                    }
                    break;
                }
                case Operator::RET:
                {
                    auto* i = static_cast<RetInst*>(inst);
                    if (i->res) rewrite(i->res);
                    break;
                }
                case Operator::GETELEMENTPTR:
                {
                    auto* i = static_cast<GEPInst*>(inst);
                    rewrite(i->basePtr);
                    for (auto*& idx : i->idxs) rewrite(idx);
                    break;
                }
                case Operator::SITOFP:
                {
                    auto* i = static_cast<SI2FPInst*>(inst);
                    rewrite(i->src);
                    break;
                }
                case Operator::FPTOSI:
                {
                    auto* i = static_cast<FP2SIInst*>(inst);
                    rewrite(i->src);
                    break;
                }
                case Operator::ZEXT:
                {
                    auto* i = static_cast<ZextInst*>(inst);
                    rewrite(i->src);
                    break;
                }
                case Operator::PHI:
                {
                    auto* i = static_cast<PhiInst*>(inst);
                    for (auto& [lbl, val] : i->incomingVals)
                    {
                        (void)lbl;
                        Operand*& v = val;
                        rewrite(v);
                    }
                    break;
                }
                default: break;
            }
        }

        static bool foldConstBrInBlock(Function& function, size_t bid, Block& b, std::vector<Instruction*>& trash)
        {
            Instruction* term = getTerminator(b);
            if (!term || term->opcode != Operator::BR_COND) return false;
            auto* br = static_cast<BrCondInst*>(term);

            if (!isImmI32(br->cond)) return false;
            auto* t = dynamic_cast<LabelOperand*>(br->trueTar);
            auto* f = dynamic_cast<LabelOperand*>(br->falseTar);
            if (!t || !f) return false;

            int  ci   = static_cast<ImmeI32Operand*>(br->cond)->value;
            bool take = (ci != 0);
            size_t keep = take ? t->lnum : f->lnum;
            size_t drop = take ? f->lnum : t->lnum;

            // Never fold into an undefined label.
            if (!function.getBlock(keep)) return false;

            if (auto* dropBlock = function.getBlock(drop)) dropPhiIncomingFromPred(*dropBlock, bid);

            auto it = std::find(b.insts.begin(), b.insts.end(), term);
            if (it == b.insts.end()) return false;

            // Replace but defer delete: old terminator may still be referenced in worklists.
            *it = new BrUncondInst(getLabelOperand(keep));
            trash.push_back(term);
            return true;
        }

    }  // namespace

    void SCCPPass::runOnFunction(Function& function)
    {
        auto* cfg = Analysis::AM.get<Analysis::CFG>(function);
        if (!cfg) return;

        // Instructions removed/replaced during the pass are deleted at the end to avoid
        // dangling pointers in use-lists / worklists.
        std::vector<Instruction*> trash;

        // Instruction -> parent block id mapping (used to filter unreachable evaluation).
        std::unordered_map<Instruction*, size_t> inst2block;
        inst2block.reserve(function.blocks.size() * 64);
        for (auto& [bid, b] : function.blocks)
        {
            for (auto* inst : b->insts) inst2block[inst] = bid;
        }

        std::unordered_map<size_t, std::vector<Instruction*>> users;
        users.reserve(function.getMaxReg() + 1);
        buildUseLists(function, users);

        std::unordered_map<size_t, LatticeVal> vals;
        vals.reserve(function.getMaxReg() + 1);

        // Function arguments have no defining instruction in the body.
        // Treat them as overdefined (unknown at compile-time), otherwise they stay UNDEF and
        // can incorrectly collapse expressions (e.g., meet(UNDEF, CONST) => CONST).
        if (function.funcDef)
        {
            for (auto& [t, op] : function.funcDef->argRegs)
            {
                (void)t;
                if (!isReg(op)) continue;
                vals[op->getRegNum()] = {LatticeKind::OVERDEF, nullptr};
            }
        }

        // Reachable blocks (by SCCP reasoning).
        std::unordered_set<size_t> reachable;
        reachable.reserve(function.blocks.size());

        std::deque<size_t>       blockWork;
        std::deque<Instruction*> instWork;

        auto enqueuePhiOfBlock = [&](size_t bid) {
            auto it = function.blocks.find(bid);
            if (it == function.blocks.end()) return;
            for (auto* inst : it->second->insts)
            {
                if (inst->opcode != Operator::PHI) break;
                instWork.push_back(inst);
            }
        };

        auto markBlock = [&](size_t bid) {
            if (reachable.insert(bid).second)
            {
                blockWork.push_back(bid);
            }
        };

        markBlock(0);

        // Precompute preds set from current CFG.
        std::unordered_map<size_t, std::unordered_set<size_t>> preds;
        for (size_t b = 0; b < cfg->invG_id.size(); ++b)
        {
            for (size_t p : cfg->invG_id[b]) preds[b].insert(p);
        }

        auto enqueueUsers = [&](size_t reg) {
            auto it = users.find(reg);
            if (it == users.end()) return;
            for (auto* u : it->second) instWork.push_back(u);
        };

        auto updateVal = [&](size_t reg, const LatticeVal& nv) {
            auto it = vals.find(reg);
            if (it == vals.end())
            {
                vals.emplace(reg, nv);
                enqueueUsers(reg);
                return;
            }
            if (!latticeEq(it->second, nv))
            {
                it->second = nv;
                enqueueUsers(reg);
            }
        };

        auto evalInst = [&](Instruction* inst, size_t bid) {
            Operand* def = defRegOperand(inst);
            if (!def || !isReg(def))
            {
                // Still may drive reachability if it's a terminator.
                return;
            }
            size_t reg = def->getRegNum();

            if (auto* a = dynamic_cast<ArithmeticInst*>(inst))
            {
                updateVal(reg, evalArithmetic(a, vals));
                return;
            }

            switch (inst->opcode)
            {
                case Operator::ICMP:
                {
                    auto* i = static_cast<IcmpInst*>(inst);
                    updateVal(reg, evalIcmp(i, vals));
                    break;
                }
                case Operator::ZEXT:
                {
                    auto* z = static_cast<ZextInst*>(inst);
                    updateVal(reg, evalZext(z, vals));
                    break;
                }
                case Operator::PHI:
                {
                    auto* p = static_cast<PhiInst*>(inst);
                    updateVal(reg, evalPhi(p, bid, vals, reachable, preds));
                    break;
                }
                case Operator::LOAD:
                case Operator::CALL:
                case Operator::GETELEMENTPTR:
                case Operator::SITOFP:
                case Operator::FPTOSI:
                case Operator::FCMP:
                case Operator::ALLOCA:
                {
                    // Conservative: treat as overdefined.
                    updateVal(reg, {LatticeKind::OVERDEF, nullptr});
                    break;
                }
                default: break;
            }
        };

        auto processTerminator = [&](size_t bid, Block& b) {
            Instruction* term = getTerminator(b);
            if (!term) return;
            if (term->opcode == Operator::BR_UNCOND)
            {
                auto* br = static_cast<BrUncondInst*>(term);
                if (auto* t = dynamic_cast<LabelOperand*>(br->target))
                {
                    markBlock(t->lnum);
                    // New executable edge bid -> t
                    enqueuePhiOfBlock(t->lnum);
                }
                return;
            }
            if (term->opcode == Operator::BR_COND)
            {
                auto* br = static_cast<BrCondInst*>(term);
                // Try fold condition.
                LatticeVal cv = getVal(br->cond, vals);
                if (auto ci = asI32Const(cv))
                {
                    // non-zero => true
                    size_t keep = 0;
                    auto* t = dynamic_cast<LabelOperand*>(br->trueTar);
                    auto* f = dynamic_cast<LabelOperand*>(br->falseTar);
                    if (!t || !f) return;
                    if (*ci != 0)
                    {
                        keep = t->lnum;
                    }
                    else
                    {
                        keep = f->lnum;
                    }

                    // SCCP analysis phase: only mark the executable edge.
                    // Do NOT mutate IR here (the condition can later become OVERDEF when new
                    // predecessors become reachable, e.g., at loop headers).
                    markBlock(keep);
                    // New executable edge bid -> keep
                    enqueuePhiOfBlock(keep);
                    return;
                }

                // Unknown => both reachable.
                if (auto* t = dynamic_cast<LabelOperand*>(br->trueTar))
                {
                    markBlock(t->lnum);
                    enqueuePhiOfBlock(t->lnum);
                }
                if (auto* f = dynamic_cast<LabelOperand*>(br->falseTar))
                {
                    markBlock(f->lnum);
                    enqueuePhiOfBlock(f->lnum);
                }
                return;
            }
        };

        // Main loop.
        while (!blockWork.empty() || !instWork.empty())
        {
            while (!blockWork.empty())
            {
                size_t bid = blockWork.front();
                blockWork.pop_front();

                auto it = function.blocks.find(bid);
                if (it == function.blocks.end()) continue;
                Block& b = *it->second;

                // Enqueue all instructions in newly-reachable block.
                for (auto* inst : b.insts) instWork.push_back(inst);

                processTerminator(bid, b);
            }

            if (!instWork.empty())
            {
                Instruction* inst = instWork.front();
                instWork.pop_front();
                auto it = inst2block.find(inst);
                if (it == inst2block.end()) continue;
                size_t bid = it->second;
                if (reachable.find(bid) == reachable.end()) continue;

                // Terminators can become foldable only after their condition becomes CONST.
                // They are in the use-list, so make sure we reprocess the *current* terminator.
                if (inst->isTerminator())
                {
                    auto bit = function.blocks.find(bid);
                    if (bit != function.blocks.end()) processTerminator(bid, *bit->second);
                    continue;
                }

                evalInst(inst, bid);
            }
        }

        // Rewrite operands with discovered constants.
        for (auto& [bid, b] : function.blocks)
        {
            (void)bid;
            for (auto* inst : b->insts) rewriteOperandsInInst(inst, vals);
        }

        // After rewriting, some branch conditions may have become immediates (e.g. %cond -> 1),
        // so do a final local fold pass before removing unreachable blocks.
        for (auto& [bid, b] : function.blocks)
        {
            (void)bid;
            foldConstBrInBlock(function, bid, *b, trash);
        }

        // Folding edges can make some phi incomings stale; keep phi consistent.
        cleanupPhiIncoming(function);

        for (auto* inst : trash) delete inst;

        Analysis::AM.invalidate(function);
    }

}  // namespace ME
