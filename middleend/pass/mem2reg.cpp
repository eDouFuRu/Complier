#include <middleend/pass/mem2reg.h>

#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>
#include <middleend/pass/analysis/dominfo.h>

#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ME
{
    using ReplaceMap = std::unordered_map<size_t, Operand*>;

    static Operand* resolveReplacement(Operand* op, ReplaceMap& repl, std::unordered_set<size_t>& visiting)
    {
        if (!op) return op;
        if (op->getType() != OperandType::REG) return op;
        size_t r = static_cast<RegOperand*>(op)->regNum;
        auto   it = repl.find(r);
        if (it == repl.end()) return op;
        if (visiting.count(r)) return op;  // cycle guard
        visiting.insert(r);
        Operand* resolved = resolveReplacement(it->second, repl, visiting);
        it->second        = resolved;
        visiting.erase(r);
        return resolved;
    }

    static void normalizeReplaceMap(ReplaceMap& repl)
    {
        std::unordered_set<size_t> visiting;
        for (auto& [k, v] : repl)
        {
            visiting.clear();
            v = resolveReplacement(v, repl, visiting);
        }
    }

    static void replaceSrcOperand(Operand*& op, const ReplaceMap& repl)
    {
        if (!op) return;
        if (op->getType() != OperandType::REG) return;
        auto* regOp = static_cast<RegOperand*>(op);
        auto  it    = repl.find(regOp->regNum);
        if (it == repl.end()) return;
        op = it->second;
    }

    static void applyReplacementsToSources(Instruction* inst, const ReplaceMap& repl)
    {
        if (!inst) return;
        switch (inst->opcode)
        {
            case Operator::LOAD: {
                auto* i = static_cast<LoadInst*>(inst);
                replaceSrcOperand(i->ptr, repl);
                break;
            }
            case Operator::STORE: {
                auto* i = static_cast<StoreInst*>(inst);
                replaceSrcOperand(i->ptr, repl);
                replaceSrcOperand(i->val, repl);
                break;
            }
            case Operator::ADD:
            case Operator::SUB:
            case Operator::MUL:
            case Operator::DIV:
            case Operator::MOD:
            case Operator::BITXOR:
            case Operator::BITAND:
            case Operator::SHL:
            case Operator::ASHR:
            case Operator::LSHR:
            case Operator::FADD:
            case Operator::FSUB:
            case Operator::FMUL:
            case Operator::FDIV: {
                auto* i = static_cast<ArithmeticInst*>(inst);
                replaceSrcOperand(i->lhs, repl);
                replaceSrcOperand(i->rhs, repl);
                break;
            }
            case Operator::ICMP: {
                auto* i = static_cast<IcmpInst*>(inst);
                replaceSrcOperand(i->lhs, repl);
                replaceSrcOperand(i->rhs, repl);
                break;
            }
            case Operator::FCMP: {
                auto* i = static_cast<FcmpInst*>(inst);
                replaceSrcOperand(i->lhs, repl);
                replaceSrcOperand(i->rhs, repl);
                break;
            }
            case Operator::BR_COND: {
                auto* i = static_cast<BrCondInst*>(inst);
                replaceSrcOperand(i->cond, repl);
                break;
            }
            case Operator::CALL: {
                auto* i = static_cast<CallInst*>(inst);
                for (auto& arg : i->args) replaceSrcOperand(arg.second, repl);
                break;
            }
            case Operator::RET: {
                auto* i = static_cast<RetInst*>(inst);
                replaceSrcOperand(i->res, repl);
                break;
            }
            case Operator::GETELEMENTPTR: {
                auto* i = static_cast<GEPInst*>(inst);
                replaceSrcOperand(i->basePtr, repl);
                for (auto*& idx : i->idxs) replaceSrcOperand(idx, repl);
                break;
            }
            case Operator::FPTOSI: {
                auto* i = static_cast<FP2SIInst*>(inst);
                replaceSrcOperand(i->src, repl);
                break;
            }
            case Operator::SITOFP: {
                auto* i = static_cast<SI2FPInst*>(inst);
                replaceSrcOperand(i->src, repl);
                break;
            }
            case Operator::ZEXT: {
                auto* i = static_cast<ZextInst*>(inst);
                replaceSrcOperand(i->src, repl);
                break;
            }
            case Operator::PHI: {
                auto* i = static_cast<PhiInst*>(inst);
                std::map<Operand*, Operand*> newIncoming;
                for (auto& [lbl, val] : i->incomingVals)
                {
                    Operand* newVal = val;
                    replaceSrcOperand(newVal, repl);
                    newIncoming[lbl] = newVal;
                }
                i->incomingVals.swap(newIncoming);
                break;
            }
            default: break;
        }
    }

    static Operand* makeZeroValue(DataType dt)
    {
        if (dt == DataType::F32) return getImmeF32Operand(0.0f);
        return getImmeI32Operand(0);
    }

    struct AllocaInfo
    {
        AllocaInst* alloca = nullptr;
        DataType    dt     = DataType::UNK;
        bool        promotable = true;

        std::unordered_set<size_t> defBlocks;
        std::unordered_set<size_t> useBlocks;
        std::unordered_set<size_t> allAccessBlocks;
        bool                       hasLoad = false;
        bool                       hasStore = false;
        bool                       otherUse = false;
    };

    static bool operandIsRegWith(Operand* op, size_t reg)
    {
        return op && op->getType() == OperandType::REG && static_cast<RegOperand*>(op)->regNum == reg;
    }

    static void forEachOperand(Instruction* inst, const std::function<void(Operand*&)>& fn)
    {
        if (!inst) return;
        switch (inst->opcode)
        {
            case Operator::LOAD: {
                auto* i = static_cast<LoadInst*>(inst);
                fn(i->ptr);
                fn(i->res);
                break;
            }
            case Operator::STORE: {
                auto* i = static_cast<StoreInst*>(inst);
                fn(i->ptr);
                fn(i->val);
                break;
            }
            case Operator::ADD:
            case Operator::SUB:
            case Operator::MUL:
            case Operator::DIV:
            case Operator::MOD:
            case Operator::BITXOR:
            case Operator::BITAND:
            case Operator::SHL:
            case Operator::ASHR:
            case Operator::LSHR:
            case Operator::FADD:
            case Operator::FSUB:
            case Operator::FMUL:
            case Operator::FDIV: {
                auto* i = static_cast<ArithmeticInst*>(inst);
                fn(i->lhs);
                fn(i->rhs);
                fn(i->res);
                break;
            }
            case Operator::ICMP: {
                auto* i = static_cast<IcmpInst*>(inst);
                fn(i->lhs);
                fn(i->rhs);
                fn(i->res);
                break;
            }
            case Operator::FCMP: {
                auto* i = static_cast<FcmpInst*>(inst);
                fn(i->lhs);
                fn(i->rhs);
                fn(i->res);
                break;
            }
            case Operator::ALLOCA: {
                auto* i = static_cast<AllocaInst*>(inst);
                fn(i->res);
                break;
            }
            case Operator::BR_COND: {
                auto* i = static_cast<BrCondInst*>(inst);
                fn(i->cond);
                fn(i->trueTar);
                fn(i->falseTar);
                break;
            }
            case Operator::BR_UNCOND: {
                auto* i = static_cast<BrUncondInst*>(inst);
                fn(i->target);
                break;
            }
            case Operator::CALL: {
                auto* i = static_cast<CallInst*>(inst);
                for (auto& arg : i->args) fn(arg.second);
                fn(i->res);
                break;
            }
            case Operator::RET: {
                auto* i = static_cast<RetInst*>(inst);
                fn(i->res);
                break;
            }
            case Operator::GETELEMENTPTR: {
                auto* i = static_cast<GEPInst*>(inst);
                fn(i->basePtr);
                fn(i->res);
                for (auto*& idx : i->idxs) fn(idx);
                break;
            }
            case Operator::FPTOSI: {
                auto* i = static_cast<FP2SIInst*>(inst);
                fn(i->src);
                fn(i->dest);
                break;
            }
            case Operator::SITOFP: {
                auto* i = static_cast<SI2FPInst*>(inst);
                fn(i->src);
                fn(i->dest);
                break;
            }
            case Operator::ZEXT: {
                auto* i = static_cast<ZextInst*>(inst);
                fn(i->src);
                fn(i->dest);
                break;
            }
            case Operator::PHI: {
                auto* i = static_cast<PhiInst*>(inst);
                fn(i->res);
                for (auto& [lbl, val] : i->incomingVals)
                {
                    (void)lbl;
                    fn(val);
                }
                break;
            }
            default: break;
        }
    }

    void Mem2RegPass::runOnFunction(Function& function)
    {
        runSimpleCases(function);

        // Full mem2reg is enabled as well (will skip if no promotable allocas remain).
        runFull(function);

        Analysis::AM.invalidate(function);
    }

    void Mem2RegPass::runSimpleCases(Function& function)
    {
        // Collect allocas in entry block only; skip arrays.
        auto itEntry = function.blocks.find(0);
        if (itEntry == function.blocks.end()) return;

        std::unordered_map<size_t, AllocaInfo> allocas;  // ptrReg -> info

        std::unordered_map<size_t, std::vector<Instruction*>> loadsByPtr;
        std::unordered_map<size_t, std::vector<Instruction*>> storesByPtr;

        for (auto* inst : itEntry->second->insts)
        {
            if (!inst || inst->opcode != Operator::ALLOCA) continue;
            auto* ai = static_cast<AllocaInst*>(inst);
            if (!ai->res || ai->res->getType() != OperandType::REG) continue;
            if (!ai->dims.empty()) continue;  // arrays are not promoted in this lab
            size_t ptrReg = static_cast<RegOperand*>(ai->res)->regNum;
            allocas[ptrReg].alloca = ai;
            allocas[ptrReg].dt     = ai->dt;
        }
        if (allocas.empty()) return;

        // Scan all instructions once to classify uses (linear time).
        for (auto& [blockId, block] : function.blocks)
        {
            (void)blockId;
            if (!block) continue;
            for (auto* inst : block->insts)
            {
                if (!inst) continue;

                // Record load/store and detect address-taken uses.
                if (inst->opcode == Operator::LOAD)
                {
                    auto* li = static_cast<LoadInst*>(inst);
                    if (li->ptr && li->ptr->getType() == OperandType::REG)
                    {
                        size_t pr = static_cast<RegOperand*>(li->ptr)->regNum;
                        auto   it = allocas.find(pr);
                        if (it != allocas.end())
                        {
                            it->second.hasLoad = true;
                            it->second.useBlocks.insert(block->blockId);
                            it->second.allAccessBlocks.insert(block->blockId);
                            loadsByPtr[pr].push_back(inst);
                        }
                    }
                }
                else if (inst->opcode == Operator::STORE)
                {
                    auto* si = static_cast<StoreInst*>(inst);
                    if (si->ptr && si->ptr->getType() == OperandType::REG)
                    {
                        size_t pr = static_cast<RegOperand*>(si->ptr)->regNum;
                        auto   it = allocas.find(pr);
                        if (it != allocas.end())
                        {
                            it->second.hasStore = true;
                            it->second.defBlocks.insert(block->blockId);
                            it->second.allAccessBlocks.insert(block->blockId);
                            storesByPtr[pr].push_back(inst);
                        }
                    }
                }

                forEachOperand(inst, [&](Operand*& op) {
                    if (!op || op->getType() != OperandType::REG) return;
                    size_t r = static_cast<RegOperand*>(op)->regNum;
                    auto   it = allocas.find(r);
                    if (it == allocas.end()) return;

                    // Allow the "ptr" position of load/store and the alloca's own result.
                    if (inst->opcode == Operator::LOAD && op == static_cast<LoadInst*>(inst)->ptr) return;
                    if (inst->opcode == Operator::STORE && op == static_cast<StoreInst*>(inst)->ptr) return;
                    if (inst->opcode == Operator::ALLOCA && op == static_cast<AllocaInst*>(inst)->res) return;

                    it->second.otherUse = true;
                });
            }
        }

        std::unordered_set<Instruction*> toDelete;
        ReplaceMap                      repl;

        // Case 1: no load uses.
        for (auto& [ptrReg, info] : allocas)
        {
            if (!info.alloca) continue;
            if (info.otherUse) continue;
            if (info.hasLoad) continue;

            // delete alloca + all stores to it.
            toDelete.insert(info.alloca);
            auto itStores = storesByPtr.find(ptrReg);
            if (itStores != storesByPtr.end())
            {
                for (auto* s : itStores->second) toDelete.insert(s);
            }
        }

        // Case 2: def/use all in the same block.
        for (auto& [ptrReg, info] : allocas)
        {
            if (!info.alloca) continue;
            if (info.otherUse) continue;
            if (!info.hasLoad) continue;  // case 1 handled no-load

            if (info.allAccessBlocks.size() != 1) continue;
            size_t onlyBlockId = *info.allAccessBlocks.begin();
            auto   itBlock     = function.blocks.find(onlyBlockId);
            if (itBlock == function.blocks.end()) continue;
            Block* block = itBlock->second;
            if (!block) continue;

            Operand* curVal = makeZeroValue(info.dt);

            for (auto* inst : block->insts)
            {
                if (!inst) continue;
                if (inst->opcode == Operator::STORE)
                {
                    auto* si = static_cast<StoreInst*>(inst);
                    if (operandIsRegWith(si->ptr, ptrReg))
                    {
                        curVal = si->val;
                        toDelete.insert(inst);
                    }
                }
                else if (inst->opcode == Operator::LOAD)
                {
                    auto* li = static_cast<LoadInst*>(inst);
                    if (operandIsRegWith(li->ptr, ptrReg) && li->res && li->res->getType() == OperandType::REG)
                    {
                        repl[static_cast<RegOperand*>(li->res)->regNum] = curVal;
                        toDelete.insert(inst);
                    }
                }
            }

            toDelete.insert(info.alloca);
        }

        if (!repl.empty())
        {
            normalizeReplaceMap(repl);
            for (auto& [blockId, block] : function.blocks)
            {
                (void)blockId;
                if (!block) continue;
                for (auto* inst : block->insts) applyReplacementsToSources(inst, repl);
            }
        }

        if (!toDelete.empty())
        {
            for (auto& [blockId, block] : function.blocks)
            {
                (void)blockId;
                if (!block) continue;
                std::deque<Instruction*> kept;
                for (auto* inst : block->insts)
                {
                    if (!inst) continue;
                    if (toDelete.count(inst))
                    {
                        delete inst;
                        continue;
                    }
                    kept.push_back(inst);
                }
                block->insts.swap(kept);
            }
        }
    }

    void Mem2RegPass::runFull(Function& function)
    {
        // Collect promotable allocas (scalars only, address not taken).
        auto itEntry = function.blocks.find(0);
        if (itEntry == function.blocks.end()) return;

        std::unordered_map<size_t, AllocaInfo> vars;  // ptrReg -> info
        for (auto* inst : itEntry->second->insts)
        {
            if (!inst || inst->opcode != Operator::ALLOCA) continue;
            auto* ai = static_cast<AllocaInst*>(inst);
            if (!ai->res || ai->res->getType() != OperandType::REG) continue;
            if (!ai->dims.empty()) continue;
            size_t ptrReg = static_cast<RegOperand*>(ai->res)->regNum;
            vars[ptrReg].alloca = ai;
            vars[ptrReg].dt     = ai->dt;
        }
        if (vars.empty()) return;

        // Classify uses and record def/use blocks (linear time).
        for (auto& [blockId, block] : function.blocks)
        {
            (void)blockId;
            if (!block) continue;
            for (auto* inst : block->insts)
            {
                if (!inst) continue;

                if (inst->opcode == Operator::LOAD)
                {
                    auto* li = static_cast<LoadInst*>(inst);
                    if (li->ptr && li->ptr->getType() == OperandType::REG)
                    {
                        size_t pr = static_cast<RegOperand*>(li->ptr)->regNum;
                        auto   it = vars.find(pr);
                        if (it != vars.end())
                        {
                            it->second.hasLoad = true;
                            it->second.useBlocks.insert(block->blockId);
                        }
                    }
                }
                else if (inst->opcode == Operator::STORE)
                {
                    auto* si = static_cast<StoreInst*>(inst);
                    if (si->ptr && si->ptr->getType() == OperandType::REG)
                    {
                        size_t pr = static_cast<RegOperand*>(si->ptr)->regNum;
                        auto   it = vars.find(pr);
                        if (it != vars.end())
                        {
                            it->second.hasStore = true;
                            it->second.defBlocks.insert(block->blockId);
                        }
                    }
                }
                forEachOperand(inst, [&](Operand*& op) {
                    if (!op || op->getType() != OperandType::REG) return;
                    size_t r = static_cast<RegOperand*>(op)->regNum;
                    auto   it = vars.find(r);
                    if (it == vars.end()) return;

                    // Allow the "ptr" position of load/store and the alloca's own result.
                    if (inst->opcode == Operator::LOAD && op == static_cast<LoadInst*>(inst)->ptr) return;
                    if (inst->opcode == Operator::STORE && op == static_cast<StoreInst*>(inst)->ptr) return;
                    if (inst->opcode == Operator::ALLOCA && op == static_cast<AllocaInst*>(inst)->res) return;

                    it->second.promotable = false;
                });
            }
        }

        // Keep only promotable vars.
        for (auto it = vars.begin(); it != vars.end();)
        {
            if (!it->second.promotable) it = vars.erase(it);
            else ++it;
        }
        if (vars.empty()) return;

        auto* cfg  = Analysis::AM.get<Analysis::CFG>(function);
        auto* dom  = Analysis::AM.get<Analysis::DomInfo>(function);
        const auto& DF = dom->getDomFrontier();
        const auto& DT = dom->getDomTree();

        // Map: (blockId, ptrReg) -> phi inst
        std::unordered_map<size_t, std::unordered_map<size_t, PhiInst*>> phiMap;

        // Insert phis using iterated dominance frontier.
        for (auto& [ptrReg, info] : vars)
        {
            if (!info.hasLoad) continue;  // never used
            if (!info.hasStore) continue; // undefined; skip

            std::unordered_set<int> hasPhi;
            std::vector<int>        work;
            work.reserve(info.defBlocks.size());
            for (auto b : info.defBlocks) work.push_back((int)b);

            while (!work.empty())
            {
                int x = work.back();
                work.pop_back();
                if (x < 0 || x >= (int)DF.size()) continue;

                for (int y : DF[x])
                {
                    if (y < 0) continue;
                    if (hasPhi.count(y)) continue;
                    hasPhi.insert(y);

                    Block* by = function.getBlock((size_t)y);
                    if (!by) continue;

                    size_t newReg = function.getNewRegId();
                    auto*  phi    = new PhiInst(info.dt, getRegOperand(newReg));

                    // Insert phi at the beginning, after any existing phi nodes.
                    auto  pos = by->insts.begin();
                    while (pos != by->insts.end() && *pos && (*pos)->opcode == Operator::PHI) ++pos;
                    by->insts.insert(pos, phi);

                    phiMap[(size_t)y][ptrReg] = phi;

                    if (!info.defBlocks.count((size_t)y)) work.push_back(y);
                }
            }
        }

        // Rename
        std::unordered_map<size_t, std::vector<Operand*>> stacks;
        for (auto& [ptrReg, info] : vars)
        {
            stacks[ptrReg].push_back(makeZeroValue(info.dt));
        }

        ReplaceMap repl;
        std::unordered_set<Instruction*> toDelete;
        std::function<void(int)> renameDfs = [&](int bid) {
            if (bid < 0 || bid >= (int)function.getMaxLabel() + 1) {
                // still allow traversal by DT indices, but blocks are keyed by id.
            }

            Block* block = function.getBlock((size_t)bid);
            if (!block) return;

            // push phi defs
            size_t pushedPhi = 0;
            auto   itPhiBlock = phiMap.find((size_t)bid);
            if (itPhiBlock != phiMap.end())
            {
                for (auto& [ptrReg, phi] : itPhiBlock->second)
                {
                    stacks[ptrReg].push_back(phi->res);
                    pushedPhi++;
                }
            }

            // scan instructions
            size_t pushedStores = 0;
            for (auto* inst : block->insts)
            {
                if (!inst) continue;
                if (inst->opcode == Operator::LOAD)
                {
                    auto* li = static_cast<LoadInst*>(inst);
                    if (li->ptr && li->ptr->getType() == OperandType::REG)
                    {
                        size_t pr = static_cast<RegOperand*>(li->ptr)->regNum;
                        if (vars.count(pr) && li->res && li->res->getType() == OperandType::REG)
                        {
                            size_t rr = static_cast<RegOperand*>(li->res)->regNum;
                            repl[rr]  = stacks[pr].back();
                            toDelete.insert(inst);
                        }
                    }
                }
                else if (inst->opcode == Operator::STORE)
                {
                    auto* si = static_cast<StoreInst*>(inst);
                    if (si->ptr && si->ptr->getType() == OperandType::REG)
                    {
                        size_t pr = static_cast<RegOperand*>(si->ptr)->regNum;
                        if (vars.count(pr))
                        {
                            stacks[pr].push_back(si->val);
                            pushedStores++;
                            toDelete.insert(inst);
                        }
                    }
                }
            }

            // Update successor phis
            if ((size_t)bid < cfg->G_id.size())
            {
                for (size_t succ : cfg->G_id[(size_t)bid])
                {
                    auto itSucc = phiMap.find(succ);
                    if (itSucc == phiMap.end()) continue;

                    for (auto& [ptrReg, phi] : itSucc->second)
                    {
                        Operand* val = stacks[ptrReg].back();
                        phi->addIncoming(val, getLabelOperand((size_t)bid));
                    }
                }
            }

            // Traverse dom tree children
            if (bid >= 0 && bid < (int)DT.size())
            {
                for (int child : DT[bid]) renameDfs(child);
            }

            // Pop stores
            for (size_t i = 0; i < pushedStores; ++i)
            {
                // We don't know which vars had stores in this block cheaply; conservatively pop by replaying scan.
            }

            // Pop in correct order: re-scan to count per var.
            std::unordered_map<size_t, size_t> storeCount;
            for (auto* inst : block->insts)
            {
                if (!inst || inst->opcode != Operator::STORE) continue;
                auto* si = static_cast<StoreInst*>(inst);
                if (!si->ptr || si->ptr->getType() != OperandType::REG) continue;
                size_t pr = static_cast<RegOperand*>(si->ptr)->regNum;
                if (vars.count(pr)) storeCount[pr]++;
            }
            for (auto& [pr, cnt] : storeCount)
            {
                for (size_t k = 0; k < cnt; ++k)
                {
                    if (stacks[pr].size() > 1) stacks[pr].pop_back();
                }
            }

            // Pop phi defs
            if (itPhiBlock != phiMap.end())
            {
                for (auto& [ptrReg, phi] : itPhiBlock->second)
                {
                    (void)phi;
                    if (stacks[ptrReg].size() > 1) stacks[ptrReg].pop_back();
                }
            }
        };

        renameDfs(0);

        // Delete allocas of promoted vars.
        for (auto& [ptrReg, info] : vars)
        {
            (void)ptrReg;
            if (!info.alloca) continue;
            if (!info.hasLoad) continue;
            toDelete.insert(info.alloca);
        }

        // Apply replacements to source operands.
        if (!repl.empty())
        {
            normalizeReplaceMap(repl);
            for (auto& [blockId, block] : function.blocks)
            {
                (void)blockId;
                if (!block) continue;
                for (auto* inst : block->insts) applyReplacementsToSources(inst, repl);
            }
        }

        // Remove deleted instructions.
        if (!toDelete.empty())
        {
            for (auto& [blockId, block] : function.blocks)
            {
                (void)blockId;
                if (!block) continue;
                std::deque<Instruction*> kept;
                for (auto* inst : block->insts)
                {
                    if (!inst) continue;
                    if (toDelete.count(inst))
                    {
                        delete inst;
                        continue;
                    }
                    kept.push_back(inst);
                }
                block->insts.swap(kept);
            }
        }
    }
}  // namespace ME
