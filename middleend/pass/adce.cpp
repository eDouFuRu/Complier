#include <middleend/pass/adce.h>

#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>
#include <middleend/pass/analysis/postdominfo.h>
#include <middleend/pass/remove_unreachable.h>
#include <middleend/visitor/utils/getter_visitor.h>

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

        static bool hasPhiPrefix(const Block& b)
        {
            for (auto* inst : b.insts)
            {
                return inst && inst->opcode == Operator::PHI;
            }
            return false;
        }

        // A trivial forwarding block is a block that contains only one terminator:
        //   br label %X
        // and has no PHI nodes (otherwise the predecessor label matters).
        static bool isTrivialForwardingTo(Function& func, size_t blkLabel, size_t expectedTarget)
        {
            auto* blk = func.getBlock(blkLabel);
            if (!blk) return false;
            if (hasPhiPrefix(*blk)) return false;
            if (blk->insts.size() != 1) return false;
            Instruction* term = blk->insts.back();
            if (!term || term->opcode != Operator::BR_UNCOND) return false;
            auto* br = static_cast<BrUncondInst*>(term);
            auto* to = dynamic_cast<LabelOperand*>(br->target);
            if (!to) return false;
            return to->lnum == expectedTarget;
        }

    }  // namespace

    void ADCEPass::runOnFunction(Function& function)
    {
        auto* cfg = Analysis::AM.get<Analysis::CFG>(function);
        if (!cfg) return;

        auto* postDom = Analysis::AM.get<Analysis::PostDomInfo>(function);

        // Build def map (+ inst -> block mapping for liveness propagation).
        std::unordered_map<size_t, Instruction*> defInst;
        std::unordered_map<Instruction*, size_t> inst2block;
        defInst.reserve(function.getMaxReg() + 1);
        inst2block.reserve(function.getMaxReg() + 1);
        for (auto& [bid, b] : cfg->id2block)
        {
            (void)bid;
            for (auto* inst : b->insts)
            {
                inst2block[inst] = bid;
                Operand* def = ME::getDefRegOperand(inst);
                if (def && isReg(def)) defInst[def->getRegNum()] = inst;
            }
        }

        // Mark live instructions.
        std::unordered_set<Instruction*> liveInst;
        std::unordered_set<size_t>       liveBlocks;
        std::deque<Instruction*>         work;
        std::deque<size_t>               blockWork;

        // Build control-dependence reverse edges using post-dominance frontier:
        // controllersOf[b] = all blocks c such that b is control-dependent on c.
        std::vector<std::vector<size_t>> controllersOf;
        if (postDom)
        {
            const auto& pdf = postDom->getPostDomFrontier();
            controllersOf.resize(pdf.size());
            for (size_t c = 0; c < pdf.size(); ++c)
            {
                for (int b : pdf[c])
                {
                    if (b < 0) continue;
                    size_t bb = (size_t)b;
                    if (bb >= controllersOf.size()) continue;
                    controllersOf[bb].push_back(c);
                }
            }
        }

        for (auto& [bid, b] : cfg->id2block)
        {
            (void)bid;
            for (auto* inst : b->insts)
            {
                if (!isEssential(inst)) continue;
                if (liveInst.insert(inst).second)
                {
                    work.push_back(inst);
                    if (liveBlocks.insert(bid).second) blockWork.push_back(bid);
                }
            }
        }

        // Combined fixpoint:
        // - data dependence: used-reg -> def inst
        // - control dependence: live block -> controlling conditional branches (via postdom frontier)
        while (!work.empty() || !blockWork.empty())
        {
            while (!work.empty())
            {
                Instruction* cur = work.front();
                work.pop_front();

                ME::forEachUsedReg(cur, [&](size_t r) {
                    auto it = defInst.find(r);
                    if (it == defInst.end()) return;
                    Instruction* d = it->second;
                    if (liveInst.insert(d).second)
                    {
                        work.push_back(d);
                        auto itB = inst2block.find(d);
                        if (itB != inst2block.end())
                        {
                            size_t bid = itB->second;
                            if (liveBlocks.insert(bid).second) blockWork.push_back(bid);
                        }
                    }
                });
            }

            while (!blockWork.empty())
            {
                size_t b = blockWork.front();
                blockWork.pop_front();

                if (!postDom) continue;
                if (b >= controllersOf.size()) continue;
                for (size_t c : controllersOf[b])
                {
                    if (liveBlocks.insert(c).second) blockWork.push_back(c);

                    auto* cb = function.getBlock(c);
                    if (!cb) continue;
                    Instruction* term = getTerminator(*cb);
                    if (!term) continue;
                    if (term->opcode != Operator::BR_COND) continue;
                    if (liveInst.insert(term).second) work.push_back(term);
                }
            }
        }

        // Compute needed blocks: blocks that can reach a live block (reverse traversal), plus entry.
        std::unordered_set<size_t> needed;
        std::deque<size_t>         q;
        for (size_t bid : liveBlocks)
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

        // Any conditional branch that still needs to distinguish two kept successors must keep its condition.
        // Otherwise, we may end up with `br i1 %reg_x` where `%reg_x`'s definition got deleted.
        for (auto& [bid, b] : function.blocks)
        {
            if (!b) continue;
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
            if (!(tNeeded && fNeeded)) continue;

            if (liveInst.insert(term).second) work.push_back(term);
        }

        while (!work.empty())
        {
            Instruction* cur = work.front();
            work.pop_front();

            ME::forEachUsedReg(cur, [&](size_t r) {
                auto it = defInst.find(r);
                if (it == defInst.end()) return;
                Instruction* d = it->second;
                if (liveInst.insert(d).second)
                {
                    work.push_back(d);
                    auto itB = inst2block.find(d);
                    if (itB != inst2block.end())
                    {
                        size_t bb = itB->second;
                        liveBlocks.insert(bb);
                    }
                }
            });
        }

        // Note: branch conditions are kept via control-dependence propagation (PostDom frontier).
        // If postDom is unavailable, the pass behaves as conservative data-dependence DCE.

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

            // CFG fold: if one target is a trivial forwarding block to the other target,
            // then the conditional branch is redundant and its condition becomes dead.
            // Only do this when the final target has no PHI prefix (otherwise changing
            // the predecessor label would change PHI selection semantics).
            if (auto* falseBlk = function.getBlock(f->lnum);
                falseBlk && !hasPhiPrefix(*falseBlk) && isTrivialForwardingTo(function, t->lnum, f->lnum))
            {
                if (auto* dropBlock = function.getBlock(t->lnum)) dropPhiIncomingFromPred(*dropBlock, bid);
                auto it = std::find(b->insts.begin(), b->insts.end(), term);
                if (it != b->insts.end())
                {
                    delete *it;
                    *it = new BrUncondInst(getLabelOperand(f->lnum));
                }
                continue;
            }

            if (auto* trueBlk = function.getBlock(t->lnum);
                trueBlk && !hasPhiPrefix(*trueBlk) && isTrivialForwardingTo(function, f->lnum, t->lnum))
            {
                if (auto* dropBlock = function.getBlock(f->lnum)) dropPhiIncomingFromPred(*dropBlock, bid);
                auto it = std::find(b->insts.begin(), b->insts.end(), term);
                if (it != b->insts.end())
                {
                    delete *it;
                    *it = new BrUncondInst(getLabelOperand(t->lnum));
                }
                continue;
            }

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

        // After dead instruction deletion, some blocks may become trivial forwarders.
        // Fold redundant conditional branches again so their conditions become dead.
        for (auto& [bid, b] : function.blocks)
        {
            (void)bid;
            if (!b) continue;
            Instruction* term = getTerminator(*b);
            if (!term) continue;
            if (term->opcode != Operator::BR_COND) continue;

            auto* br = static_cast<BrCondInst*>(term);
            auto* t  = dynamic_cast<LabelOperand*>(br->trueTar);
            auto* f  = dynamic_cast<LabelOperand*>(br->falseTar);
            if (!t || !f) continue;

            if (auto* falseBlk = function.getBlock(f->lnum);
                falseBlk && !hasPhiPrefix(*falseBlk) && isTrivialForwardingTo(function, t->lnum, f->lnum))
            {
                if (auto* dropBlock = function.getBlock(t->lnum)) dropPhiIncomingFromPred(*dropBlock, bid);
                auto it = std::find(b->insts.begin(), b->insts.end(), term);
                if (it != b->insts.end())
                {
                    delete *it;
                    *it = new BrUncondInst(getLabelOperand(f->lnum));
                }
                continue;
            }

            if (auto* trueBlk = function.getBlock(t->lnum);
                trueBlk && !hasPhiPrefix(*trueBlk) && isTrivialForwardingTo(function, f->lnum, t->lnum))
            {
                if (auto* dropBlock = function.getBlock(f->lnum)) dropPhiIncomingFromPred(*dropBlock, bid);
                auto it = std::find(b->insts.begin(), b->insts.end(), term);
                if (it != b->insts.end())
                {
                    delete *it;
                    *it = new BrUncondInst(getLabelOperand(t->lnum));
                }
                continue;
            }
        }

        // Folding may make previously-live condition computations dead.
        // Run a small, safe fixpoint DCE sweep: delete non-essential, non-terminator
        // def instructions whose result register is unused.
        for (;;)
        {
            std::unordered_set<size_t> usedRegs;
            usedRegs.reserve(function.getMaxReg() + 1);

            for (auto& [bid, b] : function.blocks)
            {
                (void)bid;
                if (!b) continue;
                for (auto* inst : b->insts)
                {
                    if (!inst) continue;
                    ME::forEachUsedReg(inst, [&](size_t r) { usedRegs.insert(r); });
                }
            }

            bool changed = false;
            for (auto& [bid, b] : function.blocks)
            {
                (void)bid;
                if (!b) continue;
                Instruction* term = getTerminator(*b);
                for (auto it = b->insts.begin(); it != b->insts.end();)
                {
                    Instruction* inst = *it;
                    if (!inst || inst == term)
                    {
                        ++it;
                        continue;
                    }
                    if (inst->opcode == Operator::PHI || isEssential(inst))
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
                    if (usedRegs.find(def->getRegNum()) != usedRegs.end())
                    {
                        ++it;
                        continue;
                    }

                    delete inst;
                    it = b->insts.erase(it);
                    changed = true;
                }
            }

            if (!changed) break;
        }

        // Clean up phis and unreachable blocks.
        cleanupPhiIncoming(function);

        ME::RemoveUnreachablePass ru;
        ru.runOnFunction(function);

        Analysis::AM.invalidate(function);
    }

}  // namespace ME
