#include <backend/targets/aarch64/aarch64_instr_adapter.h>
#include <backend/targets/aarch64/aarch64_defs.h>
#include <debug.h>

namespace BE::Targeting::AArch64
{
    using namespace BE::AArch64;

    static Instr* asA64(BE::MInstruction* inst)
    {
        if (!inst) return nullptr;
        if (inst->kind != BE::InstKind::TARGET) return nullptr;
        return dynamic_cast<Instr*>(inst);
    }

    static void pushIfReg(std::vector<BE::Register>& out, Operand* op)
    {
        if (auto* r = dynamic_cast<RegOperand*>(op)) out.push_back(r->reg);
    }

    static void pushIfMemBase(std::vector<BE::Register>& out, Operand* op)
    {
        if (auto* m = dynamic_cast<MemOperand*>(op)) out.push_back(m->base);
    }

    static void replaceInOperand(Operand* op, const BE::Register& from, const BE::Register& to)
    {
        if (!op) return;
        if (auto* regOp = dynamic_cast<RegOperand*>(op))
        {
            if (regOp->reg == from) regOp->reg = to;
            return;
        }
        if (auto* memOp = dynamic_cast<MemOperand*>(op))
        {
            if (memOp->base == from) memOp->base = to;
            return;
        }
    }

    bool InstrAdapter::isCall(BE::MInstruction* inst) const
    {
        auto* i = asA64(inst);
        return i && i->op == Operator::BL;
    }

    bool InstrAdapter::isReturn(BE::MInstruction* inst) const
    {
        auto* i = asA64(inst);
        return i && i->op == Operator::RET;
    }

    bool InstrAdapter::isUncondBranch(BE::MInstruction* inst) const
    {
        auto* i = asA64(inst);
        return i && i->op == Operator::B;
    }

    bool InstrAdapter::isCondBranch(BE::MInstruction* inst) const
    {
        auto* i = asA64(inst);
        if (!i) return false;
        switch (i->op)
        {
            case Operator::BEQ:
            case Operator::BNE:
            case Operator::BGE:
            case Operator::BGT:
            case Operator::BLE:
            case Operator::BLT: return true;
            default: return false;
        }
    }

    int InstrAdapter::extractBranchTarget(BE::MInstruction* inst) const
    {
        auto* i = asA64(inst);
        if (!i) return -1;
        if (!(isUncondBranch(inst) || isCondBranch(inst))) return -1;
        if (i->operands.empty()) return -1;
        auto* l = dynamic_cast<LabelOperand*>(i->operands[0]);
        if (!l) return -1;
        return l->targetBlockId;
    }

