#include <middleend/pass/analysis/postdominfo.h>

#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>

namespace ME::Analysis
{
    PostDomInfo::PostDomInfo() { domAnalyzer = new DomAnalyzer(); }

    PostDomInfo::~PostDomInfo() { delete domAnalyzer; }

    void PostDomInfo::build(CFG& cfg)
    {
        domAnalyzer->clear();

        // Collect all exit blocks (RET terminators).
        std::vector<int> exitPoints;
        exitPoints.reserve(cfg.id2block.size());
        for (auto& [blockId, block] : cfg.id2block)
        {
            if (!block) continue;
            for (auto* inst : block->insts)
            {
                if (!inst || !inst->isTerminator()) continue;
                if (inst->opcode != ME::Operator::RET) continue;
                exitPoints.push_back((int)blockId);
                break;
            }
        }

        // Degenerate case: no exits found (shouldn't happen for valid functions).
        if (exitPoints.empty()) exitPoints.push_back(0);

        // Build forward graph (CFG successors). DomAnalyzer will reverse it internally.
        std::vector<std::vector<int>> graph_int;
        graph_int.resize(cfg.G_id.size());
        for (size_t i = 0; i < cfg.G_id.size(); ++i)
        {
            for (size_t succ : cfg.G_id[i]) graph_int[i].push_back((int)succ);
        }

        domAnalyzer->solve(graph_int, exitPoints, true);
    }

    template <>
    PostDomInfo* Manager::get<PostDomInfo>(Function& func)
    {
        if (auto* cached = getCached<PostDomInfo>(func)) return cached;

        auto* cfg = get<CFG>(func);
        if (!cfg) return nullptr;

        auto* postDomInfo = new PostDomInfo();
        postDomInfo->build(*cfg);
        cache<PostDomInfo>(func, postDomInfo);
        return postDomInfo;
    }

}  // namespace ME::Analysis
