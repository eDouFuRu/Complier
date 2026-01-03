#include <backend/targets/aarch64/passes/lowering/phi_elimination.h>
#include <debug.h>
#include <algorithm>
#include <transfer.h>

namespace BE::AArch64::Passes::Lowering
{
    using namespace BE;

    static Operand* cloneOperand(Operand* op)
    {
        if (!op) return nullptr;
        if (auto* r = dynamic_cast<RegOperand*>(op)) return new RegOperand(r->reg);
        if (auto* i = dynamic_cast<I32Operand*>(op)) return new I32Operand(i->val);
        if (auto* f = dynamic_cast<F32Operand*>(op)) return new F32Operand(f->val);
        // FrameIndexOperand should not appear in Phi
        return nullptr;
    }

    struct Copy
    {
        Register dst;
        Operand* src;  // owned
    };

    static bool isRegSrc(Operand* op, const Register& r)
    {
        if (auto* ro = dynamic_cast<RegOperand*>(op)) return ro->reg == r;
        return false;
    }

    static Register chooseTemp(const Register& like)
    {
        // Create a fresh vreg as temp to break cycles
        return getVReg(like.dt);
    }

    static std::vector<BE::MInstruction*> buildCopySequence(std::vector<Copy>& copies)
    {
        std::vector<BE::MInstruction*> seq;
        // Parallel copy resolution
        while (!copies.empty())
        {
            // Find a copy whose dst is not used as src in others
            int idx = -1;
            for (int i = 0; i < static_cast<int>(copies.size()); ++i)
            {
                bool dstUsed = false;
                for (int j = 0; j < static_cast<int>(copies.size()); ++j)
                {
                    if (i == j) continue;
                    if (isRegSrc(copies[j].src, copies[i].dst))
                    {
                        dstUsed = true;
                        break;
                    }
                }
                if (!dstUsed)
                {
                    idx = i;
                    break;
                }
            }

            if (idx >= 0)
            {
                auto c = copies[idx];
                seq.push_back(BE::createMove(new RegOperand(c.dst), c.src));
                copies.erase(copies.begin() + idx);
                continue;
            }

            // Cycle: break it with a temp
            auto c0 = copies.back();
            copies.pop_back();

            Register tmp = chooseTemp(c0.dst);
            seq.push_back(BE::createMove(new RegOperand(tmp), c0.src));
            // Now replace src of the original copy with tmp and put it back
            c0.src = new RegOperand(tmp);
            copies.push_back(c0);
        }

        return seq;
    }

    void PhiEliminationPass::runOnModule(BE::Module& module, const BE::Targeting::TargetInstrAdapter* adapter)
    {
        if (module.functions.empty()) return;
        for (auto* func : module.functions) runOnFunction(func, adapter);
    }

    void PhiEliminationPass::runOnFunction(BE::Function* func, const BE::Targeting::TargetInstrAdapter* adapter)
    {
        if (!func || func->blocks.empty()) return;
        if (!adapter) return;

        // Build predecessor map via scanning branch targets.
        std::map<uint32_t, std::vector<uint32_t>> preds;
        for (auto& [bid, blk] : func->blocks)
        {
            if (!blk) continue;
            for (auto* inst : blk->insts)
            {
                if (!inst) continue;
                if (adapter->isUncondBranch(inst) || adapter->isCondBranch(inst))
                {
                    int t = adapter->extractBranchTarget(inst);
                    if (t >= 0) preds[static_cast<uint32_t>(t)].push_back(bid);
                }
            }
        }

        for (auto& [bid, blk] : func->blocks)
        {
            if (!blk) continue;

            // Collect phi instructions in this block
            std::vector<BE::PhiInst*> phis;
            for (auto* mi : blk->insts)
                if (mi && mi->kind == BE::InstKind::PHI) phis.push_back(dynamic_cast<BE::PhiInst*>(mi));
            if (phis.empty()) continue;

            // For each predecessor, create a parallel copy list
            for (uint32_t pbid : preds[bid])
            {
                auto pit = func->blocks.find(pbid);
                if (pit == func->blocks.end() || !pit->second) continue;
                auto* predBlk = pit->second;

                std::vector<Copy> copies;
                copies.reserve(phis.size());

                for (auto* phi : phis)
                {
                    if (!phi) continue;
                    auto it = phi->incomingVals.find(pbid);
                    if (it == phi->incomingVals.end()) continue;
                    Operand* src = cloneOperand(it->second);
                    if (!src) continue;
                    copies.push_back(Copy{phi->resReg, src});
                }

                if (!copies.empty())
                {
                    // Find insertion point: before the first terminator (branch/ret)
                    auto insertPos = predBlk->insts.end();
                    for (auto it = predBlk->insts.begin(); it != predBlk->insts.end(); ++it)
                    {
                        if (adapter->isReturn(*it) || adapter->isUncondBranch(*it) || adapter->isCondBranch(*it))
                        {
                            insertPos = it;
                            break;
                        }
                    }

                    auto seq = buildCopySequence(copies);
                    if (!seq.empty()) predBlk->insts.insert(insertPos, seq.begin(), seq.end());
                }
            }

            // Remove phi instructions from block
            for (auto it = blk->insts.begin(); it != blk->insts.end();)
            {
                auto* mi = *it;
                if (mi && mi->kind == BE::InstKind::PHI)
                {
                    it = blk->insts.erase(it);
                    BE::MInstruction::delInst(mi);
                    continue;
                }
                ++it;
            }
        }
    }
}  // namespace BE::AArch64::Passes::Lowering
