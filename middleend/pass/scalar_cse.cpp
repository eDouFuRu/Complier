#include <middleend/pass/scalar_cse.h>

#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <middleend/pass/analysis/analysis_manager.h>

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

        static Operand* getDefRegOperand(Instruction* inst)
        {
            if (!inst) return nullptr;
            if (auto* a = dynamic_cast<ArithmeticInst*>(inst)) return a->res;
            switch (inst->opcode)
            {
                case Operator::LOAD: return static_cast<LoadInst*>(inst)->res;
                case Operator::ICMP: return static_cast<IcmpInst*>(inst)->res;
                case Operator::FCMP: return static_cast<FcmpInst*>(inst)->res;
                case Operator::GETELEMENTPTR: return static_cast<GEPInst*>(inst)->res;
                case Operator::SITOFP: return static_cast<SI2FPInst*>(inst)->dest;
                case Operator::FPTOSI: return static_cast<FP2SIInst*>(inst)->dest;
                case Operator::ZEXT: return static_cast<ZextInst*>(inst)->dest;
                case Operator::PHI: return static_cast<PhiInst*>(inst)->res;
                case Operator::CALL: return static_cast<CallInst*>(inst)->res;
                case Operator::ALLOCA: return static_cast<AllocaInst*>(inst)->res;
                default: return nullptr;
            }
        }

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
            // Follow chains %a -> %b -> ...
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
            // Path-compress the start reg.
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
        // Conservative local CSE: only within each basic block.
        // Safe because SSA guarantees a definition dominates all its uses.
        std::unordered_map<size_t, Operand*> repl;

        for (auto& [bid, b] : function.blocks)
        {
            (void)bid;

            std::unordered_map<InstKey, Operand*, InstKeyHash> expr2reg;

            for (auto it = b->insts.begin(); it != b->insts.end();)
            {
                Instruction* inst = *it;

                // Keep operands canonical as we go.
                rewriteOperandsInInst(inst, repl);

                if (!isScalarPureCandidate(inst))
                {
                    ++it;
                    continue;
                }

                Operand* def = getDefRegOperand(inst);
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

                // Replace uses of this redundant result with the existing dominating value.
                Operand* existing = found->second;
                repl[def->getRegNum()] = existing;

                delete inst;
                it = b->insts.erase(it);
            }
        }

        // Apply all substitutions once (linear scan).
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
