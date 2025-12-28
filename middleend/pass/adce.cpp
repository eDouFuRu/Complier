#include <middleend/pass/adce.h>

#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>
#include <middleend/pass/remove_unreachable.h>

#include <algorithm>
#include <deque>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ME
{
    namespace
    {
        static bool isReg(const Operand* op) { return op && op->getType() == OperandType::REG; }

        static Instruction* getTerminator(Block& b)
        {
            for (auto it = b.insts.rbegin(); it != b.insts.rend(); ++it)
            {
                if ((*it)->isTerminator()) return *it;
            }
            return nullptr;
        }

        static void forEachUsedReg(Instruction* inst, const std::function<void(size_t)>& fn)
        {
            auto useOp = [&](Operand* op) {
                if (!isReg(op)) return;
                fn(op->getRegNum());
            };

            if (auto* a = dynamic_cast<ArithmeticInst*>(inst))
            {
                useOp(a->lhs);
                useOp(a->rhs);
                return;
            }

            switch (inst->opcode)
            {
                case Operator::LOAD:
                {
                    auto* i = static_cast<LoadInst*>(inst);
                    useOp(i->ptr);
                    break;
                }
                case Operator::STORE:
                {
                    auto* i = static_cast<StoreInst*>(inst);
                    useOp(i->val);
                    useOp(i->ptr);
                    break;
                }
                case Operator::ICMP:
                {
                    auto* i = static_cast<IcmpInst*>(inst);
                    useOp(i->lhs);
                    useOp(i->rhs);
                    break;
                }
                case Operator::FCMP:
                {
                    auto* i = static_cast<FcmpInst*>(inst);
                    useOp(i->lhs);
                    useOp(i->rhs);
                    break;
                }
                case Operator::BR_COND:
                {
                    auto* i = static_cast<BrCondInst*>(inst);
                    useOp(i->cond);
                    break;
                }
                case Operator::CALL:
                {
                    auto* i = static_cast<CallInst*>(inst);
                    for (auto& [t, a] : i->args)
                    {
                        (void)t;
                        useOp(a);
                    }
                    break;
                }
                case Operator::RET:
                {
                    auto* i = static_cast<RetInst*>(inst);
                    if (i->res) useOp(i->res);
                    break;
                }
                case Operator::GETELEMENTPTR:
                {
                    auto* i = static_cast<GEPInst*>(inst);
                    useOp(i->basePtr);
                    for (auto* idx : i->idxs) useOp(idx);
                    break;
                }
                case Operator::SITOFP:
                {
                    auto* i = static_cast<SI2FPInst*>(inst);
                    useOp(i->src);
                    break;
                }
                case Operator::FPTOSI:
                {
                    auto* i = static_cast<FP2SIInst*>(inst);
                    useOp(i->src);
                    break;
                }
                case Operator::ZEXT:
                {
                    auto* i = static_cast<ZextInst*>(inst);
                    useOp(i->src);
                    break;
                }
                case Operator::PHI:
                {
                    auto* i = static_cast<PhiInst*>(inst);
                    for (auto& [lbl, val] : i->incomingVals)
                    {
                        (void)lbl;
                        useOp(val);
                    }
                    break;
                }
                default: break;
            }
        }

        static Operand* getDefRegOperand(Instruction* inst)
        {
            if (auto* a = dynamic_cast<ArithmeticInst*>(inst)) return a->res;
            switch (inst->opcode)
            {
                case Operator::ALLOCA: return static_cast<AllocaInst*>(inst)->res;
                case Operator::LOAD: return static_cast<LoadInst*>(inst)->res;
                case Operator::ICMP: return static_cast<IcmpInst*>(inst)->res;
                case Operator::FCMP: return static_cast<FcmpInst*>(inst)->res;
                case Operator::CALL: return static_cast<CallInst*>(inst)->res;
                case Operator::GETELEMENTPTR: return static_cast<GEPInst*>(inst)->res;
                case Operator::SITOFP: return static_cast<SI2FPInst*>(inst)->dest;
                case Operator::FPTOSI: return static_cast<FP2SIInst*>(inst)->dest;
                case Operator::ZEXT: return static_cast<ZextInst*>(inst)->dest;
                case Operator::PHI: return static_cast<PhiInst*>(inst)->res;
                default: return nullptr;
            }
        }

        static bool isEssential(Instruction* inst)
        {
            switch (inst->opcode)
            {
                case Operator::STORE: return true;
                case Operator::CALL: return true;  // conservative: assume side effects
                case Operator::RET: return true;
                default: return false;
            }
        }

        static void replaceRegUsesInFunction(Function& func, size_t oldReg, Operand* newOp)
        {
            auto replaceOp = [&](Operand*& op) {
                if (!isReg(op)) return;
                if (op->getRegNum() == oldReg) op = newOp;
            };

            for (auto& [bid, b] : func.blocks)
            {
                (void)bid;
                for (auto* inst : b->insts)
                {
                    if (auto* a = dynamic_cast<ArithmeticInst*>(inst))
                    {
                        replaceOp(a->lhs);
                        replaceOp(a->rhs);
                        continue;
                    }
                    switch (inst->opcode)
                    {
                        case Operator::LOAD:
                        {
                            auto* i = static_cast<LoadInst*>(inst);
                            replaceOp(i->ptr);
                            break;
                        }
                        case Operator::STORE:
                        {
                            auto* i = static_cast<StoreInst*>(inst);
                            replaceOp(i->val);
                            replaceOp(i->ptr);
                            break;
                        }
                        case Operator::ICMP:
                        {
                            auto* i = static_cast<IcmpInst*>(inst);
                            replaceOp(i->lhs);
                            replaceOp(i->rhs);
                            break;
                        }
                        case Operator::FCMP:
                        {
                            auto* i = static_cast<FcmpInst*>(inst);
                            replaceOp(i->lhs);
                            replaceOp(i->rhs);
                            break;
                        }
                        case Operator::BR_COND:
                        {
                            auto* i = static_cast<BrCondInst*>(inst);
                            replaceOp(i->cond);
                            break;
                        }
                        case Operator::CALL:
                        {
                            auto* i = static_cast<CallInst*>(inst);
                            for (auto& [t, a] : i->args)
                            {
                                (void)t;
                                replaceOp(a);
                            }
                            break;
                        }
                        case Operator::RET:
                        {
                            auto* i = static_cast<RetInst*>(inst);
                            if (i->res) replaceOp(i->res);
                            break;
                        }
                        case Operator::GETELEMENTPTR:
                        {
                            auto* i = static_cast<GEPInst*>(inst);
                            replaceOp(i->basePtr);
                            for (auto*& idx : i->idxs) replaceOp(idx);
                            break;
                        }
                        case Operator::SITOFP:
                        {
                            auto* i = static_cast<SI2FPInst*>(inst);
                            replaceOp(i->src);
                            break;
                        }
                        case Operator::FPTOSI:
                        {
                            auto* i = static_cast<FP2SIInst*>(inst);
                            replaceOp(i->src);
                            break;
                        }
                        case Operator::ZEXT:
                        {
                            auto* i = static_cast<ZextInst*>(inst);
                            replaceOp(i->src);
                            break;
                        }
                        case Operator::PHI:
                        {
                            auto* i = static_cast<PhiInst*>(inst);
                            for (auto& [lbl, val] : i->incomingVals)
                            {
                                (void)lbl;
                                Operand*& v = val;
                                replaceOp(v);
                            }
                            break;
                        }
                        default: break;
                    }
                }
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
                for (auto it = b->insts.begin(); it != b->insts.end();) {
                    if ((*it)->opcode != Operator::PHI) break;
                    auto* phi = static_cast<PhiInst*>(*it);

                    // drop incoming from removed labels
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

                    if (phi->incomingVals.size() == 1)
                    {
                        Operand* onlyVal = phi->incomingVals.begin()->second;
                        size_t   oldReg  = phi->res->getRegNum();
                        replaceRegUsesInFunction(func, oldReg, onlyVal);
                        delete *it;
                        it = b->insts.erase(it);
                        continue;
                    }

                    ++it;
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

    }  // namespace

    void ADCEPass::runOnFunction(Function& function)
    {
        auto* cfg = Analysis::AM.get<Analysis::CFG>(function);
        if (!cfg) return;

        // Build def map.
        std::unordered_map<size_t, Instruction*> defInst;
        defInst.reserve(function.getMaxReg() + 1);
        for (auto& [bid, b] : cfg->id2block)
        {
            (void)bid;
            for (auto* inst : b->insts)
            {
                Operand* def = getDefRegOperand(inst);
                if (def && isReg(def)) defInst[def->getRegNum()] = inst;
            }
        }

        // Mark live instructions.
        std::unordered_set<Instruction*> liveInst;
        std::deque<Instruction*>         work;

        for (auto& [bid, b] : cfg->id2block)
        {
            (void)bid;
            for (auto* inst : b->insts)
            {
                if (!isEssential(inst)) continue;
                if (liveInst.insert(inst).second) work.push_back(inst);
            }
        }

        while (!work.empty())
        {
            Instruction* cur = work.front();
            work.pop_front();

            forEachUsedReg(cur, [&](size_t r) {
                auto it = defInst.find(r);
                if (it == defInst.end()) return;
                Instruction* d = it->second;
                if (liveInst.insert(d).second) work.push_back(d);
            });
        }

        // Identify blocks that contain any live instruction.
        std::unordered_set<size_t> blocksWithLive;
        for (auto& [bid, b] : cfg->id2block)
        {
            for (auto* inst : b->insts)
            {
                if (liveInst.find(inst) != liveInst.end())
                {
                    blocksWithLive.insert(bid);
                    break;
                }
            }
        }

        // Compute needed blocks: blocks that can reach a live block (reverse traversal), plus entry.
        std::unordered_set<size_t> needed;
        std::deque<size_t>         q;
        for (size_t bid : blocksWithLive)
        {
            needed.insert(bid);
            q.push_back(bid);
        }
        needed.insert(0);
        q.push_back(0);

        while (!q.empty())
        {
            size_t cur = q.front();
            q.pop_front();
            // preds are in invG_id if available
            if (cur >= cfg->invG_id.size()) continue;
            for (size_t p : cfg->invG_id[cur])
            {
                if (needed.insert(p).second) q.push_back(p);
            }
        }

        // Control-dependence roots: keep conditions for conditional branches that remain.
        // Otherwise we may leave `br i1 %reg_x` with `%reg_x` undefined.
        for (auto& [bid, b] : function.blocks)
        {
            if (needed.find(bid) == needed.end()) continue;
            Instruction* term = getTerminator(*b);
            if (!term) continue;
            if (term->opcode != Operator::BR_COND) continue;
            if (liveInst.insert(term).second) work.push_back(term);
        }

        while (!work.empty())
        {
            Instruction* cur = work.front();
            work.pop_front();

            forEachUsedReg(cur, [&](size_t r) {
                auto it = defInst.find(r);
                if (it == defInst.end()) return;
                Instruction* d = it->second;
                if (liveInst.insert(d).second) work.push_back(d);
            });
        }

        // Rewrite conditional branches that only serve dead successors.
        for (auto& [bid, b] : function.blocks)
        {
            if (needed.find(bid) == needed.end()) continue;
            Instruction* term = getTerminator(*b);
            if (!term) continue;
            if (term->opcode != Operator::BR_COND) continue;

            auto* br = static_cast<BrCondInst*>(term);
            auto* t  = dynamic_cast<LabelOperand*>(br->trueTar);
            auto* f  = dynamic_cast<LabelOperand*>(br->falseTar);
            if (!t || !f) continue;

            bool tNeeded = needed.find(t->lnum) != needed.end();
            bool fNeeded = needed.find(f->lnum) != needed.end();

            if (tNeeded && fNeeded) continue;

            size_t keep = tNeeded ? t->lnum : (fNeeded ? f->lnum : f->lnum);
            size_t drop = tNeeded ? f->lnum : t->lnum;

            // If we remove the edge bid -> drop, also remove corresponding phi incoming in drop block.
            if (auto* dropBlock = function.getBlock(drop)) dropPhiIncomingFromPred(*dropBlock, bid);

            // Replace terminator in-place.
            auto it = std::find(b->insts.begin(), b->insts.end(), term);
            if (it != b->insts.end())
            {
                delete *it;
                *it = new BrUncondInst(getLabelOperand(keep));
            }
        }

        // Delete dead instructions and blocks.
        for (auto itB = function.blocks.begin(); itB != function.blocks.end();)
        {
            size_t bid = itB->first;
            Block*  b  = itB->second;

            if (needed.find(bid) == needed.end())
            {
                delete b;
                itB = function.blocks.erase(itB);
                continue;
            }

            Instruction* term = getTerminator(*b);
            for (auto it = b->insts.begin(); it != b->insts.end();)
            {
                Instruction* inst = *it;
                if (inst == term)
                {
                    ++it;
                    continue;
                }
                if (liveInst.find(inst) != liveInst.end())
                {
                    ++it;
                    continue;
                }
                // Remove dead instruction.
                delete inst;
                it = b->insts.erase(it);
            }

            ++itB;
        }

        // Clean up phis and unreachable blocks.
        cleanupPhiIncoming(function);

        ME::RemoveUnreachablePass ru;
        ru.runOnFunction(function);

        Analysis::AM.invalidate(function);
    }

}  // namespace ME
