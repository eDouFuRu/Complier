# 反支配树（后支配树 Post-Dominator Tree）实现与使用说明

本文基于本工程当前实现，讲清楚三件事：

1. 什么是反支配（后支配）与反支配树
2. 你在工程里是如何“完整实现并接入”的（含多出口处理）
3. 它如何用于 ADCE：用 post-dominance frontier 推导控制依赖（control dependence）

---

## 1. 基本概念（先把名词对齐）

### 1.1 支配（dominate）与支配树

在控制流图 CFG 中，设入口块为 `entry`。

- 结点（基本块）`d` **支配** `n`：当且仅当从 `entry` 到 `n` 的任意路径都必须经过 `d`。
- `idom(n)`：`n` 的 **直接支配者**，即离 `n` 最近的严格支配者。

用所有 `idom` 边（`idom(n) -> n`）连起来形成 **支配树**。

### 1.2 反支配 / 后支配（post-dominate）与反支配树

反支配（后支配）的“方向”与支配相反：它是从“出口”看回去。

- 结点 `p` **后支配（post-dominate）** `n`：当且仅当从 `n` 到任意函数出口（`ret`）的任意路径都必须经过 `p`。
- `ipdom(n)`：`n` 的 **直接后支配者**（最近的严格后支配者）。

把所有 `ipdom(n) -> n`（注意方向看你习惯，本工程输出的仍是 `imm_dom[n]` 表示“父亲”）连起来形成 **反支配树（后支配树）**。

### 1.3 为什么 ADCE 常需要 postdom

ADCE 不仅要考虑“数据依赖”（def-use），还要考虑“控制依赖”：

- 某条分支条件 `br i1 %cond` 决定了某个 live 代码块是否会执行；那这个 `br` 以及 `%cond` 的计算也应该是 live。
- 控制依赖的经典推导依赖 **后支配关系**（更准确地说：依赖 post-dominance frontier，PDF）。

---

## 2. 本工程的实现：DomAnalyzer 的 reverse 模式

本工程采用 Lengauer–Tarjan (LT) 框架计算（后）支配信息，核心类型是 `DomAnalyzer`：

