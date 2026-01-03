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
        // 一些轻量的操作数判定工具：
        // - REG：SSA 虚拟寄存器（需要从 lattice 表里查值域）
        // - IMMEI32 / IMMEF32：立即数（天然是 CONST）
        static bool isReg(const Operand* op) { return op && op->getType() == OperandType::REG; }
        static bool isImmI32(const Operand* op) { return op && op->getType() == OperandType::IMMEI32; }
        static bool isImmF32(const Operand* op) { return op && op->getType() == OperandType::IMMEF32; }

        static Instruction* getTerminator(Block& b)
        {
            // 终结指令（块末尾的控制流指令）决定控制流走向：br/ret 等。
            // 这里从后往前找，避免依赖“终结指令一定是最后一条”的假设。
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
            // 三值格：
            // - UNDEF：未知（信息不足/尚未在可达路径上观察到）
            // - CONST：确定为常量，c 指向常量操作数
            // - OVERDEF：无法确定为常量（保守：可能随运行时变化）
            LatticeKind kind{LatticeKind::UNDEF};
            Operand*    c{nullptr};
        };

        static bool latticeEq(const LatticeVal& a, const LatticeVal& b)
        {
            if (a.kind != b.kind) return false;
            if (a.kind != LatticeKind::CONST) return true;
            // 常量相等判定：本项目的立即数 operand 由工厂创建，通常是单例；
            // 这里用 toString + type 做稳妥比较，避免指针地址差异导致误判。
            return a.c && b.c && a.c->toString() == b.c->toString() && a.c->getType() == b.c->getType();
        }

        static LatticeVal meet(const LatticeVal& a, const LatticeVal& b)
        {
            if (a.kind == LatticeKind::OVERDEF || b.kind == LatticeKind::OVERDEF) return {LatticeKind::OVERDEF, nullptr};
            if (a.kind == LatticeKind::UNDEF) return b;
            if (b.kind == LatticeKind::UNDEF) return a;
            // CONST vs CONST：相同常量 -> 仍为 CONST；不同常量 -> OVERDEF（路径冲突）
            if (a.c && b.c && a.c->toString() == b.c->toString() && a.c->getType() == b.c->getType()) return a;
            return {LatticeKind::OVERDEF, nullptr};
        }

        static LatticeVal getVal(Operand* op, std::unordered_map<size_t, LatticeVal>& vals)
        {
            if (!op) return {LatticeKind::UNDEF, nullptr};
            if (isImmI32(op) || isImmF32(op)) return {LatticeKind::CONST, op};
            if (!isReg(op)) return {LatticeKind::OVERDEF, nullptr};
            // REG：从 vals 表里查；不存在默认 UNDEF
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

            // 两个操作数都是 CONST，才进行编译期常量折叠。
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
                    // 保守策略：DIV/MOD 不做折叠，避免除 0、溢出、实现语义细节等问题。
                    // 这样做能保证“编译期折叠行为”不会与“运行期行为”不一致。
                    case Operator::DIV: return {LatticeKind::OVERDEF, nullptr};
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
                    // 同样保守：FDIV 也不折叠，避免 NaN/Inf/舍入等细节差异。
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
            // PHI 的语义是“从哪个前驱来就选哪一项”，因此：
            // - 不可达前驱对应的 incoming 在运行时永远不会被选中，必须忽略
            // - 额外用 preds 校验一下 CFG 关系，避免不一致 CFG 导致错误合并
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
            // users：反向 use-list
            // users[r] = 所有使用寄存器 r 的指令
            // 当 r 的 lattice 发生变化时，只需要把 users[r] 入队即可（稀疏）。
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
            // 在做“分支折叠”时，某些边会被逻辑删除。
            // 对于将要变成不可达的后继块，可以先把来自 predLabel 的 phi incoming 删除，
            // 避免后续出现无用/脏的 incoming 项。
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
            // 清理 PHI 的 incoming：
            // - 如果 incoming 的 label 指向的块已经不存在（被其他 pass 删除），移除该项。
            // 这是一个“保底一致性”步骤，避免 IR 出现悬空 label。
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
            // 若 op 是寄存器且 SCCP 推导出 CONST，则返回对应常量 operand；否则原样返回。
            if (!isReg(op)) return op;
            auto it = vals.find(op->getRegNum());
            if (it == vals.end()) return op;
            if (it->second.kind != LatticeKind::CONST || !it->second.c) return op;
            return it->second.c;
        }

        static void rewriteOperandsInInst(Instruction* inst, std::unordered_map<size_t, LatticeVal>& vals)
        {
            // 改写阶段：把“使用点”上的寄存器替换为常量。
            // 例如：
            //   %t = icmp ...  (推导为 CONST 1)
            //   br i1 %t, T, F
            // 这里会把 %t 替换成 1，得到 br i1 1, T, F。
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

            // 安全性：绝不把分支折叠到不存在的目标块，否则会生成非法 IR。
            if (!function.getBlock(keep)) return false;

            if (auto* dropBlock = function.getBlock(drop)) dropPhiIncomingFromPred(*dropBlock, bid);

            auto it = std::find(b.insts.begin(), b.insts.end(), term);
            if (it == b.insts.end()) return false;

            // 替换终结指令，但延迟 delete：
            // old 终结指令指针可能仍然存在于工作队列 / 反向 use 列表中，立即释放会产生悬空指针。
            *it = new BrUncondInst(getLabelOperand(keep));
            trash.push_back(term);
            return true;
        }

    }  // namespace

    void SCCPPass::runOnFunction(Function& function)
    {
        auto* cfg = Analysis::AM.get<Analysis::CFG>(function);
        if (!cfg) return;

        // 统一延迟释放在 pass 过程中“被替换/被移除”的指令，避免：
        // - worklist 里还存着旧指针
        // - users 反向 use-list 里还引用旧指针
        // 从而导致悬空指针/野指针。
        std::vector<Instruction*> trash;

        // Instruction -> parent block id 映射：
        // 用于在 eval 时快速判断“该指令所在块是否可达”，不可达块的指令必须跳过。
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

        // 函数参数在函数体内没有“定义指令”，如果保持 UNDEF，会导致错误的常量收敛：
        // 例如 meet(UNDEF, CONST) 会得到 CONST，看起来像“参数是常量”，这是不对的。
        // 因此把参数直接设为 OVERDEF（编译期未知）。
        if (function.funcDef)
        {
            for (auto& [t, op] : function.funcDef->argRegs)
            {
                (void)t;
                if (!isReg(op)) continue;
                vals[op->getRegNum()] = {LatticeKind::OVERDEF, nullptr};
            }
        }

        // reachable：SCCP 推导出的“可执行基本块集合”（可达块集合）。
        // 注意：这不是 CFG 静态可达性，而是会被常量分支收缩后的“条件可达性”。
        std::unordered_set<size_t> reachable;
        reachable.reserve(function.blocks.size());

        std::deque<size_t>       blockWork;
        std::deque<Instruction*> instWork;

        auto enqueuePhiOfBlock = [&](size_t bid) {
            auto it = function.blocks.find(bid);
            if (it == function.blocks.end()) return;
            // 当某条“可执行边”新出现时，后继块的 phi 可能需要重新合并：
            // 因为 phi 只合并来自 reachable 前驱的 incoming。
            for (auto* inst : it->second->insts)
            {
                if (inst->opcode != Operator::PHI) break;
                instWork.push_back(inst);
            }
        };

        auto markBlock = [&](size_t bid) {
            if (reachable.insert(bid).second)
            {
                // 该块第一次变为 reachable：把它放入 blockWork，
                // 后续会把块内指令入队并处理终结指令。
                blockWork.push_back(bid);
            }
        };

        // 约定：入口块 id 为 0。
        markBlock(0);

        // 从当前 CFG 预计算 preds：preds[b] = 所有前驱块 id。
        // evalPhi 时用于校验 incoming 的 label 确实是前驱，避免不一致 CFG 干扰。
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
                // 没有定义寄存器的指令（如 store/ret/br 等）不参与值域更新。
                // 其中终结指令的可达性推理由 processTerminator 单独负责。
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
                    // 保守策略：涉及内存/副作用/类型复杂的指令，统一当作 OVERDEF。
                    // 这样保证正确性优先，不会因为缺少别名分析等信息而“错把非常量当常量”。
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
                // 尝试读取分支条件的 lattice：如果已经是 CONST，就只认为其中一条边可执行。
                LatticeVal cv = getVal(br->cond, vals);
                if (auto ci = asI32Const(cv))
                {
                    // 约定：i1/i32 条件统一用 i32 0/非0 表示布尔。
                    // 非 0 => true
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

                    // SCCP 分析迭代阶段：只标记“可执行边”，不修改 IR。
                    // 原因：在循环头等位置，phi 初期可能暂时推出 CONST，但随着回边变为 reachable，
                    // phi 合并后又可能变成 OVERDEF。如果过早改 CFG，会导致错误收敛甚至生成非法 IR。
                    markBlock(keep);
                    // 出现了新的可执行边 bid -> keep，后继块的 phi 需要重新合并
                    enqueuePhiOfBlock(keep);
                    return;
                }

                // 条件未知（UNDEF/OVERDEF）：两条边都可能走到，因此都标记 reachable。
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

        // 主循环（不动点迭代）：
        // - blockWork：新变可达的块（把块内指令入队 + 处理终结指令扩展可达性）
        // - instWork：需要重新评估的指令（寄存器格值变化触发 users 入队；phi/终结指令会反复处理）
        while (!blockWork.empty() || !instWork.empty())
        {
            while (!blockWork.empty())
            {
                size_t bid = blockWork.front();
                blockWork.pop_front();

                auto it = function.blocks.find(bid);
                if (it == function.blocks.end()) continue;
                Block& b = *it->second;

                // 该块第一次变为 reachable：把块内所有指令入 instWork。
                // 不可达块的指令不参与推理；只有变可达后才有“运行时意义”。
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

                // 终结指令需要特殊处理：
                // - br_cond 的 cond 可能在后续变成 CONST，从而收缩可达边
                // - 由于终结指令也会出现在 users 列表里，这里要保证重处理的是“当前块当前的终结指令”
                if (inst->isTerminator())
                {
                    auto bit = function.blocks.find(bid);
                    if (bit != function.blocks.end()) processTerminator(bid, *bit->second);
                    continue;
                }

                evalInst(inst, bid);
            }
        }

        // 改写：把所有可确定为常量的寄存器使用点替换为立即数。
        for (auto& [bid, b] : function.blocks)
        {
            (void)bid;
            for (auto* inst : b->insts) rewriteOperandsInInst(inst, vals);
        }

        // 最终折叠：改写后，一些 br_cond 的 cond 可能变成立即数（例如 %cond -> 1），
        // 此时可以安全地把 br_cond 折叠成 br_uncond。
        // 注意：这里是“收敛之后的最终改写阶段”，不会影响 SCCP 的分析正确性。
        for (auto& [bid, b] : function.blocks)
        {
            (void)bid;
            foldConstBrInBlock(function, bid, *b, trash);
        }

        // 分支折叠后，phi incoming 可能出现“指向不存在块”的脏项，做一次一致性清理。
        cleanupPhiIncoming(function);

        for (auto* inst : trash) delete inst;

        Analysis::AM.invalidate(function);
    }

}  // namespace ME
