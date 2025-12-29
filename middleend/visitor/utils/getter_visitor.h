#ifndef __MIDDLEEND_VISITOR_UTILS_GETTER_VISITOR_H__
#define __MIDDLEEND_VISITOR_UTILS_GETTER_VISITOR_H__

#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>

#include <functional>
#include <vector>

namespace ME
{
    inline bool isRegOperand(const Operand* op) { return op && op->getType() == OperandType::REG; }

    // 统一获取“定义的寄存器操作数”（def）。若指令不定义寄存器则返回 nullptr。
    // 注意：对 CallInst，如果返回类型是 void，则视为不定义寄存器。
    inline Operand* getDefRegOperand(Instruction* inst)
    {
        if (!inst) return nullptr;

        if (auto* a = dynamic_cast<ArithmeticInst*>(inst)) return a->res;

        switch (inst->opcode)
        {
            case Operator::LOAD: return static_cast<LoadInst*>(inst)->res;
            case Operator::ALLOCA: return static_cast<AllocaInst*>(inst)->res;
            case Operator::ICMP: return static_cast<IcmpInst*>(inst)->res;
            case Operator::FCMP: return static_cast<FcmpInst*>(inst)->res;
            case Operator::GETELEMENTPTR: return static_cast<GEPInst*>(inst)->res;
            case Operator::SITOFP: return static_cast<SI2FPInst*>(inst)->dest;
            case Operator::FPTOSI: return static_cast<FP2SIInst*>(inst)->dest;
            case Operator::ZEXT: return static_cast<ZextInst*>(inst)->dest;
            case Operator::PHI: return static_cast<PhiInst*>(inst)->res;
            case Operator::CALL:
            {
                auto* c = static_cast<CallInst*>(inst);
                if (c->retType == DataType::VOID) return nullptr;
                return c->res;
            }
            default: return nullptr;
        }
    }

    // 统一遍历“使用的寄存器编号”（use）。只会回调寄存器类型的 Operand。
    inline void forEachUsedReg(Instruction* inst, const std::function<void(size_t)>& fn)
    {
        if (!inst) return;

        auto useOp = [&](Operand* op) {
            if (!isRegOperand(op)) return;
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

    // 需要时可直接取 uses 列表（只保留寄存器操作数）。
    inline std::vector<size_t> getUsedRegs(Instruction* inst)
    {
        std::vector<size_t> regs;
        forEachUsedReg(inst, [&](size_t r) { regs.push_back(r); });
        return regs;
    }
}  // namespace ME

#endif  // __MIDDLEEND_VISITOR_UTILS_GETTER_VISITOR_H__