- 接口声明：见 [utils/dom_analyzer.h](utils/dom_analyzer.h#L1-L42)
- 具体实现：见 [utils/dom_analyser.cpp](utils/dom_analyser.cpp#L1-L214)

### 2.1 `DomAnalyzer::solve(graph, entry_points, reverse)`

入口函数在 [utils/dom_analyser.cpp](utils/dom_analyser.cpp#L41-L78)。

- `reverse=false`：正常支配（dominator）。
  - 直接使用 CFG 的后继图 `graph`
  - 新增一个 `virtual_source`，连到所有入口 `entry_points`（通常就是 `{0}`）

- `reverse=true`：后支配（post-dominator）。
  - 先把 `graph` 反向得到 `reverse_graph`
  - 同样新增 `virtual_source`，连到所有“根”——这里根是原 CFG 的出口块集合 `exitPoints`
  - 然后在反向图上跑同一套 LT 流程，得到的 `dom_tree / dom_frontier / imm_dom` 就对应原 CFG 的 postdom 结果

**多出口处理**

函数可能有多个 `ret` 块。后支配要求“所有出口路径都要经过”，因此必须把所有出口统一成一个 root。
本实现采用“虚拟根” `virtual_source` 连向所有出口的方式。

### 2.2 `DomAnalyzer::build(...)` 的输出约定

`build` 计算并写入：

- `dom_tree`：支配树/后支配树（取决于 reverse）
- `dom_frontier`：支配边界/后支配边界（取决于 reverse）
- `imm_dom`：`idom` 或 `ipdom`（取决于 reverse）

关键注意点：

- 在导出结果时会把 `virtual_source` 从数组尾部裁剪掉。
- 裁剪后需要把“真实根”的 `imm_dom[root]` 设为 `root`，避免根的 `imm_dom` 仍指向虚拟根。

对应代码在 [utils/dom_analyser.cpp](utils/dom_analyser.cpp#L152-L170)。

---

## 3. 分析接入：PostDomInfo

为了在中端 pass 里方便拿到 postdom 信息，本工程新增了 `PostDomInfo`：

- 头文件：[middleend/pass/analysis/postdominfo.h](middleend/pass/analysis/postdominfo.h)
- 实现：[middleend/pass/analysis/postdominfo.cpp](middleend/pass/analysis/postdominfo.cpp)

### 3.1 `PostDomInfo::build(CFG&)`

核心步骤：

1. 遍历 CFG 的 blocks，收集所有 `RET` 终结块作为 `exitPoints`
2. 构造 CFG 后继图 `graph_int`
3. 调用 `domAnalyzer->solve(graph_int, exitPoints, true)` 开启 reverse 模式

对应代码见 [middleend/pass/analysis/postdominfo.cpp](middleend/pass/analysis/postdominfo.cpp#L10-L53)。

### 3.2 在 pass 中使用

典型用法：

- `auto* postDom = Analysis::AM.get<Analysis::PostDomInfo>(function);`
- `postDom->getImmPostDom()`：直接后支配者数组（`ipdom`）
- `postDom->getPostDomTree()`：后支配树
- `postDom->getPostDomFrontier()`：后支配边界（PDF）

---

## 4. ADCE 中如何“用到反支配树”（准确说：用到 PDF）

本工程的 ADCE 改为：

- 数据依赖：从 essential 指令（`STORE/CALL/RET`）出发，通过 def-use 回溯标活定义
- 控制依赖：用 post-dominance frontier 推导“哪些分支块控制了 live block 的执行”，把这些分支的 `BR_COND` 也标活，再通过 def-use 把 `%cond` 的定义标活

实现位置在 [middleend/pass/adce.cpp](middleend/pass/adce.cpp#L131)。

### 4.1 为什么是 PDF -> 控制依赖

经典关系：

- 结点 `Y` 控制依赖于 `X`，当且仅当 `Y` 属于 `PDF(X)`（或者等价地：`X` 的某条后继不会后支配 `X`，使得 `X` 的分支决定了 `Y` 是否会执行）。

因此在实现上可以把 PDF “反过来”建一张表：

- `controllersOf[b] = { c | b ∈ PDF(c) }`

然后从 live block `b` 往上找所有控制者 `c`，把 `c` 的条件分支标活。

对应代码见 [middleend/pass/adce.cpp](middleend/pass/adce.cpp#L166-L201)。

### 4.2 关键坑：保留条件分支时必须保留 cond 的定义

如果某个 `BR_COND` 的两个后继都仍然存在，那么这个 `BR_COND` 必须还是条件分支。
此时若删掉 `%cond` 的定义，就会出现：

- `br i1 %reg_x, label ...` 但 `%reg_x` 未定义

这会导致 llvm-as 报 IR 错误。

因此 ADCE 在算出 `needed` 后，会对“仍需保持为条件分支”的终结指令强制标活，并补齐其数据依赖。
对应代码见 [middleend/pass/adce.cpp](middleend/pass/adce.cpp#L280-L339)。

---

## 5. 你可以如何验证 postdom 是否正确

最直接的验证方式：

1. 挑一个带多个 `ret` 的函数，确认 `exitPoints` 收集到多个块。
2. 打印 `ipdom`（`getImmPostDom()`）以及 `postdom tree`，检查是否符合“所有到出口路径必经”的语义。
3. 在 ADCE 后对比 IR：
   - live 代码块的控制条件仍在
   - 纯死分支的条件可能被简化为无条件跳转

---

## 6. 小结

- 本工程的“反支配树/后支配信息”是通过 `DomAnalyzer(reverse=true)` 在反向图上复用 LT 支配算法得到的。
- 多出口通过虚拟根统一。
- ADCE 使用 post-dominance frontier（PDF）推导控制依赖，从而正确保留必要的分支条件与其数据依赖。
