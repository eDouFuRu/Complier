# 控制流图（CFG）构建：零基础通俗讲解（后端 MIR 版本）

这份文档用“完全零基础”的视角解释：什么是控制流图（CFG），以及本项目后端是如何从 MIR 的基本块与跳转指令里把 CFG 构建出来的。

本文所有源码跳转都使用“相对路径链接”（例如 `../backend/...`），通常不会触发安全提示，也不会打开新的窗口。

---

## 1. CFG 到底是什么（先用人话讲清楚）

把一个函数想象成“很多段小程序片段（基本块）拼起来”。

- **基本块（Basic Block）**：一段“从上到下顺序执行”的指令序列，中间不会“跳走”。
- **跳转（Branch）/返回（Return）**：会改变下一步去哪里执行。

CFG（Control Flow Graph，控制流图）就是：

- **点（节点）** = 基本块
- **边（有向边）** = “从这个基本块执行完可能会去到哪个基本块”

你可以把 CFG 理解成“函数执行路线图”。后端很多分析/优化都需要它，比如：

- 活跃性分析（寄存器分配要用）
- 可达性/死代码删除
- 支配关系、循环识别

---

## 2. 这份 CFG 是从什么数据结构里“长出来”的？

### 2.1 函数里装着哪些基本块？

后端 MIR 的函数对象：

