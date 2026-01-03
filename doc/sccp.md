# SCCP（稀疏条件常量传播）实现说明（答辩版）

> 本文对应当前仓库中的 SCCP 实现：
> - 源码：[`middleend/pass/sccp.cpp`](../middleend/pass/sccp.cpp)
> - 头文件：[`middleend/pass/sccp.h`](../middleend/pass/sccp.h)
> 目标：在不牺牲正确性的前提下，通过“跨基本块的常量传播 + 可达性推理”折叠恒真/恒假分支，并将能确定为常量的寄存器替换为立即数。

## 0. 零基础入门（从 0 开始看懂 SCCP）

这一节是给“完全零基础”的读者准备的：先把编译器中端常见的几个概念讲清楚，然后再理解 SCCP 在做什么。

### 0.1 你需要的最小背景：IR / 基本块 / CFG

你现在看到的 `sccp_test.ll` 这类文件，本质是一种**中间表示（IR, Intermediate Representation）**。

在 LLVM 风格 IR 中，函数会被拆成很多**基本块（Basic Block）**：
- 一个基本块里是一串顺序执行的指令。
- 基本块的最后一条指令必须是**终结指令（Terminator）**，用来决定“接下来跳到哪个块”。

把“块”当成点，把“跳转”当成边，就得到 **控制流图（CFG, Control Flow Graph）**。

SCCP 的核心之一，就是在 CFG 上推理：
- 哪些块是**可达（reachable）**的（也就是运行时真的有可能执行到）
- 哪些分支条件能被推成常量，从而让某些边永远不走

### 0.2 `br` 指令是什么？（分支 / 跳转）

`br` 是 LLVM 风格 IR 里最常见的**跳转/分支**终结指令（terminator）。它有两大类：

1）无条件跳转（unconditional branch）：

```llvm
br label %Next
```

含义：执行完当前块后，下一步一定去 `%Next` 这个基本块。

2）条件分支（conditional branch）：

```llvm
br i1 %cond, label %TrueBB, label %FalseBB
```

含义：
- 如果 `%cond` 为真（非 0），跳到 `%TrueBB`
- 否则跳到 `%FalseBB`

这里的关键点：
- `br` 是“块末尾”的控制流指令，它决定 CFG 的边。
- 如果 SCCP 能推理出 `%cond` 是常量（比如永远为 1 或永远为 0），那么**CFG 上其实只有一条边是可达的**。