    void InstrAdapter::enumUses(BE::MInstruction* inst, std::vector<BE::Register>& out) const
    {
        if (!inst) return;

        switch (inst->kind)
        {
            case BE::InstKind::MOVE:
            {
                auto* mv = dynamic_cast<BE::MoveInst*>(inst);
                if (!mv) return;
                if (auto* r = dynamic_cast<BE::RegOperand*>(mv->src)) out.push_back(r->reg);
                return;
            }
            case BE::InstKind::PHI:
            {
                auto* phi = dynamic_cast<BE::PhiInst*>(inst);
                if (!phi) return;
                for (auto& [lbl, src] : phi->incomingVals)
                    if (auto* r = dynamic_cast<BE::RegOperand*>(src)) out.push_back(r->reg);
                return;
            }
            case BE::InstKind::LSLOT:
            {
                // reload uses SP implicitly
                out.push_back(PR::sp);
                return;
            }
            case BE::InstKind::SSLOT:
            {
                auto* st = dynamic_cast<BE::FIStoreInst*>(inst);
                if (!st) return;
                out.push_back(st->src);
                out.push_back(PR::sp);
                return;
            }
            case BE::InstKind::NOP: return;
            case BE::InstKind::TARGET: break;
            default: return;
        }

        auto* i = asA64(inst);
        if (!i) return;

        // Special cases
        if (i->op == Operator::RET)
        {
            out.push_back(PR::x30);
            out.push_back(PR::x0);
            out.push_back(Register(0, BE::F32, false));
            return;
        }
        if (i->op == Operator::BL)
        {
            // Conservative: call may use arg regs
            for (int r = 0; r < A64_GPR_ARG_COUNT; ++r) out.push_back(Register(r, BE::I64, false));
            for (int r = 0; r < A64_FPR_ARG_COUNT; ++r) out.push_back(Register(r, BE::F32, false));
            return;
        }
        if (i->op == Operator::CMP || i->op == Operator::FCMP)
        {
            if (i->operands.size() >= 1) pushIfReg(out, i->operands[0]);
            if (i->operands.size() >= 2) pushIfReg(out, i->operands[1]);
            return;
        }

        // MOVK reads and writes the destination
        if (i->op == Operator::MOVK)
        {
            if (!i->operands.empty()) pushIfReg(out, i->operands[0]);
        }

        auto ty = getOpInfoType(i->op);
        switch (ty)
        {
            case OpType::R:
                if (i->operands.size() >= 2) pushIfReg(out, i->operands[1]);
                if (i->operands.size() >= 3) pushIfReg(out, i->operands[2]);
                break;
            case OpType::R2:
                if (i->operands.size() >= 2) pushIfReg(out, i->operands[1]);
                break;
            case OpType::M:
                if (i->operands.size() >= 2) pushIfMemBase(out, i->operands[1]);
                if (i->op == Operator::STR && i->operands.size() >= 1) pushIfReg(out, i->operands[0]);
                break;
            case OpType::P:
                if (i->operands.size() >= 1 && i->op == Operator::STP) pushIfReg(out, i->operands[0]);
                if (i->operands.size() >= 2 && i->op == Operator::STP) pushIfReg(out, i->operands[1]);
                if (i->operands.size() >= 3) pushIfMemBase(out, i->operands[2]);
                break;
            case OpType::L:
            case OpType::SYM:
            case OpType::Z:
            default: break;
        }
    }

    void InstrAdapter::enumDefs(BE::MInstruction* inst, std::vector<BE::Register>& out) const
    {
        if (!inst) return;

        switch (inst->kind)
        {
            case BE::InstKind::MOVE:
            {
                auto* mv = dynamic_cast<BE::MoveInst*>(inst);
                if (!mv) return;
                if (auto* r = dynamic_cast<BE::RegOperand*>(mv->dest)) out.push_back(r->reg);
                return;
            }
            case BE::InstKind::PHI:
            {
                auto* phi = dynamic_cast<BE::PhiInst*>(inst);
                if (!phi) return;
                out.push_back(phi->resReg);
                return;
            }
            case BE::InstKind::LSLOT:
            {
                auto* ld = dynamic_cast<BE::FILoadInst*>(inst);
                if (!ld) return;
                out.push_back(ld->dest);
                return;
            }
            case BE::InstKind::SSLOT:
            case BE::InstKind::NOP: return;
            case BE::InstKind::TARGET: break;
            default: return;
        }

        auto* i = asA64(inst);
        if (!i) return;

        if (i->op == Operator::BL)
        {
            // Conservative call clobbers (caller-saved)
            for (int r = 0; r <= 18; ++r) out.push_back(Register(r, BE::I64, false));
            for (int r = 0; r < A64_FPR_ARG_COUNT; ++r) out.push_back(Register(r, BE::F32, false));
            return;
        }
        if (i->op == Operator::CMP || i->op == Operator::FCMP) return;
        if (i->op == Operator::B || isCondBranch(inst) || i->op == Operator::RET) return;

        auto ty = getOpInfoType(i->op);
        switch (ty)
        {
            case OpType::R:
            case OpType::R2:
                if (!i->operands.empty()) pushIfReg(out, i->operands[0]);
                break;
            case OpType::M:
                if (i->op == Operator::LDR && !i->operands.empty()) pushIfReg(out, i->operands[0]);
                break;
            case OpType::P:
                if (i->op == Operator::LDP)
                {
                    if (i->operands.size() >= 1) pushIfReg(out, i->operands[0]);
                    if (i->operands.size() >= 2) pushIfReg(out, i->operands[1]);
                }
                break;
            case OpType::L:
            case OpType::SYM:
            case OpType::Z:
            default: break;
        }
    }

