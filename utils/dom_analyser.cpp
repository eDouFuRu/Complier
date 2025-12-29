#include <dom_analyzer.h>
#include <debug.h>
#include <cassert>
#include <functional>
#include <algorithm>

/*
 * Lengauer–Tarjan (LT) 支配计算算法简述
 *
 * 基本概念（针对一张以入口 s 为根的控制流图）：
 * - 支配：若结点 d 在所有从 s 到 u 的路径上都出现，则称 d 支配 u。
 * - 直接支配 idom(u)：在所有“严格支配”（不含 u 本身）的结点中，离 u 最近的那个。
 * - DFS 树 T：从 s 做一次 DFS，得到父亲 parent 与 DFS 进入次序 dfn（本文用 0..n-1 的“次序号”表示）。
 * - 半支配 sdom(u)：满足“从某个结点 v 可以走到 u，且路径上除端点外的所有结点 dfn 都大于 dfn(u)”的所有 v 中，dfn
 * 最小者。 直观理解：sdom(u) 是一类“绕过更小 dfn 的点”到达 u 的最早可能起点，它是计算 idom 的关键桥梁。
 *
 * LT 的两条核心公式（以 DFS 序回溯顺序计算）：
 * - sdom(u) = min{ v | v 是 u 的前驱且 dfn(v) < dfn(u) } 与 { sdom(eval(p)) | p 是 u 的前驱且 dfn(p) > dfn(u) }
 * 的最小者。 其中 eval/Link 由并查集维护，用于在“沿 DFS 树向上压缩”的同时，记录路径上的“最小祖先”。
 * - idom(u) = ( sdom(u) == sdom(eval(u)) ? sdom(u) : idom(eval(u)) )，并最终做一遍链压缩。
 *
 * 算法主流程：
 * 1) 从虚拟源（连接所有入口）出发做 DFS：分配 dfn，记录 parent，并建立 work 数组映射（block <-> dfn）。
 * 2) 自底向上（逆 DFS 序）遍历每个结点 u：
 *    - 用上一行公式合并“前驱中更小 dfn 候选”与“经由非树边的候选（通过 eval(p) 转为半支配者域）”，得到 sdom(u)。
 *    - 将 u Link 到其 parent，并把 u 插入 parent 的“半支配孩子集合”中，便于下一步求 idom。
 *    - 处理 parent 的半支配孩子集合：依据 sdom(mn[v]) 是否等于 parent 来判定 idom(v) 为 parent 或 mn[v]。
 * 3) 再做一次按 DFS 序的“idom 链压缩”，得到最终的直接支配者数组 imm_dom。
 * 4) 用 imm_dom 构建支配树 dom_tree；随后按每条边 u->v，沿着 idom 链把 v 加入从 u 到 idom(v) 之间结点的支配边界
 * dom_frontier。
 *
 * 备注：当 reverse=true 时，构造反图并以“所有出口”的虚拟源进行同样流程，即可计算“后支配”（post-dominator）。
 *
 * 本实现保留了上述流程的变量与骨架，并在若干关键点设置了 TODO，引导你补完 Eval/Link、DF 等细节。
 */

using namespace std;

DomAnalyzer::DomAnalyzer() {}

void DomAnalyzer::solve(const vector<vector<int>>& graph, const vector<int>& entry_points, bool reverse)
{
    int node_count = graph.size();

    int                 virtual_source = node_count;
    vector<vector<int>> working_graph;

    if (!reverse)
    {
        working_graph = graph;
        working_graph.push_back(vector<int>());
        for (int entry : entry_points) working_graph[virtual_source].push_back(entry);
    }
    else
    {
        // reverse graph (for post-dominators)
        working_graph.resize(node_count + 1);
        for (int u = 0; u < node_count; ++u)
            for (int v : graph[u]) working_graph[v].push_back(u);

        for (int exit : entry_points) working_graph[virtual_source].push_back(exit);
    }

    build(working_graph, node_count + 1, virtual_source, entry_points);
}

