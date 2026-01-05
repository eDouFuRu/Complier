# 寄存器分配（RA）是怎么实现的（零基础版，带可点击源码跳转）

> 本文面向“完全零基础 + 想顺着代码读懂 RA”的同学。
> 
> 跳转方式：请用 VS Code 的 **Markdown 预览**（`Ctrl+Shift+V`）点击链接打开源码。
> - 本项目文档只用相对路径链接（例如 `../backend/...`），一般不会触发安全提示，也不会打开新窗口。
> - 如果链接里的 `#Lxxx` 没有精确跳到行：先点链接把文件打开，然后按 `Ctrl+G` 输入行号即可。

---

## 1. 先用一句话理解：什么是“寄存器分配”

CPU 真正能直接参与运算的是 **物理寄存器**（例如 AArch64 的 `x0`、`x1`…）。

而编译器中间过程（MIR/IR）里为了方便，常常先用 **虚拟寄存器**（vreg）：
- 你可以把 vreg 理解成“无限多的临时变量槽位”。
- 但机器寄存器是有限的，所以最后必须把每个 vreg：
  - 要么映射到一个物理寄存器（最好）
  - 要么放进栈里（称为 **溢出 spill**），用到时从栈里读出来（**回填 reload**）

这一步把“无限多的 vreg”变成“有限的物理寄存器 + 栈内存”，就叫寄存器分配（Register Allocation, RA）。

---

## 2. 本项目里 RA 在哪一步发生？（先看流水线）

AArch64 后端流水线在这里串起来的：