    // tip: 1.MemOperand 的 base 和 RegOperand 的 reg 都是寄存器，需要分别处理
    //      2.注意不同指令的寄存器使用方式不同，个数也不相同，需要根据指令类型进行处理
    //      3.定义寄存器可能为空集，需要根据指令类型进行处理
    //      4.可以借助 replaceInOperand 实现
    void InstrAdapter::replaceUse(BE::MInstruction* inst, const BE::Register& from, const BE::Register& to) const
    {
        if (!inst) return;

        if (inst->kind == BE::InstKind::MOVE)
        {
            auto* mv = dynamic_cast<BE::MoveInst*>(inst);
            if (!mv) return;
            replaceInOperand(mv->src, from, to);
            return;
        }
        if (inst->kind == BE::InstKind::PHI)
        {
            auto* phi = dynamic_cast<BE::PhiInst*>(inst);
            if (!phi) return;
            for (auto& [lbl, src] : phi->incomingVals) replaceInOperand(src, from, to);
            return;
        }
        if (inst->kind == BE::InstKind::SSLOT)
        {
            auto* st = dynamic_cast<BE::FIStoreInst*>(inst);
            if (!st) return;
            if (st->src == from) st->src = to;
            return;
        }
        if (inst->kind != BE::InstKind::TARGET) return;

        auto* i = asA64(inst);
        if (!i) return;
        for (auto* op : i->operands) replaceInOperand(op, from, to);
    }

    void InstrAdapter::replaceDef(BE::MInstruction* inst, const BE::Register& from, const BE::Register& to) const
    {
        if (!inst) return;

        if (inst->kind == BE::InstKind::MOVE)
        {
            auto* mv = dynamic_cast<BE::MoveInst*>(inst);
            if (!mv) return;
            replaceInOperand(mv->dest, from, to);
            return;
        }
        if (inst->kind == BE::InstKind::PHI)
        {
            auto* phi = dynamic_cast<BE::PhiInst*>(inst);
            if (!phi) return;
            if (phi->resReg == from) phi->resReg = to;
            return;
        }
        if (inst->kind == BE::InstKind::LSLOT)
        {
            auto* ld = dynamic_cast<BE::FILoadInst*>(inst);
            if (!ld) return;
            if (ld->dest == from) ld->dest = to;
            return;
        }
        if (inst->kind != BE::InstKind::TARGET) return;

        auto* i = asA64(inst);
        if (!i) return;
        if (i->operands.empty()) return;
        replaceInOperand(i->operands[0], from, to);
    }

    void InstrAdapter::enumPhysRegs(BE::MInstruction* inst, std::vector<BE::Register>& out) const
    {
        if (!inst) return;

        std::vector<BE::Register> regs;
        enumUses(inst, regs);
        enumDefs(inst, regs);

        for (auto& r : regs)
            if (!r.isVreg) out.push_back(r);
    }

    void InstrAdapter::insertReloadBefore(
        BE::Block* block, std::deque<BE::MInstruction*>::iterator it, const BE::Register& physReg, int frameIndex) const
    {
        if (!block) return;
        block->insts.insert(it, new BE::FILoadInst(physReg, frameIndex));
    }

    void InstrAdapter::insertSpillAfter(
        BE::Block* block, std::deque<BE::MInstruction*>::iterator it, const BE::Register& physReg, int frameIndex) const
    {
        if (!block) return;
        auto nextIt = it;
        ++nextIt;
        block->insts.insert(nextIt, new BE::FIStoreInst(physReg, frameIndex));
    }
}  // namespace BE::Targeting::AArch64