在本实现里：
- “分析阶段”只做可达性标记（不改 IR），见 `processTerminator`：[`sccp.cpp#L704`](../middleend/pass/sccp.cpp#L704)
- “最终改写阶段”才把 `br i1 1/0` 折叠成无条件跳转，见 `foldConstBrInBlock`：[`sccp.cpp#L517`](../middleend/pass/sccp.cpp#L517)

### 0.3 `phi` 指令是什么？（SSA 里“从哪个前驱来就选哪个值”）

很多同学第一次看 `phi` 会很懵：它不是“运行时算出来”的普通表达式，更像是一种“控制流合并处的选择器”。

原因是：SCCP 常常工作在 SSA 形式上，而 SSA 有一个规则：**每个寄存器只赋值一次**。

考虑一个典型 if：

```c
if (c) x = 1; else x = 2;
use(x);
```

在 SSA 里，`then` 和 `else` 分别定义不同的版本，合流处用 `phi` 合并：

```llvm
; ThenBB:
  %x.then = 1
  br label %Merge

; ElseBB:
  %x.else = 2
  br label %Merge

; Merge:
  %x = phi i32 [ %x.then, %ThenBB ], [ %x.else, %ElseBB ]
  call @use(%x)
```

`phi` 的语义（非常重要）：
- **不是同时看两个值**
- 而是：程序是从哪个前驱块跳进来的，就选对应那一项

所以 `phi` 一定出现在基本块开头，并且它的每一项都带着“来自哪个前驱块”的标签。

这也解释了 SCCP 里为什么要结合“可达性”来算 `phi`：
- 如果某个前驱边根本不可达，那一项在运行时永远不会被选中
- 因此在做常量合并（meet）时，应该忽略这项

本实现中 `phi` 的求值规则在 `evalPhi`：[`sccp.cpp#L210`](../middleend/pass/sccp.cpp#L210)

### 0.4 SCCP 是什么？目的是什么？

SCCP 全称 **Sparse Conditional Constant Propagation**，直译是“稀疏的、带条件的常量传播”。

你可以把它理解成：
- **常量传播（Constant Propagation）**：尽可能推导出寄存器/表达式是常量，然后做常量折叠
- **带条件（Conditional）**：推导时只考虑“实际可达”的控制流路径，避免把根本不会执行的分支也拿来合并
- **稀疏（Sparse）**：不是每次全图扫描，而是用 worklist，只在“信息变化”时局部重新计算

SCCP 的直接目的（看得见的效果）：
- 把 `%t = icmp ...` 推成常量 0/1
- 让 `br i1 %t, T, F` 只剩一条可达边
- 最终把 `br i1 1/0` 折叠成 `br label %Keep`
- 进而让后续的 DCE/RemoveUnreachable 删除死块、删掉没用的 `phi`/计算

SCCP 的“最终收益”常常不是它一个 pass 全做完，而是：
- SCCP 把 CFG 和值域信息“变简单”
- 让后续 pass（比如 ADCE、RemoveUnreachable）更容易把垃圾清掉

### 0.5 SCCP 的原理（用一句话抓住核心）

SCCP 同时维护两类信息，并通过 worklist 迭代到不动点：

1）每个寄存器的三值格（lattice）：
- `UNDEF`：暂时不知道
- `CONST(c)`：确定是常量
- `OVERDEF`：确定不是常量（或者太复杂/不安全，保守处理）

2）每个基本块是否可达（reachable）：
- 入口块一定可达
- 若一个可达块的 terminator 能走到某个后继边，则后继块（或至少那条边）也可达

迭代过程中：
- 值域信息的变化会影响分支可达性（`br` 的 cond 变常量）
- 可达性的变化会影响 `phi` 合并（忽略不可达前驱）

在本实现中，worklist 主循环在 `SCCPPass::runOnFunction` 附近：[`sccp.cpp#L550`](../middleend/pass/sccp.cpp#L550)

### 0.6 你贴的伪代码逐行讲解（worklist 为什么这么写）

你贴的伪代码核心是“两个队列 + 不动点”：
- `blockWork`：装“刚刚变成可达”的块
- `instWork`：装“需要重新评估”的指令

下面按原伪代码逐行解释：

```text
markBlock(entry)
```

- 把入口块标记为 reachable，并把它丢进 `blockWork`。
- 直觉：程序从函数入口开始执行，入口必然可达。

```text
while blockWork 非空 或 instWork 非空:
```

- 只要还有“新可达的块”或“需要重算的指令”，就继续迭代。
- 直到收敛（不动点）：再怎么推也不会产生新的常量/可达块。

```text
  while blockWork 非空:
    bid = pop(blockWork)
    将 bid 块内所有指令入队 instWork
    处理 bid 的 terminator，基于 cond 推理标记 successor 可达
```

- 当一个块刚变可达时：这个块里的指令“才有意义”。不可达块里的指令就算能算出常量，也不该影响结果。
- 所以：先把该块内指令入队，后面逐条评估。
- 同时立刻处理该块的 terminator（通常是 `br`）：
  - `br label %T`：后继 `%T` 也可达
  - `br i1 cond, %T, %F`：如果 `cond` 是常量，只标记一条边；否则两条都标记

```text
  if instWork 非空:
    inst = pop(instWork)
    bid = inst 所在块
    if bid 不可达: continue
```

- 取一条指令出来算。
- 但必须先检查它所在块是否 reachable：
  - 如果块后来又被判为不可达（或者从未可达），那这条指令对运行时没贡献，直接跳过。

```text
    if inst 是 terminator:
      重新处理该块的 terminator（因为 cond 可能刚变成 CONST）
```

- 这是 SCCP 很关键的一点：
  - 一开始 `%cond` 可能是 `UNDEF/OVERDEF`
  - 过一会儿它可能被推导成 `CONST(1)` 或 `CONST(0)`
  - 那么同一个块的条件分支就应该“收缩到单边可达”

所以 terminator 需要在值域变化后反复重新处理，这通常通过把 terminator 也丢进 `instWork` 来触发。

```text
    else:
      评估 inst，若定义寄存器格值发生变化 => 把该寄存器的 users 入队
```

- 对普通指令（算术、icmp、phi 等）做 `eval`：根据操作数的 lattice 推出结果 lattice。
- 如果某条指令定义的寄存器 lattice 发生变化，就把“使用这个寄存器的所有指令（users）”入队。
- 这就是“稀疏（sparse）”的来源：只重算真正受影响的地方。

对应实现里：
- users 构建：`buildUseLists`：[`sccp.cpp#L233`](../middleend/pass/sccp.cpp#L233)
- `phi` 求值：`evalPhi`：[`sccp.cpp#L210`](../middleend/pass/sccp.cpp#L210)
- terminator 推理：`processTerminator`：[`sccp.cpp#L704`](../middleend/pass/sccp.cpp#L704)

---

## 0.7 代码快速跳转（答辩时用）

- `LatticeKind / LatticeVal`：[`sccp.cpp#L41`](../middleend/pass/sccp.cpp#L41)
- `latticeEq`：[`sccp.cpp#L58`](../middleend/pass/sccp.cpp#L58)
- `meet`：[`sccp.cpp#L67`](../middleend/pass/sccp.cpp#L67)
- `getVal`：[`sccp.cpp#L77`](../middleend/pass/sccp.cpp#L77)
- `evalArithmetic`：[`sccp.cpp#L122`](../middleend/pass/sccp.cpp#L122)
- `evalIcmp`：[`sccp.cpp#L176`](../middleend/pass/sccp.cpp#L176)
- `evalPhi`：[`sccp.cpp#L210`](../middleend/pass/sccp.cpp#L210)
- `buildUseLists`：[`sccp.cpp#L233`](../middleend/pass/sccp.cpp#L233)
- `rewriteOperandsInInst`：[`sccp.cpp#L407`](../middleend/pass/sccp.cpp#L407)
- `foldConstBrInBlock`：[`sccp.cpp#L517`](../middleend/pass/sccp.cpp#L517)
- 主入口 `SCCPPass::runOnFunction`：[`sccp.cpp#L550`](../middleend/pass/sccp.cpp#L550)
- Pass 声明 `SCCPPass`：[`sccp.h#L10`](../middleend/pass/sccp.h#L10)

---

## 1. SCCP 做什么、不做什么

### 做什么

1. **常量传播（Constant Propagation）**
   - 对 SSA 寄存器建立三值格（lattice）：`UNDEF / CONST / OVERDEF`。
   - 在可达控制流上求不动点，尽可能把寄存器值归约为 `CONST`。

2. **稀疏（Sparse）**
   - 不像“传统数据流分析”那样每次遍历所有指令/所有边。
   - 使用 **工作队列（worklist）**：只有当“块变可达”或“寄存器的格值变化”时，才重新触发相关指令评估。

3. **条件可达性推理（Conditional Reachability）**
   - 对 `br i1 cond, T, F`：
     - 若 `cond` 推理为常量：只标记其中一条边可达。
     - 若未知：两条边都标记可达。

4. **最终 IR 改写（Rewrite / Fold）**
   - 将推理为常量的寄存器使用点替换为立即数。
   - 在 rewrite 之后，若分支条件变成了立即数（例如 `br i1 1`），将其**安全地**改写为无条件跳转。

### 不做什么（本实现的取舍）

- **不做跨访存的传播**：
  - `load/call/gep/alloca` 等对值域不透明的指令在本实现中被保守视为 `OVERDEF`。
  - 这意味着它无法把“内存里写入的常量”再读出来当作常量传播（这是 SCCP 的进阶版本，需要别名分析/内存 SSA 等）。

- **不在 SCCP 内部删除不可达块**：
  - 本实现把“删除不可达块”的职责交给流水线中的 `RemoveUnreachablePass`（见 `main.cpp`）。
  - SCCP 本身只做 reachability 推理 + 分支折叠（折叠只是把 `br_cond` 变 `br_uncond`），不做块级删除。

---

## 2. 关键数据结构

### 2.1 三值格（Lattice）

对每个 SSA 寄存器 `%reg_x` 维护一个格值：

- `UNDEF`：尚未确定（未在可达路径上见到定义、或依赖尚未就绪）。
- `CONST(c)`：确定为某个常量（i32 或 f32 立即数）。
- `OVERDEF`：无法确定为常量（例如来源于 load/call，或不同路径合并出现冲突）。

对应代码：

- `enum class LatticeKind / struct LatticeVal`：[`sccp.cpp#L41`](../middleend/pass/sccp.cpp#L41)

### 2.2 meet（合并）

当多个路径汇合（尤其是 `phi`）时需要合并格值：

- `meet(OVERDEF, x) = OVERDEF`
- `meet(UNDEF, x) = x`
- `meet(CONST(a), CONST(b)) = CONST(a)` 如果 `a==b`，否则 `OVERDEF`

这一设计直观解释：
- 任一路径“不确定”，整体就“不确定”。
- `UNDEF` 相当于“没信息”，不会影响结果。

对应代码：

- `meet(...)`：[`sccp.cpp#L67`](../middleend/pass/sccp.cpp#L67)

### 2.3 users（使用点索引 / 反向 use-list）

为了做到“稀疏”，需要在某个寄存器值发生变化时，只重算依赖它的指令：

- `users[reg] = 所有使用 reg 的指令列表`

构建方式：遍历函数所有指令，对每个操作数是寄存器的情况，登记该指令。

对应代码：

- `buildUseLists(...)`：[`sccp.cpp#L233`](../middleend/pass/sccp.cpp#L233)

### 2.4 reachable（可达块集合）与 preds（前驱集合）

- `reachable`：SCCP 推理出的“可执行基本块集合”。
- `preds`：来自 CFG 分析的“前驱集合”（本实现从 `CFG::invG_id` 转换而来）。

在处理 `phi` 时仅考虑：
- 该 incoming 的前驱块本身是 reachable
- 且在 CFG 上确实是当前块的前驱（避免不一致 CFG 造成的错误合并）

---

## 3. 工作队列算法（总体流程）

## 3.1 实现流程（按代码一步步走一遍）

这一小节专门回答“代码到底是怎么跑起来的”。你可以把它当成 `SCCPPass::runOnFunction` 的逐段导读。

对应入口：[`sccp.cpp#L550`](../middleend/pass/sccp.cpp#L550)

### 第 0 步：拿 CFG 分析结果（为 preds / 可达性推理做准备）

- SCCP 需要知道每个块的前驱集合，用于 `phi` 的合并与校验（只合并可达前驱）。
- 本实现通过分析管理器获取 CFG：[`sccp.cpp#L552`](../middleend/pass/sccp.cpp#L552)
- 然后把 `cfg->invG_id` 转成 `preds` 集合：[`sccp.cpp#L622`](../middleend/pass/sccp.cpp#L622)

### 第 1 步：构建两张“索引表”（为稀疏更新做准备）

1）`inst2block`：指令 -> 所属块 id

- 目的：从 worklist 弹出指令时，能立刻判断“这条指令所在块是否 reachable”。
- 对应代码：[`sccp.cpp#L563`](../middleend/pass/sccp.cpp#L563)

2）`users`：寄存器 -> 使用它的所有指令（反向 use-list）

- 目的：当某个寄存器 lattice 变化时，只把受影响的指令入队（这就是“稀疏 sparse”）。
- 构建：`buildUseLists(...)`：[`sccp.cpp#L233`](../middleend/pass/sccp.cpp#L233)
- 在 `runOnFunction` 中调用：[`sccp.cpp#L572`](../middleend/pass/sccp.cpp#L572)

### 第 2 步：初始化 lattice（避免“把未知当常量”的错误）

- `vals[reg]` 保存每个 SSA 寄存器的格值（`UNDEF/CONST/OVERDEF`）。
- 关键点：函数参数在函数体内没有定义指令，如果一直保持 `UNDEF`，可能导致错误地收敛成 `CONST`。
- 因此本实现把所有参数初始化为 `OVERDEF`（编译期未知）：[`sccp.cpp#L578`](../middleend/pass/sccp.cpp#L578)

### 第 3 步：初始化 reachable 与两条 worklist

SCCP 同时维护：

- `reachable`：当前推导出的“可执行块集合”（条件可达性）
- `blockWork`：刚刚变为 reachable 的块（要把块内指令入队、并处理终结指令扩展可达性）
- `instWork`：需要重新评估的指令（由 users/phi/块内入队触发）

对应代码：

- `reachable` 与队列创建：[`sccp.cpp#L590`](../middleend/pass/sccp.cpp#L590)
- `enqueuePhiOfBlock`：当出现新可执行边时，后继块的 `phi` 需要重算：[`sccp.cpp#L598`](../middleend/pass/sccp.cpp#L598)
- `markBlock`：块第一次变可达就进 `blockWork`：[`sccp.cpp#L610`](../middleend/pass/sccp.cpp#L610)
- 入口块（约定 id=0）标记可达：[`sccp.cpp#L620`](../middleend/pass/sccp.cpp#L620)

### 第 4 步：定义“格值更新的传播规则”（updateVal / enqueueUsers）

这是 SCCP 传播的“发动机”：

- `enqueueUsers(reg)`：把使用 reg 的所有指令入 `instWork`：[`sccp.cpp#L630`](../middleend/pass/sccp.cpp#L630)
- `updateVal(reg, nv)`：若 reg 的 lattice 发生变化，就写回并触发 `enqueueUsers`：[`sccp.cpp#L636`](../middleend/pass/sccp.cpp#L636)

直觉：
- 一条指令的结果变“更确定”或“更不确定”，所有依赖它的指令都需要重算。
- 但只重算 users，而不是全函数扫描，这就是稀疏。

### 第 5 步：定义两类核心处理器：evalInst（算值）+ processTerminator（推可达性）

1）`evalInst(inst, bid)`：对普通指令求值，更新 def 寄存器的 lattice

- 入口：[`sccp.cpp#L651`](../middleend/pass/sccp.cpp#L651)
- 常见分支：
  - 二元运算折叠：`evalArithmetic`：[`sccp.cpp#L122`](../middleend/pass/sccp.cpp#L122)
  - 比较折叠：`evalIcmp`：[`sccp.cpp#L176`](../middleend/pass/sccp.cpp#L176)
  - `phi` 合并（只看可达前驱）：`evalPhi`：[`sccp.cpp#L210`](../middleend/pass/sccp.cpp#L210)

2）`processTerminator(bid, block)`：只做“可执行边/块”标记，不改 IR

- 入口：[`sccp.cpp#L704`](../middleend/pass/sccp.cpp#L704)
- `br_uncond`：直接标记目标块可达，并触发后继 `phi`：见同段代码
- `br_cond`：
  - 若 cond 已经是常量：只标记其中一条边可达
  - 若 cond 不确定：两条边都标记可达
- 重要取舍：分析阶段只标记，不改 IR（避免循环头暂态常量导致错误 CFG 修改）。

### 第 6 步：worklist 主循环（求不动点）

主循环位置：[`sccp.cpp#L767`](../middleend/pass/sccp.cpp#L767)

整体逻辑与本文前面的伪代码一致：

1）先清空 `blockWork`

- 弹出一个新可达块
- 将该块内所有指令入 `instWork`
- 立刻处理该块终结指令（扩展可达块/可执行边）

2）再处理 `instWork`

- 弹出一条指令，先用 `inst2block` 找到它所属块，并检查该块是否 reachable
- 若是终结指令：重处理该块当前终结指令（因为 cond 可能刚变成常量）
- 否则：走 `evalInst` 更新格值；若更新触发 `updateVal`，会自动把 users 入队

直到两个队列都空为止，达到不动点。

### 第 7 步：收敛后才做 IR 改写（Rewrite + 最终折叠）

这一步开始真正“改 IR”，目的不是继续推理，而是把推理结果落地：

1）Rewrite：把能确定为常量的寄存器操作数替换为立即数

- 例如把 `br i1 %cond, T, F` 改成 `br i1 1, T, F`
- 遍历调用：[`sccp.cpp#L808`](../middleend/pass/sccp.cpp#L808)
- 单指令改写逻辑：`rewriteOperandsInInst`：[`sccp.cpp#L407`](../middleend/pass/sccp.cpp#L407)

2）最终折叠：把 `br i1 1/0` 折叠成 `br label %Keep`

- 对应函数：`foldConstBrInBlock`：[`sccp.cpp#L517`](../middleend/pass/sccp.cpp#L517)
- 在 `runOnFunction` 中遍历所有块执行：[`sccp.cpp#L818`](../middleend/pass/sccp.cpp#L818)

### 第 8 步：一致性清理 + 延迟释放 + 失效分析缓存

- `phi` incoming 清理：防止出现“指向已不存在块的 label”这类脏项：
  - `cleanupPhiIncoming`：[`sccp.cpp#L363`](../middleend/pass/sccp.cpp#L363)
  - 调用点：[`sccp.cpp#L825`](../middleend/pass/sccp.cpp#L825)
- 延迟释放被替换的旧指令（避免 worklist/users 中的旧指针悬空）：[`sccp.cpp#L827`](../middleend/pass/sccp.cpp#L827)
- 最后让分析缓存失效（CFG 等分析结果需要重新计算）：[`sccp.cpp#L829`](../middleend/pass/sccp.cpp#L829)

---

补充：你问过“死定义怎么删”。本 SCCP 不直接删除死定义；SCCP 的输出（常量化/分支折叠/不可达边收缩）会让后续的 ADCE、RemoveUnreachable 更容易把死代码清掉。

本实现使用两条队列：

- `blockWork`：新变为 reachable 的基本块 id
- `instWork`：需要重新评估的指令（通常是某寄存器的 users 或某块里的指令）

核心不动点流程（伪代码）：

```text
markBlock(entry)

while blockWork 非空 或 instWork 非空:
  while blockWork 非空:
    bid = pop(blockWork)
    将 bid 块内所有指令入队 instWork
    处理 bid 的 terminator，基于 cond 推理标记 successor 可达

  if instWork 非空:
    inst = pop(instWork)
    bid = inst 所在块
    if bid 不可达: continue

    if inst 是 terminator:
      重新处理该块的 terminator（因为 cond 可能刚变成 CONST）
    else:
      评估 inst，若定义寄存器格值发生变化 => 把该寄存器的 users 入队
```

为什么 terminator 要特殊处理？
- 因为 `br_cond` 的条件可能在稍后才被推导为常量。
- 一旦条件变常量，reachability 会收缩到单边，需要立刻影响后续的 `phi` 合并与可达块扩展。

对应代码：

- 主循环 worklist：[`sccp.cpp#L767`](../middleend/pass/sccp.cpp#L767)
- `processTerminator(...)`：[`sccp.cpp#L704`](../middleend/pass/sccp.cpp#L704)

---

## 4. 指令求值规则（evalInst）

本实现对不同指令采取不同策略。

### 4.1 算术指令（ArithmeticInst）

- 若任一操作数 `OVERDEF` => 结果 `OVERDEF`
- 若任一操作数 `UNDEF` => 结果 `UNDEF`
- 若两个都是常量：执行常量折叠

注意：
- 对 `DIV/MOD/FDIV` 选择保守策略：直接 `OVERDEF`，避免除零、浮点细节等导致“编译期折叠行为”与“运行时行为”不一致。

对应代码：

- `evalArithmetic(...)`：[`sccp.cpp#L122`](../middleend/pass/sccp.cpp#L122)

### 4.2 比较（ICMP）

- 两边都是常量 i32 时折叠为 `0/1`（i32 立即数）。

对应代码：

- `evalIcmp(...)`：[`sccp.cpp#L176`](../middleend/pass/sccp.cpp#L176)

### 4.3 ZEXT

- 若源是常量 i32，则结果为相同常量（本项目 IR 中 i1 与 i32 常量统一用 i32 立即数表达）。

### 4.4 PHI

- 只合并来自 **reachable 前驱** 的 incoming。
- 通过 `meet` 合并，遇到 `OVERDEF` 可提前停止。

对应代码：

- `evalPhi(...)`：[`sccp.cpp#L210`](../middleend/pass/sccp.cpp#L210)

### 4.5 LOAD / CALL / GEP / ALLOCA / FCMP / 类型转换等

- 统一保守：结果设为 `OVERDEF`

原因：
- 这些指令要么涉及内存/副作用，要么本实现不具备精确求值模型。
- SCCP 在答辩时强调的点：**正确性优先于激进优化**。

---

## 5. Reachability 与分支处理（processTerminator）

对 terminator 分两类：

1. `br label %T`：直接把 `%T` 标记为 reachable。
2. `br i1 cond, %T, %F`：
   - 若 `cond` 的 lattice 是 `CONST`：
     - **仅标记一条边**（`T` 或 `F`）为 reachable
     - 重要：在“分析迭代阶段”**不改写 IR**
   - 若 `cond` 不是常量：两条边都标记 reachable

为什么分析阶段不能直接把 `br_cond` 改成 `br_uncond`？

这是一个很容易被问到的坑：

- 在循环头块，`phi` 初始只会看到入口前驱的 incoming，容易暂时推出一个常量。
- 随着回边变可达，`phi` 合并后可能变为 `OVERDEF`（即不再是常量）。
- 如果你在“还没收敛”时就把分支改写了，CFG 结构改变会让后续收敛过程走不回去，可能导致：
  - 误删块、悬空 label（LLVM IR 不合法）
  - 或程序语义错误 / 运行时崩溃

所以本实现遵循标准做法：
- **先求不动点（只做标记）**
- **最后再改写 IR**

对应代码：

- `processTerminator(...)`（分析阶段只标记可达，不改 IR）：[`sccp.cpp#L704`](../middleend/pass/sccp.cpp#L704)

---

## 6. 最终改写（Rewrite + Final Fold）

### 6.1 Rewrite：把寄存器使用点替换为常量

对每条指令做一次遍历：
- 如果某个操作数是 `%reg_x` 且 `vals[x] = CONST(c)`，则把这个操作数替换为 `c`。

这一步会把：
- `br i1 %reg_14, T, F` 变成 `br i1 1, T, F`

对应代码：

- `rewriteOperandsInInst(...)`：[`sccp.cpp#L407`](../middleend/pass/sccp.cpp#L407)

### 6.2 Final Fold：把常量条件分支折叠为无条件分支

对每个基本块：
- 如果 terminator 是 `br_cond` 且条件已经是 i32 立即数：
  - `ci != 0` 选 true 边，否则选 false 边
  - 将 terminator 替换为 `br_uncond` 跳向选中的目标

实现细节（安全性）：
- **不会折叠到不存在的目标块**：若 `keep` 块不存在，直接不折叠。
- 旧 terminator 指针会延迟释放（放到 `trash` 里，最后统一 delete），避免 worklist 中存在悬挂指针。

对应代码：

- `foldConstBrInBlock(...)`：[`sccp.cpp#L517`](../middleend/pass/sccp.cpp#L517)

### 6.3 PHI incoming 清理

分支折叠意味着某些前驱边被“逻辑删除”（虽然块可能还在，但从 CFG 角度不再可达/不再有这条边）。
为了避免 phi 引用不存在的标签或脏 incoming：
- 运行 `cleanupPhiIncoming(function)` 清理不存在 label 的 incoming。

对应代码：

- `cleanupPhiIncoming(...)`：[`sccp.cpp#L363`](../middleend/pass/sccp.cpp#L363)

（注：最终的“删不可达块”仍由流水线中的 `RemoveUnreachablePass` 完成。）

---

## 7. 与优化流水线的关系（答辩常问）

在 `main.cpp` 的 `-O1` 流水线中，SCCP 的位置大致是：

- RemoveUnreachable
- UnifyReturn
- Mem2Reg
- Inline
- ScalarCSE
- **SCCP（本实现）**
- ScalarLICM
- ADCE
- RemoveUnreachable（再次清理）

对应代码：

- SCCP pass 入口：[`sccp.cpp#L550`](../middleend/pass/sccp.cpp#L550)
- Pass 声明：[`sccp.h#L10`](../middleend/pass/sccp.h#L10)

为什么 SCCP 放在 mem2reg 之后？
- SCCP 利用 SSA + phi 的结构做合并，mem2reg 把局部变量提升成 SSA 会显著提升 SCCP 的效果。

为什么 SCCP 不自己删不可达块？
- 这是职责划分：SCCP 专注“推理 + 局部折叠”，块级清理由专门 pass 处理更稳。
- 同时避免多个 pass 叠加修改 CFG 时出现缓存/分析结果过期引发的风险。

---

## 8. 复杂度与正确性讨论

### 8.1 复杂度直觉

- 构建 use-list：对每条指令扫描其操作数，近似 $O(N)$。
- 迭代过程：
  - 每个寄存器格值单调从 `UNDEF -> CONST -> OVERDEF`（最多两次提升），因此更新次数是有上界的。
  - 每次更新只会把“使用该寄存器的指令”入队，整体趋近于稀疏线性。

### 8.2 正确性关键点

- meet 的单调性保证收敛。
- `phi` 只考虑 reachable 前驱，避免把“不可执行路径”引入合并。
- 分支折叠推迟到不动点之后，避免循环头误折叠。

---

## 9. 当前实现的局限与可扩展方向（加分点）

如果答辩老师追问“还能怎么做更强”，可以按下面说：

1. **跨访存 SCCP（Memory-aware SCCP）**
   - 需要别名分析/内存 SSA，才能把 `store 3 -> load` 推成常量。

2. **更全面的常量折叠**
   - 可在保证安全的前提下折叠 `div/mod`（需处理除零与溢出语义）。

3. **把 reachable 推理结果交给 RemoveUnreachable**
   - 当前是独立推理（SCCP）+ 再由通用 `RemoveUnreachable` 清理。
   - 可以进一步把 SCCP 推理出的可达边信息传递给 CFG 更新/后续 pass，减少工作。

---

## 10. 一句话总结（答辩用）

本 SCCP 实现用三值格在 SSA 上做稀疏不动点求解：当寄存器值变更或块变可达时增量更新；对常量条件分支只在收敛后进行 IR 折叠，从而在保证正确性的前提下消除大量恒真/恒假分支，并把可确定的寄存器替换为立即数。
