#include <middleend/pass/remove_unreachable.h>

#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <middleend/pass/analysis/analysis_manager.h>

#include <map>
#include <set>

namespace ME
{
    static Instruction* findFirstTerminator(const Block& block)
    {
        for (auto* inst : block.insts)
        {
            if (inst && inst->isTerminator()) return inst;
        }
        return nullptr;
    }

    static void truncateAfterFirstTerminator(Block& block)
    {
        bool                     seenTerm = false;
        std::deque<Instruction*> kept;
        kept.clear();

        for (auto* inst : block.insts)
        {
            if (!inst) continue;

            if (!seenTerm)
            {
                kept.push_back(inst);
                if (inst->isTerminator()) seenTerm = true;
            }
            else
            {
                delete inst;
            }
        }

        block.insts.swap(kept);
    }

    void RemoveUnreachablePass::runOnFunction(Function& function)
    {
        if (function.blocks.empty()) return;
        if (function.blocks.find(0) == function.blocks.end()) return;

        std::map<size_t, bool> visited;

        std::function<void(size_t)> dfs = [&](size_t blockId) {
            if (visited[blockId]) return;
            auto it = function.blocks.find(blockId);
            if (it == function.blocks.end()) return;

            visited[blockId] = true;
            Block* block     = it->second;
            if (!block) return;

            truncateAfterFirstTerminator(*block);

            Instruction* term = findFirstTerminator(*block);
            if (!term) return;

            if (term->opcode == Operator::BR_COND)
            {
                auto* br = static_cast<BrCondInst*>(term);
                if (br->trueTar && br->trueTar->getType() == OperandType::LABEL)
                    dfs(static_cast<LabelOperand*>(br->trueTar)->lnum);
                if (br->falseTar && br->falseTar->getType() == OperandType::LABEL)
                    dfs(static_cast<LabelOperand*>(br->falseTar)->lnum);
            }
            else if (term->opcode == Operator::BR_UNCOND)
            {
                auto* br = static_cast<BrUncondInst*>(term);
                if (br->target && br->target->getType() == OperandType::LABEL)
                    dfs(static_cast<LabelOperand*>(br->target)->lnum);
            }
        };

        dfs(0);

        std::map<size_t, Block*> newBlocks;
        for (auto& [blockId, block] : function.blocks)
        {
            if (visited[blockId])
            {
                newBlocks[blockId] = block;
            }
            else
            {
                delete block;
            }
        }
        function.blocks.swap(newBlocks);

        Analysis::AM.invalidate(function);
    }
}  // namespace ME