- 文件：[backend/mir/m_function.h](../backend/mir/m_function.h)
- 定位（blocks 字段）：[backend/mir/m_function.h#L10](../backend/mir/m_function.h#L10)

关键点：

- `Function::blocks` 是一个 `map<uint32_t, Block*>`
- key（`uint32_t`）就是基本块的 **编号/标签**（比如 0,1,2…）

### 2.2 一个基本块里有什么？

基本块对象：

- 文件：[backend/mir/m_block.h](../backend/mir/m_block.h)
- 定位（insts / blockId）：[backend/mir/m_block.h#L10](../backend/mir/m_block.h#L10)

关键点：

- `Block::insts` 是一个指令列表（`deque<MInstruction*>`）
- `Block::blockId` 是这个块的编号

---

## 3. 为什么 CFGBuilder 需要 “TargetInstrAdapter”？

你可能会问：

> CFG 不就是找 `br` / `ret` 这些指令吗？为什么还要绕一层接口？

原因：**不同指令集（AArch64 / RISC-V / …）的“跳转/返回指令长得不一样”**。

所以项目里做了一个抽象：

- `TargetInstrAdapter` 提供统一的询问方式：
  - 这条指令是不是 return？
  - 是不是无条件跳转？
  - 是不是条件跳转？
  - 跳到哪个基本块？

接口位置：

- 文件：[backend/target/target_instr_adapter.h](../backend/target/target_instr_adapter.h)
- 定位（isReturn / isUncondBranch / isCondBranch / extractBranchTarget）：
  - [backend/target/target_instr_adapter.h#L30](../backend/target/target_instr_adapter.h#L30)

AArch64 的具体实现（把 AArch64 指令识别成“return/branch”）：

- 文件：[backend/targets/aarch64/aarch64_instr_adapter.cpp](../backend/targets/aarch64/aarch64_instr_adapter.cpp)
- 定位：
  - isReturn：[backend/targets/aarch64/aarch64_instr_adapter.cpp#L47](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L47)
  - isUncondBranch：[backend/targets/aarch64/aarch64_instr_adapter.cpp#L53](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L53)
  - isCondBranch：[backend/targets/aarch64/aarch64_instr_adapter.cpp#L59](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L59)
  - extractBranchTarget：[backend/targets/aarch64/aarch64_instr_adapter.cpp#L75](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L75)

这层抽象的好处：CFGBuilder 不用关心具体 ISA，只要问 adapter 就行。

---

## 4. CFG 的“图结构”长什么样？

CFG 的数据结构在这里：

- 文件：[backend/common/cfg.h](../backend/common/cfg.h)
- 定位（CFG 成员字段）：[backend/common/cfg.h#L10](../backend/common/cfg.h#L10)

里面有几组关键字段：

- `blocks[id] -> Block*`：从编号找到块
- `graph[from] -> vector<Block*>`：从 from 出发能到的后继块（指针版）
- `graph_id[from] -> vector<uint32_t>`：同样的后继关系，但只存编号（算法更方便）
- `inv_graph` / `inv_graph_id`：反向图（前驱列表）
- `entry_block`：入口块
- `ret_block`：某个 return 块（注意：当前实现只记录找到的第一个 return 块）

“加点/加边”的具体实现：

- 文件：[backend/common/cfg.cpp](../backend/common/cfg.cpp)
- 定位：
  - addNewBlock：[backend/common/cfg.cpp#L8](../backend/common/cfg.cpp#L8)
  - makeEdge：[backend/common/cfg.cpp#L22](../backend/common/cfg.cpp#L22)
  - buildGraphAdjacencyList：[backend/common/cfg.cpp#L65](../backend/common/cfg.cpp#L65)

你可以把 `makeEdge(from,to)` 理解为：

> 在路线图里画一条箭头：from → to

它同时会把正向图和反向图都更新，并且避免重复边。

---

## 5. CFGBuilder：一步步“把图画出来”

CFGBuilder 的核心代码：

- 头文件：[backend/common/cfg_builder.h](../backend/common/cfg_builder.h)
  - 定位（buildCFGForFunction）：[backend/common/cfg_builder.h#L10](../backend/common/cfg_builder.h#L10)
- 实现：[backend/common/cfg_builder.cpp](../backend/common/cfg_builder.cpp)
  - 定位（buildCFGForFunction）：[backend/common/cfg_builder.cpp#L5](../backend/common/cfg_builder.cpp#L5)

下面我们按 `buildCFGForFunction` 的流程，用“人话 + 对照代码”解释。

### 5.1 第 0 步：空函数直接返回

在这里：

- 文件：[backend/common/cfg_builder.cpp](../backend/common/cfg_builder.cpp)
- 定位：[backend/common/cfg_builder.cpp#L5](../backend/common/cfg_builder.cpp#L5)

逻辑：

- 如果 `func == nullptr` 或者 `func->blocks` 为空：返回 `nullptr`

这是防御式编程：避免后面访问空指针。

### 5.2 第 1 步：把所有基本块“登记成节点”

代码大意（你可以直接看源码）：

- 新建 `CFG* cfg = new CFG()`
- 遍历 `func->blocks`：对每个 `(id, block)` 调 `cfg->addNewBlock(id, block)`

对应：

- addNewBlock 实现：[backend/common/cfg.cpp#L8](../backend/common/cfg.cpp#L8)

它做的事很像：

> 先把“地图上的所有站点”都注册好，并且把邻接表数组扩容到能装下这些 id。

### 5.3 第 2 步：确定入口块 entry

代码：如果存在编号为 0 的块，就把它当入口：

- [backend/common/cfg_builder.cpp#L10](../backend/common/cfg_builder.cpp#L10)

通俗理解：

> 这个项目默认“块 0 是函数从哪里开始执行”。

### 5.4 第 3 步：扫描每个块的指令，找“显式跳转边”

核心在 `getBlockTargets(block)`：

- 文件：[backend/common/cfg_builder.cpp](../backend/common/cfg_builder.cpp)
- 定位（getBlockTargets）：[backend/common/cfg_builder.cpp#L31](../backend/common/cfg_builder.cpp#L31)

它做的事：

1) 如果这个块没有指令，返回空 targets
2) 从上到下扫描块内指令：
   - 如果遇到 `return`：直接返回空 targets（因为 return 后不会再跳到别的块）
   - 如果遇到（无条件/条件）跳转：
     - 用 `adapter_->extractBranchTarget(inst)` 提取目标块号
     - 放进 targets

然后 `buildCFGForFunction` 会对每个 target 调：

- `cfg->makeEdge(block->blockId, target)`

对应：

- makeEdge：[backend/common/cfg.cpp#L22](../backend/common/cfg.cpp#L22)

一句话总结这一步：

> 先把“写在指令里的跳转”（`b label` / `b.ne label` / …）都画成边。

### 5.5 第 4 步：补“隐式顺序执行边”（Fallthrough）

很多时候，一个块末尾没有写 `b next`，但程序还是会“顺着往下执行到下一个块”。

这种“顺着走”的边叫 **fallthrough（直落边/顺序边）**。

补边函数：

- addFallthroughEdges：见 [backend/common/cfg_builder.cpp](../backend/common/cfg_builder.cpp)
- 定位：[backend/common/cfg_builder.cpp#L47](../backend/common/cfg_builder.cpp#L47)

它的规则很朴素：

- 如果一个块里出现了 `return`：不需要 fallthrough
- 如果出现了 **无条件跳转**：不需要 fallthrough（因为已经跳走了）
- 否则：认为它会顺序落到 `next_id = id + 1`（前提是这个 next_id 的块真的存在）

非常关键的一点：

- 它没有把“条件跳转”算作终止，所以：
  - **只有条件跳转**（比如 `b.ne label_true`）时，fallthrough 会成为“否则分支”。

一句话总结：

> 这一步把“没有写出来但实际会发生的顺序执行”也画进图里。

### 5.6 第 5 步：找一个 return 块（ret_block）

最后，CFGBuilder 扫一遍块：

- 如果这个块最后一条指令是 return，就把它记作 `cfg->ret_block` 并停止

位置：

- [backend/common/cfg_builder.cpp#L18](../backend/common/cfg_builder.cpp#L18)

注意：

- 如果函数里有多个 return（多个出口），这里目前只记录**找到的第一个**。
- 但这不影响 CFG 的边本身（边已经在前面建好了）。

---

## 6. 用一个小例子把“显式边 + fallthrough 边”讲透

假设我们有这样的结构：

```c
if (cond) {
  A();
}
B();
```

一种常见的块布局可能是：

- Block 0：计算 cond；如果真跳到 Block 1
- Block 1：执行 A；然后顺序到 Block 2
- Block 2：执行 B；return

图长这样：

```
  [0] --(cond true)--> [1]
   |                  |
   | (fallthrough)    | (fallthrough)
   v                  v
  [2] <---------------
```

你可以看到：

- `getBlockTargets` 负责把 `0 -> 1` 这种“写在指令里”的边加上
- `addFallthroughEdges` 负责把 `0 -> 2`、`1 -> 2` 这种“顺序走”的边补上

---

## 7. 你可以怎么调试/验证 CFG 构建结果？

最简单的方式：

1) 在 `CFGBuilder::buildCFGForFunction` 返回前打印 `cfg->graph_id`
2) 或者调用 `CFG::buildGraphAdjacencyList()` 得到邻接表（id 版）

相关函数：

- CFG::buildGraphAdjacencyList：见 [backend/common/cfg.cpp](../backend/common/cfg.cpp)
  - 定位：[backend/common/cfg.cpp#L65](../backend/common/cfg.cpp#L65)

---

## 8. 本实现的“假设”和“局限”

为了简单、好用，这个 CFGBuilder 隐含了一些假设：

1) **入口块是 0 号块**（如果存在）
2) fallthrough 用 `id+1` 推断，这要求基本块编号和布局大致按顺序
3) `ret_block` 只记录第一个 return 块（多出口函数仍然是可能的）

这些在教学/课程工程里通常是足够的。

---

## 9. 相关源码索引（便于你按图索骥）

- CFGBuilder：
  - [backend/common/cfg_builder.h](../backend/common/cfg_builder.h)
  - [backend/common/cfg_builder.cpp](../backend/common/cfg_builder.cpp)
- CFG 图结构：
  - [backend/common/cfg.h](../backend/common/cfg.h)
  - [backend/common/cfg.cpp](../backend/common/cfg.cpp)
- 目标指令适配器（识别 br/ret 的统一接口）：
  - [backend/target/target_instr_adapter.h](../backend/target/target_instr_adapter.h)
- AArch64 指令适配器（具体识别 AArch64 的 b/b.xx/ret）：
  - [backend/targets/aarch64/aarch64_instr_adapter.h](../backend/targets/aarch64/aarch64_instr_adapter.h)
  - [backend/targets/aarch64/aarch64_instr_adapter.cpp](../backend/targets/aarch64/aarch64_instr_adapter.cpp)
- MIR 基本块与函数结构：
  - [backend/mir/m_block.h](../backend/mir/m_block.h)
  - [backend/mir/m_function.h](../backend/mir/m_function.h)
