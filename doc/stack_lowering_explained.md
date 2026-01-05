# StackLowering（栈相关 Lowering）是怎么实现的（零基础版，带可点击源码跳转）

> 本文面向“完全零基础 + 想顺着代码读懂 StackLowering”的同学。
>
> 跳转方式：请用 VS Code 的 **Markdown 预览**（`Ctrl+Shift+V`）点击链接打开源码。
> - 文档只使用相对路径链接（如 `../backend/...`），一般不会触发安全提示，也不会打开新窗口。
> - 如果 `#Lxxx` 没精确跳到行：先点链接打开文件，再按 `Ctrl+G` 输入行号即可。

---

## 1. StackLowering 是干什么的？一句话版

**StackLowering** 的任务是：把后端流水线中仍然“抽象/伪造”的东西，统一落成真正的 AArch64 栈帧与内存访问指令。

你可以把它理解为：
- 前面（IR 选指 + RA）阶段，为了方便，会保留一些“伪指令 / 伪操作数”（比如 `LSLOT/SSLOT`、`MOVE`、`FrameIndex`）
- StackLowering 把这些伪东西 **消解（lower）** 成真实 AArch64 指令（`LDR/STR/ADD/SUB/LDP/STP/...`）

实现入口在：
- [backend/targets/aarch64/passes/lowering/stack_lowering.cpp](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L1)
- 类定义在： [backend/targets/aarch64/passes/lowering/stack_lowering.h](../backend/targets/aarch64/passes/lowering/stack_lowering.h#L1)

---

## 2. 它在流水线的哪一步跑？（非常重要）

StackLowering 是 **Post-RA**（寄存器分配之后）执行的：

- 在 [backend/targets/aarch64/aarch64_target.cpp](../backend/targets/aarch64/aarch64_target.cpp#L55) 里：
  - RA： [ra.allocate(*backend, s_regInfo)](../backend/targets/aarch64/aarch64_target.cpp#L66)
  - Post-RA： [StackLoweringPass sl; sl.runOnModule(*backend)](../backend/targets/aarch64/aarch64_target.cpp#L71-L72)

为什么要放在 RA 后？
- 因为 RA（你们当前是 spill-all）会插入 `FILoadInst/FIStoreInst`（`LSLOT/SSLOT`），这些是“访问 spill slot 的伪指令”。
- StackLowering 负责把它们变成真实的 `[sp, #off]` 形式的 `LDR/STR`。

---

## 3. StackLowering 的总体结构（读代码路线）

### 3.1 `runOnModule`：遍历所有函数

- [StackLoweringPass::runOnModule](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L10-L18)

逻辑很简单：对 `module.functions` 里的每个函数调用 `lowerFunction(func)`。

### 3.2 `lowerFunction`：真正的核心

- [StackLoweringPass::lowerFunction](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L132)

你可以把 `lowerFunction` 理解成按顺序做了 5 件大事：

1) 计算栈帧布局与栈大小（stackSize）
2) 在入口块插入 Prologue（建立栈帧）
3) 消解伪指令/伪操作数（MOVE / LSLOT / SSLOT / FrameIndex）
4) Post-RA 指令合法化（修复 AArch64 对寄存器位宽的语法限制）
5) 修复超大偏移的访存（把大 offset 先算到临时寄存器）
6) 在每个 RET 前插入 Epilogue（拆栈帧并恢复寄存器）

下面逐个解释。

---

## 4. 第 1 步：计算栈帧布局（stackSize 从哪来？）

在函数一开始就做了：

- [stackSize = func->frameInfo.calculateOffsets()](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L139)

含义：
- `frameInfo` 里记录了这个函数需要的栈对象：
  - 局部变量（alloca）
  - RA 的 spill slot（溢出槽）
  - outgoing args 区（如果有）
- `calculateOffsets()` 会给每个对象分配一个 `offset`（相对某个基准），并返回总 `stackSize`
- 随后强制做 16 字节对齐：见 [stack_lowering.cpp#L140](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L140)

这一步的直接结果：后续只要知道“哪个对象”，就能查出它的 `off`，最终变成 `[sp + off]`。

---

## 5. 第 2 步：插入 Prologue（建立栈帧）

在入口块开头插入 Prologue：

- Prologue 注释与插入位置： [stack_lowering.cpp#L151-L176](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L151-L176)

你们 Prologue 做了三件事：

1) 保存旧的 `x29(fp)` 和 `x30(lr)`：
- `stp x29, x30, [sp, #-16]!`

2) 设置新的帧指针：
- `mov x29, sp`

