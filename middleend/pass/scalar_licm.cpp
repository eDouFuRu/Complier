#include <middleend/pass/scalar_licm.h>

#include <middleend/module/ir_block.h>
#include <middleend/module/ir_function.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>
#include <middleend/pass/analysis/dominfo.h>

#include <algorithm>
#include <cstddef>
#include <deque>
#include <unordered_map>
#include <unordered_set>
#include <utility>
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

        static void collectUsedRegs(Instruction* inst, std::vector<size_t>& out)
        {
            out.clear();
            auto add = [&](Operand* op) {
                if (!isReg(op)) return;
                out.push_back(op->getRegNum());
            };

            if (auto* a = dynamic_cast<ArithmeticInst*>(inst))
            {
                add(a->lhs);
                add(a->rhs);
                return;
            }

            switch (inst->opcode)
            {
                case Operator::ICMP:
                {
                    auto* i = static_cast<IcmpInst*>(inst);
                    add(i->lhs);
                    add(i->rhs);
                    break;
                }
                case Operator::FCMP:
                {
                    auto* i = static_cast<FcmpInst*>(inst);
                    add(i->lhs);
                    add(i->rhs);
                    break;
                }
                case Operator::ZEXT:
                {
                    auto* i = static_cast<ZextInst*>(inst);
                    add(i->src);
                    break;
                }
                case Operator::SITOFP:
                {
                    auto* i = static_cast<SI2FPInst*>(inst);
                    add(i->src);
                    break;
                }
                case Operator::FPTOSI:
                {
                    auto* i = static_cast<FP2SIInst*>(inst);
                    add(i->src);
                    break;
                }
                case Operator::GETELEMENTPTR:
                {
                    auto* i = static_cast<GEPInst*>(inst);
                    add(i->basePtr);
                    for (auto* idx : i->idxs) add(idx);
                    break;
                }
                case Operator::LOAD:
                {
                    auto* i = static_cast<LoadInst*>(inst);
                    add(i->ptr);
                    break;
                }
                case Operator::STORE:
                {
                    auto* i = static_cast<StoreInst*>(inst);
                    add(i->val);
                    add(i->ptr);
                    break;
                }
                case Operator::BR_COND:
                {
                    auto* i = static_cast<BrCondInst*>(inst);
                    add(i->cond);
                    break;
                }
                case Operator::CALL:
                {
                    auto* i = static_cast<CallInst*>(inst);
                    for (auto& [t, a] : i->args)
                    {
                        (void)t;
                        add(a);
                    }
                    break;
                }
                case Operator::RET:
                {
                    auto* i = static_cast<RetInst*>(inst);
                    if (i->res) add(i->res);
                    break;
                }
                case Operator::PHI:
                {
                    auto* i = static_cast<PhiInst*>(inst);
                    for (auto& [lbl, val] : i->incomingVals)
                    {
                        (void)lbl;
                        add(val);
                    }
                    break;
                }
                default: break;
            }

            // dedup for stable checks
            std::sort(out.begin(), out.end());
            out.erase(std::unique(out.begin(), out.end()), out.end());
        }

        static bool isHoistCandidate(Instruction* inst)
        {
            if (!inst) return false;
            if (inst->isTerminator()) return false;
            if (inst->opcode == Operator::PHI) return false;
            if (inst->opcode == Operator::ALLOCA) return false;
            if (inst->opcode == Operator::STORE) return false;
            if (inst->opcode == Operator::CALL) return false;
            if (inst->opcode == Operator::LOAD) return false;

            // Pure scalar/pointer arithmetic + casts + comparisons.
            if (dynamic_cast<ArithmeticInst*>(inst)) return true;

            switch (inst->opcode)
            {
                case Operator::ICMP:
                case Operator::FCMP:
                case Operator::ZEXT:
                case Operator::SITOFP:
                case Operator::FPTOSI:
                case Operator::GETELEMENTPTR: return true;
                default: return false;
            }
        }

        struct DomTime
        {
            std::vector<int> tin;
            std::vector<int> tout;
            int              timer{0};
        };

        static void dfsDom(const std::vector<std::vector<int>>& tree, int u, DomTime& dt)
        {
            dt.tin[u] = ++dt.timer;
            for (int v : tree[u])
            {
                if (v < 0) continue;
                if (v >= (int)dt.tin.size()) continue;
                if (dt.tin[v] != 0) continue;
                dfsDom(tree, v, dt);
            }
            dt.tout[u] = ++dt.timer;
        }

        static DomTime buildDomTime(const std::vector<std::vector<int>>& domTree)
        {
            DomTime dt;
            dt.tin.assign(domTree.size(), 0);
            dt.tout.assign(domTree.size(), 0);
            dt.timer = 0;
            if (!domTree.empty()) dfsDom(domTree, 0, dt);
            return dt;
        }

        static bool dominates(const DomTime& dt, size_t a, size_t b)
        {
            if (a >= dt.tin.size() || b >= dt.tin.size()) return false;
            if (dt.tin[a] == 0 || dt.tin[b] == 0) return false;
            return dt.tin[a] <= dt.tin[b] && dt.tout[b] <= dt.tout[a];
        }

        static void insertBeforeTerminator(Block& b, Instruction* inst)
        {
            auto it = std::find_if(b.insts.begin(), b.insts.end(), [](Instruction* i) { return i->isTerminator(); });
            b.insts.insert(it, inst);
        }

        static bool rewriteEdgeTarget(Block& pred, size_t oldTarget, size_t newTarget)
        {
            Instruction* term = getTerminator(pred);
            if (!term) return false;
            if (term->opcode == Operator::BR_UNCOND)
            {
                auto* br = static_cast<BrUncondInst*>(term);
                if (auto* t = dynamic_cast<LabelOperand*>(br->target))
                {
                    if (t->lnum == oldTarget)
                    {
                        br->target = getLabelOperand(newTarget);
                        return true;
                    }
                }
                return false;
            }
            if (term->opcode == Operator::BR_COND)
            {
                auto* br = static_cast<BrCondInst*>(term);
                bool  changed = false;
                if (auto* t = dynamic_cast<LabelOperand*>(br->trueTar))
                {
                    if (t->lnum == oldTarget)
                    {
                        br->trueTar = getLabelOperand(newTarget);
                        changed = true;
                    }
                }
                if (auto* f = dynamic_cast<LabelOperand*>(br->falseTar))
                {
                    if (f->lnum == oldTarget)
                    {
                        br->falseTar = getLabelOperand(newTarget);
                        changed = true;
                    }
                }
                return changed;
            }
            return false;
        }

        static void replacePhiIncomingLabel(Block& b, size_t oldPred, size_t newPred)
        {
            auto* oldLbl = getLabelOperand(oldPred);
            auto* newLbl = getLabelOperand(newPred);
            for (auto it = b.insts.begin(); it != b.insts.end(); ++it)
            {
                if ((*it)->opcode != Operator::PHI) break;
                auto* phi = static_cast<PhiInst*>(*it);
                auto  inIt = phi->incomingVals.find(oldLbl);
                if (inIt == phi->incomingVals.end()) continue;
                Operand* val = inIt->second;
                phi->incomingVals.erase(inIt);
                phi->addIncoming(val, newLbl);
            }
        }

        static void buildUseLists(Function& function,
            std::unordered_map<size_t, std::vector<Instruction*>>& users)
        {
            std::vector<size_t> regs;
            for (auto& [bid, b] : function.blocks)
            {
                (void)bid;
                for (auto* inst : b->insts)
                {
                    collectUsedRegs(inst, regs);
                    for (size_t r : regs) users[r].push_back(inst);
                }
            }
        }

    }  // namespace

    void ScalarLICMPass::runOnFunction(Function& function)
    {
        auto* cfg = Analysis::AM.get<Analysis::CFG>(function);
        if (!cfg) return;
        auto* domInfo = Analysis::AM.get<Analysis::DomInfo>(function);
        if (!domInfo) return;

        DomTime dt = buildDomTime(domInfo->getDomTree());

        // Map instruction to its parent block id (stable for this pass).
        std::unordered_map<Instruction*, size_t> inst2block;
        inst2block.reserve(function.blocks.size() * 64);
        for (auto& [bid, b] : function.blocks)
        {
            for (auto* inst : b->insts) inst2block[inst] = bid;
        }

        // reg -> defining instruction and defining block
        std::unordered_map<size_t, Instruction*> regDef;
        std::unordered_map<size_t, size_t>       regDefBlock;
        regDef.reserve(function.getMaxReg() + 1);
        regDefBlock.reserve(function.getMaxReg() + 1);

        for (auto& [bid, b] : function.blocks)
        {
            for (auto* inst : b->insts)
            {
                Operand* def = defRegOperand(inst);
                if (!def || !isReg(def)) continue;
                size_t r = def->getRegNum();
                regDef[r] = inst;
                regDefBlock[r] = bid;
            }
        }

        // Function args are defined outside any loop.
        std::unordered_set<size_t> argRegs;
        if (function.funcDef)
        {
            for (auto& [t, op] : function.funcDef->argRegs)
            {
                (void)t;
                if (isReg(op)) argRegs.insert(op->getRegNum());
            }
        }

        std::unordered_map<size_t, std::vector<Instruction*>> users;
        users.reserve(function.getMaxReg() + 1);
        buildUseLists(function, users);

        // Collect backedges: u -> v where v dominates u.
        std::unordered_map<size_t, std::vector<size_t>> header2latches;
        for (size_t u = 0; u < cfg->G_id.size(); ++u)
        {
            for (size_t v : cfg->G_id[u])
            {
                if (dominates(dt, v, u)) header2latches[v].push_back(u);
            }
        }

        bool changed = false;

        for (auto& [header, latches] : header2latches)
        {
            if (function.blocks.find(header) == function.blocks.end()) continue;
            if (latches.empty()) continue;

            // Build natural loop blocks as union of loops from each latch.
            std::unordered_set<size_t> loopBlocks;
            loopBlocks.insert(header);
            for (size_t latch : latches)
            {
                if (function.blocks.find(latch) == function.blocks.end()) continue;
                loopBlocks.insert(latch);

                std::deque<size_t> wl;
                wl.push_back(latch);
                while (!wl.empty())
                {
                    size_t x = wl.front();
                    wl.pop_front();
                    for (size_t p : cfg->invG_id[x])
                    {
                        if (function.blocks.find(p) == function.blocks.end()) continue;
                        if (loopBlocks.insert(p).second)
                        {
                            if (p != header) wl.push_back(p);
                        }
                    }
                }
            }

            // Predecessors of header that are outside the loop.
            std::vector<size_t> outsidePreds;
            for (size_t p : cfg->invG_id[header])
            {
                if (loopBlocks.find(p) == loopBlocks.end()) outsidePreds.push_back(p);
            }
            if (outsidePreds.empty()) continue;

            // Ensure header exists and is reachable.
            Block* headerBlock = function.getBlock(header);
            if (!headerBlock) continue;

            // Ensure a preheader by splitting edges when needed.
            Block* preheader = nullptr;
            size_t preheaderId = (size_t)-1;

            auto makePreheader = [&]() {
                Block* b = function.createBlock();
                preheaderId = b->blockId;
                // preheader ends with br to header
                b->insts.push_back(new BrUncondInst(getLabelOperand(header)));
                return b;
            };

            if (outsidePreds.size() == 1)
            {
                size_t p = outsidePreds[0];
                // If the edge is already a clean preheader (single successor), reuse; otherwise split the edge.
                bool singleSuccToHeader = false;
                if (p < cfg->G_id.size())
                {
                    singleSuccToHeader = (cfg->G_id[p].size() == 1 && cfg->G_id[p][0] == header);
                }

                if (singleSuccToHeader)
                {
                    preheader = function.getBlock(p);
                    if (!preheader) continue;
                    preheaderId = p;
                }
                else
                {
                    preheader = makePreheader();
                    // Redirect p -> header to p -> preheader.
                    Block* predBlock = function.getBlock(p);
                    if (!predBlock) continue;
                    if (!rewriteEdgeTarget(*predBlock, header, preheaderId)) continue;
                    // Update header phi incoming label p -> preheader.
                    replacePhiIncomingLabel(*headerBlock, p, preheaderId);
                    changed = true;
                }
            }
            else
            {
                // Multiple outside preds: create a shared preheader and add phis to preserve header-phi semantics.
                preheader = makePreheader();

                // For each outside pred, redirect edge to preheader.
                for (size_t p : outsidePreds)
                {
                    Block* predBlock = function.getBlock(p);
                    if (!predBlock) continue;
                    rewriteEdgeTarget(*predBlock, header, preheaderId);
                }

                // For each phi in header, create a phi in preheader that merges outside incoming values.
                std::vector<Instruction*> newPrePhis;
                for (auto it = headerBlock->insts.begin(); it != headerBlock->insts.end(); ++it)
                {
                    if ((*it)->opcode != Operator::PHI) break;
                    auto* phi = static_cast<PhiInst*>(*it);

                    size_t newReg = function.getNewRegId();
                    auto*  newRegOp = getRegOperand(newReg);
                    auto*  prePhi = new PhiInst(phi->dt, newRegOp);

                    // Collect outside incoming.
                    for (size_t p : outsidePreds)
                    {
                        auto* lbl = getLabelOperand(p);
                        auto inIt = phi->incomingVals.find(lbl);
                        if (inIt != phi->incomingVals.end()) prePhi->addIncoming(inIt->second, lbl);
                    }

                    // Remove outside incoming from header phi.
                    for (size_t p : outsidePreds)
                    {
                        auto* lbl = getLabelOperand(p);
                        auto inIt = phi->incomingVals.find(lbl);
                        if (inIt != phi->incomingVals.end()) phi->incomingVals.erase(inIt);
                    }
                    // Add single incoming from preheader.
                    phi->addIncoming(newRegOp, getLabelOperand(preheaderId));

                    newPrePhis.push_back(prePhi);
                }

                // Insert new phis at preheader start (before its terminator).
                preheader->insts.insert(preheader->insts.begin(), newPrePhis.begin(), newPrePhis.end());

                changed = true;
            }

            if (!preheader) continue;

            // Compute invariance within this loop.
            std::unordered_set<size_t> loopDefinedRegs;
            loopDefinedRegs.reserve(function.getMaxReg() / 2 + 1);
            for (size_t bid : loopBlocks)
            {
                auto it = function.blocks.find(bid);
                if (it == function.blocks.end()) continue;
                for (auto* inst : it->second->insts)
                {
                    Operand* def = defRegOperand(inst);
                    if (def && isReg(def)) loopDefinedRegs.insert(def->getRegNum());
                }
            }

            auto isInvariantReg = [&](size_t r, const std::unordered_set<size_t>& invariantRegs) {
                if (argRegs.find(r) != argRegs.end()) return true;
                return loopDefinedRegs.find(r) == loopDefinedRegs.end() || invariantRegs.find(r) != invariantRegs.end();
            };

            // Latches must be dominated by hoisted instruction's original block.
            auto dominatesAllLatches = [&](size_t instBlock) {
                for (size_t latch : latches)
                {
                    if (!dominates(dt, instBlock, latch)) return false;
                }
                return true;
            };

            // Fixed-point hoisting.
            std::unordered_set<size_t> invariantRegs;
            invariantRegs.reserve(loopDefinedRegs.size() / 2 + 1);

            bool localChange = true;
            std::vector<size_t> used;

            while (localChange)
            {
                localChange = false;

                for (size_t bid : loopBlocks)
                {
                    if (bid == header) {
                        // header phis are not movable; still scan non-phi insts.
                    }
                    Block* b = function.getBlock(bid);
                    if (!b) continue;

                    for (auto it = b->insts.begin(); it != b->insts.end();)
                    {
                        Instruction* inst = *it;

                        Operand* def = defRegOperand(inst);
                        if (!def || !isReg(def) || !isHoistCandidate(inst))
                        {
                            ++it;
                            continue;
                        }

                        size_t defReg = def->getRegNum();
                        if (invariantRegs.find(defReg) != invariantRegs.end())
                        {
                            ++it;
                            continue;
                        }

                        // Must execute every iteration that reaches latch.
                        if (!dominatesAllLatches(bid))
                        {
                            ++it;
                            continue;
                        }

                        collectUsedRegs(inst, used);
                        bool operandsInvariant = true;
                        for (size_t r : used)
                        {
                            if (!isInvariantReg(r, invariantRegs))
                            {
                                operandsInvariant = false;
                                break;
                            }
                        }
                        if (!operandsInvariant)
                        {
                            ++it;
                            continue;
                        }

                        // Ensure hoisted def dominates all its uses.
                        auto uit = users.find(defReg);
                        if (uit != users.end())
                        {
                            bool ok = true;
                            for (Instruction* u : uit->second)
                            {
                                auto bit = inst2block.find(u);
                                if (bit == inst2block.end()) continue;
                                size_t useBid = bit->second;
                                if (!dominates(dt, preheaderId, useBid))
                                {
                                    ok = false;
                                    break;
                                }
                            }
                            if (!ok)
                            {
                                ++it;
                                continue;
                            }
                        }

                        // Hoist: remove from loop block, insert into preheader.
                        it = b->insts.erase(it);
                        insertBeforeTerminator(*preheader, inst);
                        inst2block[inst] = preheaderId;
                        invariantRegs.insert(defReg);
                        localChange = true;
                        changed = true;
                    }
                }
            }
        }

        if (changed)
        {
            Analysis::AM.invalidate(function);
        }
    }

}  // namespace ME
