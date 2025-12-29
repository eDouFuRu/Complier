#include <middleend/pass/scalar_cse.h>

#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/visitor/utils/getter_visitor.h>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ME
{
    namespace
    {
        static bool isReg(const Operand* op) { return op && op->getType() == OperandType::REG; }

        struct OperandKey
        {
            OperandType type{OperandType::UNKNOWN};
            std::string payload;

            bool operator==(const OperandKey& other) const { return type == other.type && payload == other.payload; }
        };

        struct OperandKeyHash
        {
            size_t operator()(const OperandKey& k) const noexcept
            {
                size_t h1 = std::hash<int>()(static_cast<int>(k.type));
                size_t h2 = std::hash<std::string>()(k.payload);
                return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
            }
        };

        static OperandKey makeOperandKey(const Operand* op)
        {
            if (!op) return OperandKey{OperandType::UNKNOWN, "null"};
            OperandKey k;
            k.type = op->getType();
            switch (op->getType())
            {
                case OperandType::REG: k.payload = std::to_string(op->getRegNum()); break;
                default: k.payload = op->toString(); break;
            }
            return k;
        }

        static bool isCommutativeOp(Operator op)
        {
            switch (op)
            {
                case Operator::ADD:
                case Operator::MUL:
                case Operator::FADD:
                case Operator::FMUL:
                case Operator::BITAND:
                case Operator::BITXOR:
                    return true;
                default: return false;
            }
        }

        struct InstKey
        {
            Operator             op{Operator::OTHER};
            DataType             dt{DataType::UNK};
            int                  extra0{0};
            int                  extra1{0};
            std::vector<int>     ints;
            std::vector<OperandKey> ops;

            bool operator==(const InstKey& other) const
            {
                return op == other.op && dt == other.dt && extra0 == other.extra0 && extra1 == other.extra1 &&
                    ints == other.ints && ops == other.ops;
            }
        };

        struct InstKeyHash
        {
            size_t operator()(const InstKey& k) const noexcept
            {
                size_t h = 0;
                auto mix = [&](size_t x) { h ^= x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2); };

                mix(std::hash<int>()(static_cast<int>(k.op)));
                mix(std::hash<int>()(static_cast<int>(k.dt)));
                mix(std::hash<int>()(k.extra0));
                mix(std::hash<int>()(k.extra1));
                for (int v : k.ints) mix(std::hash<int>()(v));
                for (const auto& ok : k.ops)
                {
                    mix(std::hash<int>()(static_cast<int>(ok.type)));
                    mix(std::hash<std::string>()(ok.payload));
                }
                return h;
            }
        };

        static bool isScalarPureCandidate(Instruction* inst)
        {
            if (!inst) return false;
            if (dynamic_cast<ArithmeticInst*>(inst)) return true;
            switch (inst->opcode)
            {
                case Operator::ICMP:
                case Operator::FCMP:
                case Operator::GETELEMENTPTR:
                case Operator::SITOFP:
                case Operator::FPTOSI:
                case Operator::ZEXT:
                    return true;
                default: return false;
            }
        }

        static InstKey buildKey(Instruction* inst)
        {
            InstKey k;
            k.op = inst->opcode;

            if (auto* a = dynamic_cast<ArithmeticInst*>(inst))
            {
                k.dt = a->dt;
                OperandKey lhs = makeOperandKey(a->lhs);
                OperandKey rhs = makeOperandKey(a->rhs);
                if (isCommutativeOp(a->opcode) && (rhs.payload < lhs.payload || (rhs.payload == lhs.payload &&
                        static_cast<int>(rhs.type) < static_cast<int>(lhs.type))))
                {
                    std::swap(lhs, rhs);
                }
                k.ops = {lhs, rhs};
                return k;
            }

            switch (inst->opcode)
            {
                case Operator::ICMP:
                {
                    auto* i = static_cast<IcmpInst*>(inst);
                    k.dt     = i->dt;
                    k.extra0 = static_cast<int>(i->cond);
                    k.ops    = {makeOperandKey(i->lhs), makeOperandKey(i->rhs)};
                    break;
                }
                case Operator::FCMP:
                {
                    auto* i = static_cast<FcmpInst*>(inst);
                    k.dt     = i->dt;
                    k.extra0 = static_cast<int>(i->cond);
                    k.ops    = {makeOperandKey(i->lhs), makeOperandKey(i->rhs)};
                    break;
                }
                case Operator::ZEXT:
                {
                    auto* i = static_cast<ZextInst*>(inst);
                    k.dt     = i->to;
                    k.extra0 = static_cast<int>(i->from);
                    k.ops    = {makeOperandKey(i->src)};
                    break;
                }
                case Operator::SITOFP:
                {
                    auto* i = static_cast<SI2FPInst*>(inst);
                    k.ops   = {makeOperandKey(i->src)};
                    break;
                }
                case Operator::FPTOSI:
                {
                    auto* i = static_cast<FP2SIInst*>(inst);
                    k.ops   = {makeOperandKey(i->src)};
                    break;
                }
                case Operator::GETELEMENTPTR:
                {
                    auto* i = static_cast<GEPInst*>(inst);
                    k.dt     = i->dt;
                    k.extra0 = static_cast<int>(i->idxType);
                    k.ints   = i->dims;
                    k.ops.push_back(makeOperandKey(i->basePtr));
                    for (auto* idx : i->idxs) k.ops.push_back(makeOperandKey(idx));
                    break;
                }
                default: break;
            }

            return k;
        }

        static Operand* resolveOperand(Operand* op, std::unordered_map<size_t, Operand*>& repl)
        {
            if (!isReg(op)) return op;
            size_t r = op->getRegNum();
            auto   it = repl.find(r);
            if (it == repl.end()) return op;

            Operand* cur = it->second;
            // 处理“替换链”：可能出现 %a -> %b -> %c ...
            // 为了保证后续重写的结果尽可能稳定且高效，这里会沿着链一直追到最终代表值。
            std::unordered_set<size_t> seen;
            seen.insert(r);
            while (isReg(cur))
            {
                size_t cr = cur->getRegNum();
                if (seen.find(cr) != seen.end()) break;
                seen.insert(cr);
                auto it2 = repl.find(cr);
                if (it2 == repl.end()) break;
                cur = it2->second;
            }
            // 路径压缩：将起点寄存器直接指向最终代表值，避免后续反复追链。
            repl[r] = cur;
            return cur;
        }

        static void rewriteOperandsInInst(Instruction* inst, std::unordered_map<size_t, Operand*>& repl)
        {
            auto rewrite = [&](Operand*& op) {
                if (!isReg(op)) return;
                op = resolveOperand(op, repl);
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

    }  // namespace

    void ScalarCSEPass::runOnFunction(Function& function)
    {
        // 保守的局部（Local）公共子表达式消除：只在“单个基本块内部”做 CSE。
        // 这样做的好处是实现简单且更稳：
        // - 不需要处理跨基本块的支配关系、phi 合流等复杂情况
        // - 在 SSA 语境下，基本块内从前往后扫描可保证“先出现的等价值”在同块内后续位置可用
        // 注意：此实现刻意不做跨块（Global）CSE。
        std::unordered_map<size_t, Operand*> repl;

        for (auto& [bid, b] : function.blocks)
        {
            (void)bid;

            std::unordered_map<InstKey, Operand*, InstKeyHash> expr2reg;

            for (auto it = b->insts.begin(); it != b->insts.end();)
            {
                Instruction* inst = *it;

                // 先对当前指令做一次操作数重写（如果之前已经建立了替换关系）。
                // 目的：
                // - 保证后续 buildKey() 看到的是“规范化后的 operand”（避免因为中间寄存器别名导致 key 不一致）
                // - 同时也能让替换尽早生效，减少替换链的长度
                rewriteOperandsInInst(inst, repl);

                if (!isScalarPureCandidate(inst))
                {
                    ++it;
                    continue;
                }

                Operand* def = ME::getDefRegOperand(inst);
                if (!def || !isReg(def))
                {
                    ++it;
                    continue;
                }

                InstKey k = buildKey(inst);
                auto   found = expr2reg.find(k);
                if (found == expr2reg.end())
                {
                    expr2reg.emplace(std::move(k), def);
                    ++it;
                    continue;
                }

                // 找到重复表达式：说明 inst 计算出来的 def 是冗余的。
                // 用同块内更早出现的 existing 替换该 def 的后续使用。
                // 这里先记录替换关系，稍后会对整个函数再线性扫一遍完成最终替换。
                Operand* existing = found->second;
                repl[def->getRegNum()] = existing;

                delete inst;
                it = b->insts.erase(it);
            }
        }

        // 统一应用替换（再做一次全函数线性扫描）。
        // 为什么不在发现冗余时立刻全函数替换？
        // - 会导致时间复杂度退化（每删一条都扫全函数）
        // - 使用 repl 收集替换关系后统一处理更简单更高效
        if (!repl.empty())
        {
            for (auto& [bid, b] : function.blocks)
            {
                (void)bid;
                for (auto* inst : b->insts) rewriteOperandsInInst(inst, repl);
            }
        }

        Analysis::AM.invalidate(function);
    }

}  // namespace ME