3) 为局部变量/spill slot 腾出空间：
- `sub sp, sp, #stackSize`（如果立即数不够编码，会先 materialize 到 `x9`）

为什么一定要有 Prologue？
- 你需要一个“本函数专属的栈帧空间”来放局部变量/溢出槽
- 你需要保存返回地址（`x30`）和旧帧指针（`x29`），保证函数返回与调用链正确

---

## 6. 第 3 步：消解伪指令/伪操作数（你问的“是否实现了 MOVE 消解”就在这里）

这一段循环名字就写得很明确：
- [Lower pseudo insts and frame indices](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L179)

它遍历每个基本块的每条指令，然后按 `InstKind` 分类处理。

### 6.1 MOVE 伪指令消解：你已经做了

判断点：
- [if (mi->kind == InstKind::MOVE)](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L187-L191)

具体实现函数：
- [lowerMoveInst](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L62)

`lowerMoveInst` 处理了三类常见 MOVE：

1) **寄存器到寄存器**：
- 浮点用 `FMOV`
- 整数用 `createMove`（最终是 AArch64 的 MOV/等价形式）
- 见 [stack_lowering.cpp#L81-L99](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L81-L99)

2) **整数立即数**：
- 用 `MOVZ/MOVK` 序列 materialize 立即数
- 见 [stack_lowering.cpp#L110-L124](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L110-L124)

3) **浮点立即数**：
- 先把 float 的 bit pattern 装到 `w9`，再 `FMOV` 到浮点寄存器
- 见 [stack_lowering.cpp#L125-L138](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L125-L138)

其它无法处理的 MOVE：当前实现会删除（drop）它（非常保守，但保证不生成非法指令）。

> 回答你的问题：**是的，你已经实现了“移动指令（MOVE）伪指令的消解”**，入口就是 `lowerMoveInst`。

### 6.2 LSLOT/SSLOT 消解：把 spill slot 伪指令变成 `LDR/STR [sp, #off]`

这是 RA（spill-all）最依赖的环节。

- LSLOT（`FILoadInst`）→ `LDR`：
  - 判断： [InstKind::LSLOT](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L193)
  - 查偏移： [getSpillSlotOffset](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L201)
  - 生成 `LDR dst, [sp, #off]`： [createInstr2(LDR,...)](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L203)

- SSLOT（`FIStoreInst`）→ `STR`：
  - 判断： [InstKind::SSLOT](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L209)
  - 查偏移： [getSpillSlotOffset](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L217)
  - 生成 `STR src, [sp, #off]`： [createInstr2(STR,...)](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L219)

这就是“spill slot 最终落地”的地方。

### 6.3 FrameIndex 伪操作数消解：把 `FrameIndexOperand` 变成真实 `sp + off`

当 `InstKind::TARGET`（已经是 AArch64 指令）但带 `use_fiops/fiop` 时：
- [if (inst && inst->use_fiops && inst->fiop)](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L229)

这说明该指令的某个操作数是“栈上对象的抽象引用”（FrameIndex），需要落成真实地址。

你们目前处理了两类：

1) 指令本身是 `LDR/STR`：直接把内存操作数改为 `base=sp, offset=off`
- 见 [stack_lowering.cpp#L245-L259](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L245-L259)

2) 指令是 `ADD`（用来 materialize 地址）：
- 理想情况是 `add dst, sp, #off`
- 但 AArch64 `add/sub imm` 立即数编码有约束，你们用 `fitsAddSubImm` 检查
- 如果 `off` 太大，先把 `off` 用 `MOVZ/MOVK` 装进 `x16/x17`，再用寄存器形式 `ADD`
- 见 [stack_lowering.cpp#L260-L292](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L260-L292)

最后还会把 `use_fiops` 关掉并释放 `fiop`：
- [inst->use_fiops = false; delete inst->fiop;](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L292-L295)

---

## 7. 第 4 步：Post-RA 指令合法化（解决 `x`/`w` 混用导致的汇编报错）

这一段的注释写得非常清楚：
- [Post-RA 指令合法化](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L303-L332)

核心背景：
- AArch64 同一个寄存器有 `wN`（32 位视图）和 `xN`（64 位视图）
- 汇编器不接受 “x + w 混用” 的写法（例如 `add x9, x9, w10`）

你们采用的保守修复策略是：
- 如果指令期望 64 位，但某个源操作数是 32 位：插入扩展指令把它变成 64 位
- 如果指令期望 32 位，但源操作数是 64 位：把它换成同 rId 的 `w` 视图

实现循环在：
- [for (auto& [bid, block] ... legalized)](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L333-L419)

具体“插入扩展”的地方：
- [createInstr2(Operator::SXTW, ...)](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L399)

注意：注释里提到 `uxtw`，但代码实际用的是 `SXTW`（符号扩展）。这不影响“合法化”的目的，但属于一个你可以顺手校对的点。

---

## 8. 第 5 步：修复超大偏移的 LDR/STR（把地址先算到临时寄存器）

AArch64 的 `LDR/STR [base, #imm]` 对 `imm` 范围/对齐也有限制。

你们在这里做了一个很实用的 fix-up：
- [Fix-up large offsets for LDR/STR](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L430)

思路：
- 如果发现 `mem->offset` 太大或不满足对齐要求：
  - 先用 `ADD tmpBase, mem->base, off` 计算出真实地址
  - 然后把访存改成 `[tmpBase, #0]`

最关键的工程细节：
- 不能固定用 `x9` 当临时基址，因为你们 spill-all RA 会大量占用 `x9-x13`（会导致值被覆盖）
- 所以这里专门选用 `x16/x17`（IP0/IP1）作为 StackLowering 的 temp

这段解释在注释里写得非常好：
- [IMPORTANT：不要用 x9，当用 x16/x17](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L462-L477)

---

## 9. 第 6 步：插入 Epilogue（在每个 RET 前拆栈帧、恢复寄存器）

Epilogue 就是“函数尾声”，作用是把 Prologue 做的事反过来做一遍。

实现位置：
- [Epilogue: insert before each RET](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L499-L527)

你们插入的尾声序列是：
1) 如果 `stackSize > 0`：
- `add sp, sp, #stackSize`（不够编码则先把 stackSize 装进 `x9`）
- 见 [stack_lowering.cpp#L505-L520](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L505-L520)

2) 弹出 `x29/x30` 并恢复 `sp`：
- `ldp x29, x30, [sp], #16`
- 见 [stack_lowering.cpp#L521](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L521)

---

## 10. 你“是否完成了其它伪指令的消解”？（结论清单）

就 StackLowering 这个 pass 来看，你已经完成了至少三类“伪东西”的消解：

1) **MOVE（伪指令）**：`InstKind::MOVE` → AArch64 `MOV/FMOV/MOVZ+MOVK...`
- 入口： [lowerMoveInst](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L62)

