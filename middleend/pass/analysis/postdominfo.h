#ifndef __INTERFACES_MIDDLEEND_ANALYSIS_POSTDOMINFO_H__
#define __INTERFACES_MIDDLEEND_ANALYSIS_POSTDOMINFO_H__

#include <dom_analyzer.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>

namespace ME::Analysis
{
    // Post-dominator info (reverse dominators), computed on CFG.
    // Roots are all exit blocks (blocks that end with RET).
    class PostDomInfo
    {
      public:
        static inline const size_t TID = getTID<PostDomInfo>();

        DomAnalyzer* domAnalyzer;

      public:
        PostDomInfo();
        ~PostDomInfo();

        void build(CFG& cfg);

        const std::vector<std::vector<int>>& getPostDomTree() const { return domAnalyzer->dom_tree; }
        const std::vector<std::set<int>>&    getPostDomFrontier() const { return domAnalyzer->dom_frontier; }
        const std::vector<int>&              getImmPostDom() const { return domAnalyzer->imm_dom; }
    };

    template <>
    PostDomInfo* Manager::get<PostDomInfo>(Function& func);

}  // namespace ME::Analysis

#endif  // __INTERFACES_MIDDLEEND_ANALYSIS_POSTDOMINFO_H__
