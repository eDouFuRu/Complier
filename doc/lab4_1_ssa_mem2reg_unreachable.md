# 实验 4.1：SSA 形式转换（不可达清理 + mem2reg）实现说明

> 本文档按实验要求 4.1 的 4 条评分点逐条说明：
> - 做了什么（实现目标）
> - 为什么这么做（正确性/必要性）
> - 怎么做（算法与关键数据结构）
> - 代码在哪里（文件 + 精确行号链接）

---

## 0. 相关文件索引

- IR 指令与 terminator 判定
  - [middleend/module/ir_instruction.h](../middleend/module/ir_instruction.h#L40-L112)
- CFG 构建与“从入口 DFS 裁剪不可达块”
  - [middleend/pass/analysis/cfg.h](../middleend/pass/analysis/cfg.h)
  - [CFG::build / buildFromBlock](../middleend/pass/analysis/cfg.cpp#L13-L139)
- 支配信息 DomInfo（封装 DomAnalyzer 输出 dom tree / DF）
  - [middleend/pass/analysis/dominfo.h](../middleend/pass/analysis/dominfo.h)
  - [DomInfo::build](../middleend/pass/analysis/dominfo.cpp#L12-L37)
- Lengauer–Tarjan 支配树 + 支配边界（DF）
  - [utils/dom_analyzer.h](../utils/dom_analyzer.h)
  - [DomAnalyzer::solve/build](../utils/dom_analyser.cpp#L41-L233)
- 不可达清理（截断 terminator 后指令 + 删除不可达基本块）
  - [middleend/pass/remove_unreachable.h](../middleend/pass/remove_unreachable.h)
  - [RemoveUnreachablePass 实现](../middleend/pass/remove_unreachable.cpp#L13-L100)
- mem2reg（基础两种情况 + 完整 SSA：phi 插入 + rename + 删除 alloca/load/store）
  - [middleend/pass/mem2reg.h](../middleend/pass/mem2reg.h)
  - [mem2reg.cpp（整体实现）](../middleend/pass/mem2reg.cpp)
  - 替换链闭包（避免引用“被删的 load 结果寄存器”）：[resolveReplacement/normalizeReplaceMap](../middleend/pass/mem2reg.cpp#L18-L41)
  - 基础 mem2reg（两种特殊情况）：[runSimpleCases](../middleend/pass/mem2reg.cpp#L305-L479)
  - 完整 mem2reg：phi 插入 + rename：[runFull](../middleend/pass/mem2reg.cpp#L481-L775)
- 删除没有 use 的 def（ADCE：活性反向传播 + 控制流修正）
  - [middleend/pass/adce.cpp](../middleend/pass/adce.cpp#L211-L395)
  - def/use 获取公共工具（供 ADCE/Inline/CSE 等复用）：[middleend/visitor/utils/getter_visitor.h](../middleend/visitor/utils/getter_visitor.h)
- Analysis Manager（IR 变更后清缓存）
  - [middleend/pass/analysis/analysis_manager.cpp](../middleend/pass/analysis/analysis_manager.cpp#L25-L35)

---

## 1) 控制流图 CFG 构建 + 删除不可达指令/不可达基本块（0.5 分）

### 1.1 Terminator 的定义：为什么要“截断 terminator 之后的指令”

在本项目 IR 中，每条指令都有 `isTerminator()` 语义：

- 指令基类声明 `virtual bool isTerminator() const = 0;`（见 [ir_instruction.h](../middleend/module/ir_instruction.h#L40-L48)）
- 普通指令（如 `LoadInst`/`StoreInst`/算术）返回 `false`（如 [ir_instruction.h](../middleend/module/ir_instruction.h#L50-L112)）
- 分支/返回等控制流终结指令返回 `true`（同文件中其它位置）

**原因**：在合法 CFG 中，一个基本块内一旦出现 terminator（`br`/`ret`），后续指令在语义上不可达；不截断会导致：
- CFG 构建/遍历时仍能“看到”这些垃圾指令
- 后续优化（如 DCE、mem2reg）对这些指令做替换/删除时容易产生不一致
- 输出 `.ll` 出现“ret 后仍有指令”这种明显非法形态

### 1.2 不可达指令清理：截断 terminator 之后的指令

实现位于 [middleend/pass/remove_unreachable.cpp](../middleend/pass/remove_unreachable.cpp#L13-L100)：

- 找到块内第一个 terminator：
  - [findFirstTerminator](../middleend/pass/remove_unreachable.cpp#L13-L20)
- 把 terminator 之后的指令全部 `delete` 并从 `block.insts` 移除：
  - [truncateAfterFirstTerminator](../middleend/pass/remove_unreachable.cpp#L22-L44)

关键点：
- 用 `std::deque<Instruction*> kept` 线性重建指令列表（保留 terminator 及其之前）。
- 对被截断的指令显式 `delete`，避免内存泄漏。

### 1.3 不可达基本块清理：从入口 DFS 删除不可达块

同样在 [RemoveUnreachablePass::runOnFunction](../middleend/pass/remove_unreachable.cpp#L46-L100)：

- 入口块固定为 `block 0`（先做存在性检查）
- 从入口递归 DFS：
  - 访问到块时先做 `truncateAfterFirstTerminator`（保证 CFG 边读取的是“真正的 terminator”）
  - 读取 terminator：
    - 条件跳转：沿 `trueTar/falseTar` 递归（见 [remove_unreachable.cpp](../middleend/pass/remove_unreachable.cpp#L67-L74)）
    - 无条件跳转：沿 `target` 递归（见 [remove_unreachable.cpp](../middleend/pass/remove_unreachable.cpp#L75-L80)）
- DFS 完成后，根据 `visited` 过滤 `function.blocks`：
  - 可达块保留到 `newBlocks`
  - 不可达块 `delete block`
  - 最后 `function.blocks.swap(newBlocks)`（见 [remove_unreachable.cpp](../middleend/pass/remove_unreachable.cpp#L85-L97)）

### 1.4 CFG 分析本身也会裁剪不可达块（作为分析基础）

除了 pass 以外，本项目的 CFG 分析在构建时也会从入口 DFS，并把 `func->blocks` 直接裁剪为可达子图（用于保证后续分析/优化只面对可达 CFG）：

- DFS 建边 + visited：[CFG::buildFromBlock](../middleend/pass/analysis/cfg.cpp#L68-L139)
- 用 visited 重建 `func->blocks`：[CFG::build](../middleend/pass/analysis/cfg.cpp#L35-L45)

**两者关系**：
- `CFG::build` 的裁剪保证“分析结果不被不可达块污染”。
- `RemoveUnreachablePass` 额外保证“每个块内部 terminator 后没有垃圾指令”。

### 1.5 为什么每次改 IR 后要 invalidate 分析缓存

`CFG`/`DomInfo` 这类分析会缓存到 `Analysis::AM`。
如果 pass 修改了 `function.blocks` 或者改了 `br/ret` 边，就必须让旧分析失效。

- `RemoveUnreachablePass` 结尾调用：见 [remove_unreachable.cpp](../middleend/pass/remove_unreachable.cpp#L99)
- 实现原理：释放该 `Function` 的所有 cached analysis（见 [analysis_manager.cpp](../middleend/pass/analysis/analysis_manager.cpp#L25-L35)）

---

## 2) 删除没有 use 的 def 变量及相关指令（0.5 分）——ADCE（活跃死代码消除）

实验要求中的“删除没有 use 的 def 变量及相关指令”，在本工程中落地为 **ADCE（Aggressive Dead Code Elimination）**：

- 实现入口： [ADCEPass::runOnFunction](../middleend/pass/adce.cpp#L211-L395)

### 2.1 目标：删掉“对最终可观察行为无影响”的指令

本实现把以下指令视为 **本质必须保留（essential）**：
- `store`：写内存是可观察副作用
- `call`：保守认为可能有副作用
- `ret`：函数返回是可观察行为

然后通过 def-use 反向传播，把“能影响 essential 的定义”都标记为 live。

### 2.2 核心算法：从 essential 出发做反向活性传播

关键步骤在 [adce.cpp](../middleend/pass/adce.cpp#L218-L257)：

1. 构建 def 表：`reg -> defInst`
2. 初始化工作队列：把所有 essential 指令入队并标记 live
3. 循环出队：对当前指令的每个 used reg，找到其 defInst，把 defInst 标记 live 并入队

这样最终 `liveInst` 集合就是“必须保留的指令闭包”。

**实现补充：统一的 def/use 获取**

为了避免在每个 Pass 里复制一份“指令 def/use 提取”的 `dynamic_cast` 链，本工程把通用逻辑收敛到：

- [middleend/visitor/utils/getter_visitor.h](../middleend/visitor/utils/getter_visitor.h)

在 ADCE 中：
- 构建 `defInst` 时通过 `getDefRegOperand(inst)` 取 def
- 反向传播时通过 `forEachUsedReg(inst, fn)` 遍历 use

### 2.3 控制流修正：避免留下 `br i1 %cond` 但 `%cond` 被删

如果一个 `br_cond` 的两个后继里有一个已经被判定不需要（dead block），我们会把它改写成 `br_uncond`，并删掉被删除边对应的 phi incoming：

- “保留分支条件”为 live 的根：见 [adce.cpp](../middleend/pass/adce.cpp#L289-L315)
- 改写 terminator + 删除对应 phi incoming：见 [adce.cpp](../middleend/pass/adce.cpp#L317-L355)

### 2.4 删除 dead 指令 / dead 块 + phi 清理 + 再跑不可达清理

- 删除不 needed 的基本块 + 删除 dead 指令：见 [adce.cpp](../middleend/pass/adce.cpp#L356-L383)
- 清理 phi：
  - 去掉来自已删除前驱的 incoming
  - 若 phi 只剩 1 个 incoming，则把 phi 结果寄存器替换为该值并删除 phi
  - 相关代码在同文件上部（本段核心调用点见 [adce.cpp](../middleend/pass/adce.cpp#L507-L512)）
- 最后调用 `RemoveUnreachablePass` 做一次收尾（保证 CFG/块内结构干净）：见 [adce.cpp](../middleend/pass/adce.cpp#L385-L392)

---

## 3) 基础 mem2reg 两种情况（0.5 分）

基础 mem2reg 在本工程中对应 [Mem2RegPass::runSimpleCases](../middleend/pass/mem2reg.cpp#L305-L479)。

### 3.1 只收集“入口块中的标量 alloca”

- 只在 entry block（block 0）扫描 `alloca`
- 跳过数组（`dims` 非空）

这样做的理由：
- 标量 alloca 才能安全提升为寄存器 SSA
- 数组/取地址类对象在本实验范围内不做 promote

相关代码：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L305-L326)。

### 3.2 promotable 判定：禁止“地址被拿走”的 alloca

`runSimpleCases` 会遍历全函数所有指令，识别对某个 alloca 指针寄存器的使用：

- 合法使用：
  - 作为 `load ptr` 的 ptr 操作数
  - 作为 `store val, ptr` 的 ptr 操作数
  - 作为 `alloca` 自身的 `res`
- 其它任何位置出现该寄存器（例如参与算术、作为 call 参数等）都视为 `otherUse=true`，该变量不做简单提升

相关代码：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L328-L385)。

### 3.3 情况 A：alloca 从未被 load（删除 alloca 与相关 store）

判定条件：
- 没有 `load ptr`
- 且没有 `otherUse`

处理：
- 删除 `alloca`
- 删除所有 `store *, ptr`

相关代码：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L390-L404)。

**正确性直觉**：如果一个栈槽只写不读，那么这些写入永远不会影响程序的可观察行为（在本实验模型下），可以整体删除。

### 3.4 情况 B：def/use 全在同一基本块（用“当前值”替换 load）

判定条件：
- `info.allAccessBlocks.size() == 1`（所有 load/store 都在同一块）
- 且没有 `otherUse`

处理流程：
1. 设置 `curVal` 初值为 0（int 为 `i32 0`，float 为 `f32 0.0`）
2. 线性扫描该块指令：
   - 遇到 `store v, ptr`：更新 `curVal=v`，并标记此 store 删除
   - 遇到 `load ptr -> r`：记录替换 `r := curVal`，并标记此 load 删除
3. 标记该 `alloca` 删除
4. 全函数应用替换 + 删除指令

相关代码：
- “当前值替换”：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L406-L446)
- “应用替换到所有指令源操作数”：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L448-L457)
- “线性重建 kept 删除指令”：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L459-L478)

**为什么初始值是 0？**
- 本工程的优化与测试假设下，将未定义读当作 0 更符合“SysY 运行时/评测”预期（否则会出现大量 undef 行为导致结果不稳定）。
- 初值构造在 [makeZeroValue](../middleend/pass/mem2reg.cpp#L152-L156)。

### 3.5 修复“替换链”问题：对替换做传递闭包（避免引用未定义寄存器）

#### 问题是什么
在 mem2reg 中我们会删除 `load`，并把 `load` 的结果寄存器 `r_load` 替换成某个“当前值”Operand。
如果“当前值”本身也是一个会被删除的 `load` 结果寄存器，那么最终可能出现：

- 指令 A：`%1 = load ...`（会被删除）
- 指令 B：`%2 = load ...`（替换成 `%1`，B 也会被删除）
- 后续使用：`add %2, 1` → 替换后变成 `add %1, 1`
- 但 `%1` 的定义已经被删掉 → IR 出现“使用未定义寄存器”

#### 解决方法
对替换表 `repl` 做一次“解析到最终值”的归一化（类似并查集路径压缩/传递闭包）：

- 递归解析 `repl[r]`，如果它还是一个 REG 且也在 `repl` 中，则继续向下追
- 用 `visiting` 做环检测（防止异常循环）
- 把 `repl[r]` 原地更新为最终 resolved operand

代码位置：
- [resolveReplacement](../middleend/pass/mem2reg.cpp#L18-L31)
- [normalizeReplaceMap](../middleend/pass/mem2reg.cpp#L33-L41)

在 `runSimpleCases` 与 `runFull` 中，都会在“应用替换”之前调用 `normalizeReplaceMap`（见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L448-L456) 与 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L742-L751)）。

---

## 4) 完整 mem2reg：支配树 + DF + phi 插入 + rename（1 分）

完整 mem2reg 在 [Mem2RegPass::runFull](../middleend/pass/mem2reg.cpp#L481-L775)。

> 这一步解决的是“跨基本块的 load/store 提升”，需要 CFG 与支配信息支撑：
> - CFG 给出前驱/后继关系
> - Dominator Tree 给出“谁支配谁”（用于 rename 正确遍历）
> - Dominance Frontier 给出“哪些块需要插 phi”（用于合流处合并不同定义）

### 4.1 先做 promotable 过滤：只提升“标量 + 只被 load/store 使用”的 alloca

与基础情况一致：
- 只收集 entry block 里的标量 alloca
- 全函数扫描，若发现指针寄存器在非 load/store ptr 位置被使用，则 `promotable=false`

代码位置：
- 收集 vars：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L481-L498)
- 扫描判定 promotable：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L500-L551)
- 过滤不可提升者：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L553-L559)

### 4.2 支配树/支配边界 DF 的构建（Lengauer–Tarjan + DF）

#### 4.2.1 DomInfo：把 CFG 转成整数图，交给 DomAnalyzer

- `DomInfo::build` 取 CFG 的 `G_id`，构造 `vector<vector<int>>` 的邻接表
- 入口固定 `{0}`
- 调用 `domAnalyzer->solve(graph_int, entryPoints, false)`

代码位置：见 [dominfo.cpp](../middleend/pass/analysis/dominfo.cpp#L12-L37)。

#### 4.2.2 DomAnalyzer：LT 求 idom + 构建 dom tree + 计算 DF

核心实现： [utils/dom_analyser.cpp](../utils/dom_analyser.cpp#L41-L233)

- 虚拟源点 `virtual_source`：把所有入口连到虚拟源，再从虚拟源 DFS
  - 这样可统一处理“多入口”场景（本项目 forward dom 用 `{0}` 但框架更通用）
  - 见 [dom_analyser.cpp](../utils/dom_analyser.cpp#L41-L65)
- DFS 编号与 parent：见 [dom_analyser.cpp](../utils/dom_analyser.cpp#L97-L114)
- LT 的 `compress/eval/link`：见 [dom_analyser.cpp](../utils/dom_analyser.cpp#L115-L133)
- 逆 DFS 序计算 semi 与初步 idom：见 [dom_analyser.cpp](../utils/dom_analyser.cpp#L135-L165)
- 最终 idom 修正（链压缩）：见 [dom_analyser.cpp](../utils/dom_analyser.cpp#L167-L175)
- 构建 dom tree：见 [dom_analyser.cpp](../utils/dom_analyser.cpp#L184-L191)
- 计算 dominance frontier：对每个 join 节点 b，沿前驱 p 向上走到 idom[b]：
  - 见 [dom_analyser.cpp](../utils/dom_analyser.cpp#L204-L232)

> 注：实现最后会把虚拟源从导出结果里裁掉，并把真实入口的 `imm_dom[0]=0` 规范化（见 [dom_analyser.cpp](../utils/dom_analyser.cpp#L193-L202)）。

### 4.3 基于 DF 的迭代插入 phi

在 [runFull](../middleend/pass/mem2reg.cpp#L561-L608) 中：

1. 取 `DF` 与 `DT`：
   - [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L561-L565)
2. 对每个变量（每个 alloca）按“Iterated Dominance Frontier”插 phi：
   - 初始化 worklist = 所有定义块 `defBlocks`
   - while worklist 非空：对 x 的每个 `y in DF[x]`
     - 若 y 尚未插该变量的 phi，则在 y 的块头插入新 phi
     - 如果 y 不是原定义块，还要把 y 加入 worklist（因为 phi 也产生定义，会继续向 DF 扩散）

代码位置：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L569-L608)。

实现细节：
- phi 插入点：块开始处、但要放在已有 phi 的后面（保证 phi 连续排在块首）
  - 见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L598-L601)
- `phiMap[blockId][ptrReg] = phi`：用于 rename 阶段快速找到“该块为该变量插的 phi”。

### 4.4 变量重命名（rename）：在支配树上 DFS，维护每个变量的值栈

rename 的本质不只是“改名字”，而是把每次内存写（store）转成 SSA 定义，把每次读（load）替换成“当前支配路径上的最近定义”。

#### 4.4.1 数据结构

- `stacks[ptrReg]`：每个变量（alloca 指针寄存器）一条“当前 SSA 值栈”
- `repl[loadResReg] = stacks[ptrReg].back()`：记录 load 结果寄存器应替换成什么
- `toDelete`：要删除的 load/store/alloca

初始化：每个变量栈底先 push 0（见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L610-L615)）。

#### 4.4.2 DFS 过程（按支配树 DT 遍历）

主逻辑在 lambda `renameDfs` 中： [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L617-L729)

进入一个块 `bid` 时：

1. **先处理本块 phi 定义**：
   - 如果本块插了某变量的 phi，则把 `phi->res` push 到该变量的栈
   - 见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L627-L637)

2. **线性扫描本块指令**：
   - `load ptr -> r`：记录 `repl[r] = 栈顶`，并把 load 加入 `toDelete`
     - 见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L644-L656)
   - `store v, ptr`：把 `v` push 到该变量栈，并把 store 加入 `toDelete`
     - 见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L658-L671)

3. **给后继块的 phi 填 incoming**：
   - 对每条 CFG 边 `bid -> succ`
   - 如果 succ 有该变量的 phi，则 `phi.addIncoming(栈顶, label(bid))`
   - 见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L674-L688)

4. **递归遍历支配树子结点**：
   - 见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L690-L694)

5. **退出块：弹栈恢复现场**：
   - 由于一个块可能对多个变量 store，本实现用“重新扫描本块，统计每个变量 store 次数”来决定 pop 次数
   - 见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L702-L718)
   - 最后再 pop 本块的 phi 定义：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L720-L728)

> 关键正确性点：
> - 在支配树 DFS 中，进入子树前 push 的“当前定义”会自然支配该子树所有块。
> - 对每条 CFG 边填 phi incoming 时，栈顶恰好是“从该前驱走到 succ 时可见的最近定义”。

### 4.5 最终清理：删除 alloca/load/store + 应用替换（含替换链闭包）

rename 完成后：

1. 标记要删除的 alloca：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L733-L740)
2. `normalizeReplaceMap(repl)`，把替换链压平：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L742-L751)
3. 遍历全函数指令，把源操作数按 repl 替换：见 [applyReplacementsToSources](../middleend/pass/mem2reg.cpp#L53-L150) 与调用点 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L746-L751)
4. 线性重建 `block->insts`，把 toDelete 指令 delete 并移除：见 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L754-L773)

### 4.6 为什么完整 mem2reg 需要先跑“基础情况”

`Mem2RegPass::runOnFunction` 先 `runSimpleCases`，再 `runFull`：

- [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L295-L303)

这样做的好处：
- 极简单的 case（同块 def/use、无 load）可以 O(N) 一遍解决，减少后续 DF/phi/rename 的变量数
- 也能避免一些“全函数都没有真正需要 phi 的变量”却仍然走完整流程的开销

---

## 5. 你可以如何验证它确实在做 SSA/mem2reg（建议写在实验报告里的验证方法）

1. 观察 `mem2reg` 前后 `.ll`：
   - `alloca/load/store` 消失，出现 `phi`（尤其在 if/while 的合流块）
2. 检查每个寄存器“只定义一次”（SSA 形式）：
   - `phi`/算术/icmp/call 等给出的 `res` 不应重复定义
3. 检查 `ret` 后无指令、不可达块消失：
   - `RemoveUnreachablePass` 会截断并删除不可达块（见第 1 节）

---

## 6. 常见坑与本实现如何规避

- **坑 1：ret/br 后还有指令** → 通过 [truncateAfterFirstTerminator](../middleend/pass/remove_unreachable.cpp#L22-L44) 截断。
- **坑 2：删除块/改边后 CFG/DOM 仍用旧缓存** → 每个相关 pass 结尾 `Analysis::AM.invalidate(function)`（例如 [remove_unreachable.cpp](../middleend/pass/remove_unreachable.cpp#L99) 与 [mem2reg.cpp](../middleend/pass/mem2reg.cpp#L302)）。
- **坑 3：替换链导致引用未定义寄存器** → 用 [normalizeReplaceMap](../middleend/pass/mem2reg.cpp#L33-L41) 做传递闭包。
- **坑 4：删掉 br_cond 的条件定义** → ADCE 中把需要保留的 br_cond 条件纳入 live（见 [adce.cpp](../middleend/pass/adce.cpp#L415-L437)）。

---

## 7. 对照实验评分点的“实现完成清单”

- (0.5) CFG 构建 + 删除不可达指令/不可达基本块
  - CFG： [CFG::build/buildFromBlock](../middleend/pass/analysis/cfg.cpp#L13-L139)
  - 不可达清理 pass： [RemoveUnreachablePass](../middleend/pass/remove_unreachable.cpp#L13-L100)
- (0.5) 删除没有 use 的 def 变量及相关指令
  - ADCE： [ADCEPass::runOnFunction](../middleend/pass/adce.cpp#L333-L514)
- (0.5) 同一基本块特殊情况 mem2reg + 无 load 的 alloca 删除
  - 基础 mem2reg： [runSimpleCases](../middleend/pass/mem2reg.cpp#L305-L479)
- (1.0) 支配树 + DF + phi 插入 + rename 的完整 mem2reg
  - LT/DF： [DomAnalyzer::build](../utils/dom_analyser.cpp#L67-L233)
  - DomInfo 封装： [DomInfo::build](../middleend/pass/analysis/dominfo.cpp#L12-L37)
  - 完整 mem2reg： [runFull](../middleend/pass/mem2reg.cpp#L481-L775)