- [backend/targets/aarch64/aarch64_target.cpp](../backend/targets/aarch64/aarch64_target.cpp#L37)
  - 设置适配器（让后端通用流程能读写目标指令）：[setTargetInstrAdapter](../backend/targets/aarch64/aarch64_target.cpp#L45)
  - Pre-RA：参数入栈/入寄存器的“搬运”发生在 [FrameLoweringPass](../backend/targets/aarch64/aarch64_target.cpp#L55)
  - RA：调用寄存器分配器入口 [ra.allocate(*backend, s_regInfo)](../backend/targets/aarch64/aarch64_target.cpp#L66)
  - Post-RA：把“伪指令/帧索引/栈槽访问”落成真实 AArch64 指令的 [StackLoweringPass](../backend/targets/aarch64/aarch64_target.cpp#L71)

你可以把它理解为：
1) 先把 IR 选指生成 MIR（里面有 vreg）
2) RA 把 vreg 的使用/定义改写成“物理寄存器 + 必要的栈回填/溢出”
3) StackLowering 再把“访问栈槽的伪指令”变成真正的 `ldr/str` 等

---

## 3. 先认清一个事实：你们当前的 RA 是“最小正确版：spill-all”

虽然文件名叫 `linear_scan`，也写了线性扫描的教学说明，但当前真正执行的是 **spill-all**：

- [backend/ra/linear_scan.cpp](../backend/ra/linear_scan.cpp#L97)
  - 逻辑非常直接：**每个 vreg 都分配一个 spill slot（栈槽）**；
  - 每条指令：
    - 所有 vreg 的 use：在指令前插入 `reload`（从栈槽读到一个固定的 scratch 物理寄存器），并把 use 替换成该 scratch
    - 所有 vreg 的 def：把 def 替换成 scratch，并在指令后插入 `spill`（把 scratch 写回栈槽）

这类实现优点是“非常稳、容易做到功能正确”；缺点是“性能会差”（几乎每条指令都在访存）。

如果你是第一次做后端实验：先把 spill-all 跑通是很合理的第一步。

---

## 4. spill-all 版本在代码里到底做了什么？（逐行读 `allocateFunction`）

### 4.1 为每个 vreg 准备一个栈槽（spill slot）

- spill slot 的映射表：
  - [spillSlotOf](../backend/ra/linear_scan.cpp#L107)

- `getSlot(vreg)`：没有就创建一个栈槽
  - [getSlot 定义](../backend/ra/linear_scan.cpp#L109)
  - 真正创建栈槽的地方是：
    - [func.frameInfo.createSpillSlot(...)](../backend/ra/linear_scan.cpp#L113)

这里的 `frameInfo` 就是“栈帧信息管理器”，负责记录：
- 这个函数的局部变量/溢出槽/出参区，各自在栈上的布局

对应的数据结构在：
- [backend/mir/m_frame_info.h](../backend/mir/m_frame_info.h#L9)
  - 创建 spill slot： [createSpillSlot](../backend/mir/m_frame_info.h#L53)
  - 计算所有对象在栈上的偏移： [calculateOffsets](../backend/mir/m_frame_info.h#L81)
  - 查询 spill slot 偏移： [getSpillSlotOffset](../backend/mir/m_frame_info.h#L67)

### 4.2 选一组“固定的临时物理寄存器”当 scratch

spill-all 要把 vreg 临时装进物理寄存器里做运算：这里选择了固定的 scratch 寄存器集合。

- [pickScratch](../backend/ra/linear_scan.cpp#L118)
  - 整数 scratch：`x9`~`x13`
  - 浮点 scratch：`v9`~`v13`

注意：这不是“真正的分配”，而是“每条指令临时借用一批寄存器”。

### 4.3 对每条指令：枚举 uses/defs，然后插入 reload/spill 并替换操作数

核心循环在：
- 遍历每个基本块、每条指令：[for (auto* inst : block->insts)](../backend/ra/linear_scan.cpp#L134)

步骤是：

1) 让 TargetInstrAdapter 枚举本指令的 use/def 寄存器
- [enumUses/enumDefs 调用](../backend/ra/linear_scan.cpp#L145)

2) 对每个 use，如果是 vreg：
- 先拿到一个 scratch（同一条指令内，同一个 vreg 总是映射到同一个 scratch）：[getScratchFor](../backend/ra/linear_scan.cpp#L147)
- 插入回填指令 `FILoadInst(phys, frameIndex)`：
  - [插入 FILoadInst](../backend/ra/linear_scan.cpp#L164)
- 把原来的 use 从 vreg 替换成 scratch：
  - [replaceUse](../backend/ra/linear_scan.cpp#L165)

3) 对每个 def，如果是 vreg：
- 直接把 def 替换成 scratch：
  - [replaceDef](../backend/ra/linear_scan.cpp#L173)

4) 原指令保持不变（但操作数已经被替换成物理寄存器）：
- [newInsts.push_back(inst)](../backend/ra/linear_scan.cpp#L178)

5) 对每个 def，再插入溢出写回 `FIStoreInst(phys, frameIndex)`：
- [插入 FIStoreInst](../backend/ra/linear_scan.cpp#L184)

### 4.4 这两个“栈槽访问伪指令”是什么？

在 RA 里插入的是：
- `FILoadInst`（kind = `LSLOT`）：从 frameIndex 对应的栈槽读到寄存器
- `FIStoreInst`（kind = `SSLOT`）：把寄存器写回 frameIndex 对应的栈槽

RA 之所以用“伪指令”，是因为此时还没决定最终的栈偏移、也不想直接写死成 AArch64 的 `LDR/STR`。

---

## 5. spill slot 最终怎么变成 `ldr/str [sp, #off]`？（看 StackLowering）

真正把 `LSLOT/SSLOT` 落成 AArch64 指令的是 StackLowering：

- [backend/targets/aarch64/passes/lowering/stack_lowering.cpp](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L1)

### 5.1 先计算栈帧里所有对象的偏移

函数开头就会：
- [stackSize = func->frameInfo.calculateOffsets()](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L139)

这一步会把 `MFrameInfo` 里记录的：
- Outgoing args 区
- LocalVar（alloca）
- SpillSlot（RA 创建的）

统一排布，并得到每个对象的 `offset`。

### 5.2 生成函数序言（Prologue）：建立栈帧

这里插入了典型的 AArch64 序言（保存 `x29/x30`，设置 `x29`，并调整 `sp`）：
- [Prologue 注释与插入点](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L152)

### 5.3 把 `LSLOT` 变成 `LDR`

当看到 `LSLOT`：
- [if (mi->kind == LSLOT)](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L193)
- 用 frameIndex 查出 spill slot 的真实偏移：
  - [getSpillSlotOffset(ld->frameIndex)](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L201)
- 生成真正的 `LDR dest, [sp, #off]`：
  - [createInstr2(LDR, ..., MemOperand(sp, off))](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L203)

### 5.4 把 `SSLOT` 变成 `STR`

同理当看到 `SSLOT`：
- [if (mi->kind == SSLOT)](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L209)
- [getSpillSlotOffset(st->frameIndex)](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L217)
- 生成 `STR src, [sp, #off]`：
  - [createInstr2(STR, ..., MemOperand(sp, off))](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L219)

### 5.5 生成函数尾声（Epilogue）：在 RET 前恢复 sp、弹出 x29/x30

StackLowering 会在每个 `RET` 前插入尾声：
- [Epilogue: insert before each RET](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L499)
- 恢复 `sp`（ADD）：[ADD sp, sp, stackSize](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L511)
- 弹出 `x29/x30`（LDP）：[LDP x29, x30, [sp], #16](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L521)

---

## 6. 访问栈中变量：用 `sp` 还是 `fp(x29)`？`sp/fp` 是什么？

这一节专门回答两个最常见的问题：
1) `sp` / `fp` 各自是什么？
2) 访问“栈里”的东西，到底用 `sp` 还是用 `fp(x29)` 做基址？

### 6.1 `sp`（Stack Pointer）是什么？

`sp` 是 **栈指针**，永远指向“当前栈顶”。

在 AArch64 里，栈一般“向低地址增长”：
- 分配栈空间：`sub sp, sp, #N`（`sp` 变小，栈变“深”）
- 释放栈空间：`add sp, sp, #N`（`sp` 变大，栈变“浅”）

你们的 StackLowering 里就是这么做的：
- Prologue 里 `sub sp, sp, #stackSize`：见 [stack_lowering.cpp#L152-L176](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L152-L176)
- Epilogue 里 `add sp, sp, #stackSize`：见 [stack_lowering.cpp#L499-L521](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L499-L521)

### 6.2 `fp`（Frame Pointer）是什么？为什么叫 `fp(x29)`？

`fp` 是 **帧指针**（frame pointer），它的作用是给“当前函数栈帧”提供一个 **相对稳定的参考点**。

在 AArch64 的常见约定里，`x29` 被用作 `fp`，所以常写作 `fp(x29)`。

你们的 Prologue 做了两步关键操作：
1) `stp x29, x30, [sp, #-16]!`：把旧的 `x29/x30` 压栈保存
2) `mov x29, sp`：让 `x29` 指向“保存了 x29/x30 的那一格”，作为本函数的帧基准点

对应代码见 [stack_lowering.cpp#L152-L176](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L152-L176)。

### 6.3 在你们实现中：局部变量/溢出槽用 `sp`，栈上传参用 `fp(x29)`

结论先说清楚：
- **局部变量（alloca）和 RA 的 spill slot**：最终访问形式是 `[...] = [sp + off]`
- **超过参数寄存器数量、需要从栈上传入的参数**：访问形式是 `[...] = [x29 + (16 + idx*8)]`

为什么会这样？看你们两段代码就很直观：

**(1) spill slot（RA 溢出槽）最终一定走 `[sp, #off]`**

RA 插入的 `FILoadInst/FIStoreInst`（也就是 `LSLOT/SSLOT`）在 StackLowering 被降成：
- `LDR dst, [sp, #off]`
- `STR src, [sp, #off]`

位置在 [stack_lowering.cpp#L193-L223](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L193-L223)。

**(2) 栈上传参用 `[x29, #16 + stackIdx*8]`**

FrameLowering 负责把“进入函数时的参数”搬运到 vreg。

当参数数量超过 `x0-x7 / v0-v7` 的寄存器传参上限时，就从栈上读；你们的实现使用：
- `LDR p, [x29, #16 + stackIdx*8]`

位置在 [frame_lowering.cpp#L35-L77](../backend/targets/aarch64/passes/lowering/frame_lowering.cpp#L35-L77)。

### 6.4 用一张图理解：`x29` 和 `sp` 各指向哪一段

结合你们的 Prologue：

```text
高地址
  ... 调用者的栈帧 ...
  [x29 + 16 + 0*8]  第 1 个“栈上传入参数”（超过 x0-x7 的部分）
  [x29 + 16 + 1*8]  第 2 个“栈上传入参数”
  ...
  [x29 + 16]        栈上传参区起点（你们 FrameLowering 的基址）
  [x29 + 8]         保存的 x30 (lr)
  [x29 + 0]         保存的 x29 (旧 fp)
  x29 -> 这里（mov x29, sp 之后）

  ↓  sub sp, sp, #stackSize 之后，在下面开辟局部/溢出空间

  [sp + off]        局部变量 / spill slot（你们 frameInfo 计算的 offset）
  sp  -> 栈顶（当前函数的局部/溢出区基址）
低地址
```

所以：
- `x29` 更像“固定锚点”：用来稳定地找**栈上传参**
- `sp` 更像“局部工作区起点”：用来找**局部变量/spill slot**

---

## 7. 为什么 RA 需要 TargetInstrAdapter？（目标无关的 use/def 枚举与替换）

“寄存器分配”这件事本质上需要回答：
- 这条指令读了哪些寄存器（use）？写了哪些寄存器（def）？
- 我能不能把某个寄存器操作数从 A 换成 B？

但不同 ISA 指令格式不同，所以通过 `TargetInstrAdapter` 抽象出去：

- 接口定义在：
  - [backend/target/target_instr_adapter.h](../backend/target/target_instr_adapter.h#L1)
  - 关键接口：
    - [enumUses](../backend/target/target_instr_adapter.h#L52)
    - [enumDefs](../backend/target/target_instr_adapter.h#L57)
    - [replaceUse](../backend/target/target_instr_adapter.h#L63)
    - [replaceDef](../backend/target/target_instr_adapter.h#L68)

AArch64 的具体实现是：
- [backend/targets/aarch64/aarch64_instr_adapter.cpp](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L1)
  - 判断 call： [InstrAdapter::isCall](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L41)
  - 枚举 use： [InstrAdapter::enumUses](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L86)
    - 其中对 `LSLOT/SSLOT` 的 use/隐式使用也做了处理：
      - [LSLOT case](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L107)
      - [SSLOT case](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L113)
  - 枚举 def： [InstrAdapter::enumDefs](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L183)
    - 对 `BL` 的 clobber（caller-saved）做了保守处理：见 [BL case](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L221)
  - 替换 use/def：
    - [replaceUse](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L257)
    - [replaceDef](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L289)

另外这个适配器也提供了“插入 reload/spill”的通用接口：
- [insertReloadBefore](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L334)
- [insertSpillAfter](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L341)

你们当前的 spill-all 直接 new 了 `FILoadInst/FIStoreInst`，没有走这两个接口，但原理等价。

---

## 8. `TargetRegInfo` 在这里起什么作用？（调用约定/保留寄存器等）

`TargetRegInfo` 描述“这台机器有哪些寄存器可用、哪些要保留、哪些是 callee-saved”——这是做真正 RA 时一定需要的信息。

AArch64 的实现：
- [backend/targets/aarch64/aarch64_reg_info.h](../backend/targets/aarch64/aarch64_reg_info.h#L1)
  - callee-saved：见 [x19-x30, v8-v15](../backend/targets/aarch64/aarch64_reg_info.h#L19)
  - reserved：见 [sp/xzr/x29/x30](../backend/targets/aarch64/aarch64_reg_info.h#L26)
  - allocatable 整数寄存器：见 [x0-x28](../backend/targets/aarch64/aarch64_reg_info.h#L32)

在真正线性扫描/图着色里，这些集合会直接影响“能分配哪些物理寄存器、遇到 call 怎么处理”。

但在你们当前 spill-all 版本里，`TargetRegInfo& regInfo` 参数几乎没有被用到（因为固定选了 scratch）。

---

## 9. 如果你想把 spill-all 升级成“真正线性扫描”，应该从哪里动手？（读代码路线）

你们在 [backend/ra/linear_scan.cpp](../backend/ra/linear_scan.cpp#L18) 顶部已经写了完整线性扫描的“理想流程”。

如果要实现它，建议按这个顺序推进：
1) **先把“指令线性化 + 活跃区间”做出来**（只统计 vreg，不做分配也行）
2) 用 `TargetInstrAdapter` 的 `enumUses/enumDefs` 得到每条指令对寄存器的读写
3) 根据区间与 call 点重叠情况（可用 `isCall` 判断）决定是否偏好 callee-saved
4) 真正维护 `active` 集合，给区间分配物理寄存器；没得分配再 spill
5) spill/reload 插入可以继续用 `FILoadInst/FIStoreInst`（让 StackLowering 帮你落成 `ldr/str`）

这样做的最大好处是：你不需要自己处理“不同 AArch64 指令怎么编码内存操作”，只要保证 `frameIndex` 正确，最终都会在 StackLowering 里变成正确的指令。

---

## 10. 一条最短的“读懂 RA”路线（5 分钟起步）

1) 从流水线入口把全流程过一遍：
   - [aarch64_target.cpp#L45-L75](../backend/targets/aarch64/aarch64_target.cpp#L45-L75)
2) 看 spill-all 的核心：
   - [linear_scan.cpp#L97-L189](../backend/ra/linear_scan.cpp#L97-L189)
3) 看 spill slot 的创建/偏移计算：
   - [m_frame_info.h#L53-L99](../backend/mir/m_frame_info.h#L53-L99)
4) 看 `LSLOT/SSLOT` 如何落成 `ldr/str`：
   - [stack_lowering.cpp#L139-L223](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L139-L223)
5) 看 `TargetInstrAdapter` 如何枚举/替换：
   - [target_instr_adapter.h#L52-L70](../backend/target/target_instr_adapter.h#L52-L70)
   - [aarch64_instr_adapter.cpp#L86-L312](../backend/targets/aarch64/aarch64_instr_adapter.cpp#L86-L312)