2) **LSLOT/SSLOT（伪指令）**：`FILoadInst/FIStoreInst` → `LDR/STR [sp,#off]`
- 入口： [LSLOT/SSLOT lowering](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L193-L223)

3) **FrameIndex（伪操作数）**：`FrameIndexOperand` → 真实 `sp + off`
- 入口： [use_fiops / fiop lowering](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L229-L295)

此外，你还做了两类“后处理合法化”（它们不是伪指令，但同样属于 lowering/修复的一部分）：
- `w/x` 混用修复： [Post-RA 合法化](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L303-L419)
- 超大偏移访存修复： [Fix-up large offsets](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L430-L497)

> 经验判断：如果你生成的最终 AArch64 汇编还能看到 `InstKind::MOVE/LSLOT/SSLOT/use_fiops` 之类的影子，那就说明某个 lowering 没跑到或没覆盖到。

---

## 11. 一条最短的“5 分钟读懂 StackLowering”路线

1) 看流水线调用： [aarch64_target.cpp#L71-L72](../backend/targets/aarch64/aarch64_target.cpp#L71-L72)
2) 看 Prologue/Epilogue：
- [Prologue](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L151-L176)
- [Epilogue](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L499-L527)
3) 看三类伪消解：
- [MOVE](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L62-L129)
- [LSLOT/SSLOT](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L193-L223)
- [FrameIndex](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L229-L295)
