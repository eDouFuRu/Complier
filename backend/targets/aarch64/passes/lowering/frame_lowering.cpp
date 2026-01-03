#include <backend/targets/aarch64/passes/lowering/frame_lowering.h>
#include <backend/targets/aarch64/aarch64_defs.h>
#include <backend/mir/m_block.h>
#include <backend/mir/m_function.h>
#include <debug.h>
#include <algorithm>

namespace BE::AArch64::Passes::Lowering
{
    void FrameLoweringPass::runOnModule(BE::Module& module)
    {
        for (auto* func : module.functions)
        {
            if (!func) continue;
            lowerFunction(func);
        }
    }

    void FrameLoweringPass::lowerFunction(BE::Function* func)
    {
        if (!func) return;
        if (func->blocks.empty()) return;

        // Pick entry block (prefer block 0)
        BE::Block* entry = nullptr;
        auto        it0  = func->blocks.find(0);
        if (it0 != func->blocks.end())
            entry = it0->second;
        else
            entry = func->blocks.begin()->second;
        if (!entry) return;

        // Materialize incoming parameters into vregs.
        // Convention used by our StackLowering:
        // - Prologue saves {x29,x30} with STP [sp,#-16]!, then sets x29=sp.
        // - Stack arguments are at [x29, #16 + stackIndex*8].
        int intIdx   = 0;
        int fpIdx    = 0;
        int stackIdx = 0;

        std::deque<BE::MInstruction*> prologMoves;
        prologMoves.clear();

        for (auto& p : func->params)
        {
            if (!p.isVreg) continue;

            if (p.dt == BE::F32 || p.dt == BE::F64)
            {
                if (fpIdx < BE::AArch64::A64_FPR_ARG_COUNT)
                {
                    BE::Register phys(fpIdx, p.dt, false);
                    prologMoves.push_back(
                        BE::AArch64::createInstr2(BE::AArch64::Operator::FMOV, new BE::RegOperand(p), new BE::RegOperand(phys)));
                }
                else
                {
                    int off = 16 + stackIdx * 8;
                    prologMoves.push_back(BE::AArch64::createInstr2(
                        BE::AArch64::Operator::LDR, new BE::RegOperand(p), new BE::AArch64::MemOperand(BE::AArch64::PR::x29, off)));
                    stackIdx++;
                }
                fpIdx++;
            }
            else
            {
                if (intIdx < BE::AArch64::A64_GPR_ARG_COUNT)
                {
                    BE::Register phys(intIdx, (p.dt == BE::I64 || p.dt == BE::PTR) ? BE::I64 : BE::I32, false);
                    prologMoves.push_back(BE::AArch64::createMove(new BE::RegOperand(p), new BE::RegOperand(phys)));
                }
                else
                {
                    int off = 16 + stackIdx * 8;
                    prologMoves.push_back(BE::AArch64::createInstr2(
                        BE::AArch64::Operator::LDR, new BE::RegOperand(p), new BE::AArch64::MemOperand(BE::AArch64::PR::x29, off)));
                    stackIdx++;
                }
                intIdx++;
            }
        }

        // Insert at the very beginning of entry block
        entry->insts.insert(entry->insts.begin(), prologMoves.begin(), prologMoves.end());
    }
}  // namespace BE::AArch64::Passes::Lowering