void DomAnalyzer::build(
    const vector<vector<int>>& working_graph, int node_count, int virtual_source, const std::vector<int>& entry_points)
{
    // entry_points are the real roots:
    // - forward dominators: usually {0}
    // - post-dominators: all exit blocks (RET blocks)
    // After removing the virtual source, we set each root's idom to itself.

    // Build predecessor lists.
    vector<vector<int>> pred(node_count);
    for (int u = 0; u < node_count; ++u)
    {
        for (int v : working_graph[u])
        {
            if (v < 0 || v >= node_count) continue;
            pred[v].push_back(u);
        }
    }

    dom_tree.assign(node_count, {});
    dom_frontier.assign(node_count, {});
    imm_dom.assign(node_count, -1);

    // Lengauer-Tarjan implementation using standard arrays.
    vector<int> dfsnum(node_count, 0);
    vector<int> vertex(node_count + 1, -1);  // 1..N
    vector<int> parent(node_count, -1);
    vector<int> semi(node_count, 0);
    vector<int> idom(node_count, -1);
    vector<int> ancestor(node_count, -1);
    vector<int> label(node_count, -1);
    vector<vector<int>> bucket(node_count);

    int T = 0;
    function<void(int)> dfs = [&](int v) {
        dfsnum[v] = ++T;
        vertex[T] = v;
        label[v]  = v;
        semi[v]   = dfsnum[v];
        for (int w : working_graph[v])
        {
            if (w < 0 || w >= node_count) continue;
            if (dfsnum[w] == 0)
            {
                parent[w] = v;
                dfs(w);
            }
        }
    };
    dfs(virtual_source);

    function<void(int)> compress = [&](int v) {
        int a = ancestor[v];
        if (a == -1) return;
        int aa = ancestor[a];
        if (aa == -1) return;
        compress(a);
        if (semi[label[a]] < semi[label[v]]) label[v] = label[a];
        ancestor[v] = aa;
    };

    function<int(int)> eval = [&](int v) -> int {
        if (ancestor[v] == -1) return label[v];
        compress(v);
        return label[v];
    };

    auto link = [&](int v, int w) {
        ancestor[w] = v;
    };

    // Compute semi-dominators and immediate dominators.
    for (int i = T; i >= 2; --i)
    {
        int w = vertex[i];
        if (w == -1) continue;

        for (int v : pred[w])
        {
            if (v < 0 || v >= node_count) continue;
            if (dfsnum[v] == 0) continue;
            int u = eval(v);
            semi[w] = std::min(semi[w], semi[u]);
        }

        int sw = vertex[semi[w]];
        if (sw >= 0) bucket[sw].push_back(w);

        int pw = parent[w];
        if (pw != -1)
        {
            link(pw, w);
            auto& b = bucket[pw];
            for (int v : b)
            {
                int u = eval(v);
                if (semi[u] < semi[v]) idom[v] = u;
                else idom[v] = pw;
            }
            b.clear();
        }
    }

    // Final idom correction pass.
    for (int i = 2; i <= T; ++i)
    {
        int w = vertex[i];
        if (w == -1) continue;
        int sw = vertex[semi[w]];
        if (idom[w] != sw) idom[w] = idom[idom[w]];
    }
    idom[virtual_source] = virtual_source;

    // Export imm_dom.
    for (int v = 0; v < node_count; ++v)
    {
        if (dfsnum[v] == 0) continue;
        imm_dom[v] = idom[v];
    }

    // Build dominator tree.
    for (int i = 2; i <= T; ++i)
    {
        int w = vertex[i];
        if (w == -1) continue;
        int p = imm_dom[w];
        if (p >= 0 && p < node_count) dom_tree[p].push_back(w);
    }

    // Remove virtual source from exported results.
    // After removal, set each real root's idom to itself.
    dom_tree.resize(virtual_source);
    dom_frontier.resize(virtual_source);
    imm_dom.resize(virtual_source);
    for (int root : entry_points)
    {
        if (root < 0) continue;
        if (root >= (int)imm_dom.size()) continue;
        imm_dom[root] = root;
    }
    // Keep legacy behavior if caller didn't provide roots.
    if (entry_points.empty() && (int)imm_dom.size() > 0) imm_dom[0] = 0;

    // Build dominance frontier (standard algorithm).
    // For each join node b, for each predecessor p, walk runner up to idom[b].
    for (int b = 0; b < (int)imm_dom.size(); ++b)
    {
        if (b < 0 || b >= node_count) continue;
        if (b == virtual_source) continue;

        // Collect predecessors among real nodes only.
        vector<int> realPreds;
        for (int p : pred[b])
        {
            if (p == virtual_source) continue;
            if (p >= 0 && p < (int)imm_dom.size()) realPreds.push_back(p);
        }
        if (realPreds.size() < 2) continue;

        for (int p : realPreds)
        {
            int runner = p;
            while (runner != imm_dom[b])
            {
                if (runner < 0 || runner >= (int)dom_frontier.size()) break;
                dom_frontier[runner].insert(b);
                int next = imm_dom[runner];
                if (next == runner) break;
                runner = next;
            }
        }
    }
}

void DomAnalyzer::clear()
{
    dom_tree.clear();
    dom_frontier.clear();
    imm_dom.clear();
}
