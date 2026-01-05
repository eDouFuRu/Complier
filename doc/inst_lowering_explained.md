# 逐条指令转换（IR → AArch64）零基础讲解（带代码跳转）

这份文档用“**逐条 IR 指令翻译**”的视角，讲清楚：你的中端 IR（`ME::*Inst`）是如何被后端翻译成 AArch64 的机器指令（`BE::AArch64::Instr`），以及为什么会分成多步（IRIsel / FrameLowering / RA / StackLowering / Codegen）。

## 0. 点击跳转的说明（尽量不弹安全提示、不新开窗口）

- 本文所有链接**优先使用相对路径**（例如 `../backend/...`）：
  - 一般不会触发“外部链接安全提示”。
  - 默认在**当前 VS Code 窗口**打开文件。
- 我在部分链接末尾加了 `#Lxxx`（行号片段）。
  - 如果你的 VS Code 版本支持，它会直接定位到那一行附近。
  - 如果你点击后只打开了文件但没跳行：按 `Ctrl+G` 输入行号即可（仍然不会弹外部安全提示）。

> 关键原则：**想做到“一键跳到行号”且完全不提示**，最稳妥的方法就是“相对路径打开文件 + Ctrl+G 跳行”。

---

## 1. 总体流水线：为什么不是“一步到汇编”

AArch64 后端流水线在这里：

- 入口：AArch64Target 跑 pipeline
  - [../backend/targets/aarch64/aarch64_target.cpp#L41](../backend/targets/aarch64/aarch64_target.cpp#L41)

它的大致顺序是：

1) **IR-lowering（逐条指令翻译）**：把中端 IR 指令翻译成“目标相关”的 MIR 指令序列
- 代码：IRIsel
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp)

2) **Pre-RA（寄存器分配前）**：补齐函数形参进入 vreg 的搬运等
- 代码：FrameLoweringPass
  - [../backend/targets/aarch64/passes/lowering/frame_lowering.cpp#L19](../backend/targets/aarch64/passes/lowering/frame_lowering.cpp#L19)

3) **RA（寄存器分配）**：把 vreg 分配成物理寄存器（x0-x30 / v0-v31 等）
- 代码：LinearScanRA（这里不展开）

4) **Post-RA（寄存器分配后）**：
- 插入函数序言/尾声（prologue/epilogue）
- 把“FrameIndex / 伪访存”真正落到 `[sp, #offset]`
- 代码：StackLoweringPass
  - [../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L132](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L132)

5) **Codegen（打印汇编）**：把 MIR 指令打印成 `.s` 文本
- 代码：Codegen::emitInstruction
  - [../backend/targets/aarch64/aarch64_codegen.cpp#L94](../backend/targets/aarch64/aarch64_codegen.cpp#L94)

---

## 2. IRIsel：逐条 IR 指令是怎么被“访问并翻译”的

IRIsel 用的是“Visitor / apply”模式：

- 从 module 开始，把全局变量、函数逐个处理
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L186](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L186)
- 每个函数里先建好所有基本块，再按基本块顺序遍历指令
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L231](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L231)
- 每条 IR 指令都会落到一个 `IRIsel::visit(ME::XXXInst&)`
  - 例如 load/store/branch/call/ret 等（后面逐条展开）

为了让你看代码更轻松，先记住 IRIsel 的三个“小工具函数”，它们贯穿所有指令翻译：

### 2.1 IR 虚拟寄存器 → 后端虚拟寄存器（vreg）

- `getOrCreateVReg(irRegId, dt)`：给 IR 的 `%t123` 分配一个后端 vreg（并缓存）
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L41](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L41)

直觉理解：
- IR 的 `%t1/%t2/...` 只是“编号”。
- 后端要一个能做寄存器分配的对象（`BE::Register`），所以创建 vreg。

### 2.2 把立即数/全局地址“物化”成寄存器

- `emitLoadImmInt`：把整数常量拆成 `MOVZ/MOVK` 序列装到寄存器
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L50](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L50)
- `emitLoadImmF32`：把浮点常量按 bit pattern 装到寄存器再 `FMOV`
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L83](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L83)
- `getValueReg(op, dt)`：把“任意 IR 操作数”（寄存器/立即数/全局符号/alloca 指针）变成“可用于运算的寄存器”
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L146](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L146)

你可以把 `getValueReg` 理解为：
> “不管你传进来是什么，我最后都给你一个寄存器能用”。

### 2.3 alloca 指针的特殊之处：它其实是一个“栈上地址”

- `materializeStackAddress(allocaPtrRegId)`：生成 `ADD dst, sp, #fi` 这样的“地址生成伪指令”，等 StackLowering 再把 `#fi` 变成真正的偏移
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L135](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L135)

它为什么是“伪”的？因为这时栈帧大小、局部变量偏移还没最终确定。

---

## 3. 访存指令（图片重点）：load/store 的三种情况

图片里把访存分成：
1) 访问全局变量/常量
2) 访问栈上的临时变量（alloca）
3) 访问数组元素（地址已算好）

你的实现里刚好也按“指针来源”分支：

### 3.1 load 全局变量：先拿地址，再 ldr

对应代码：
- IRIsel::visit(LoadInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L306](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L306)

关键路径：
- 如果 `inst.ptr` 是 `ME::GlobalOperand`：
  1) `LA addr, symbol`（伪指令：加载符号地址）
  2) `LDR dst, [addr, #0]`

注意：你可能在教材里看到 AArch64 常用的 `adrp + add + ldr`。
这里后端用了更“汇编器友好”的写法：
- `LA` 在打印时会变成 `ldr xN, =symbol`（由汇编器/链接器处理常量池/重定位）
- 代码打印处：Codegen 对 `Operator::LA` 的特殊处理
  - [../backend/targets/aarch64/aarch64_codegen.cpp#L110](../backend/targets/aarch64/aarch64_codegen.cpp#L110)

### 3.2 load 栈上临时变量（alloca）：生成带 FrameIndex 的 LDR

对应代码：
- IRIsel::visit(AllocaInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L291](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L291)
- IRIsel::visit(LoadInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L306](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L306)

核心思路：
- alloca 本身**不产生运行时代码**，只是在 `frameInfo` 里登记“我要一块栈空间”。
- 后续遇到 `load ptr` 时，如果 ptr 来自 alloca：
  - 生成 `LDR dst, [sp, #0]`，但同时把 `fiop` 标记成 `FrameIndexOperand(allocaRegId)`。
  - 这个 `#0` 只是占位，真正 offset 等 StackLowering 再填。

### 3.3 store：与 load 完全对称

对应代码：
- IRIsel::visit(StoreInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L341](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L341)

它做的事就是：
- 先用 `getValueReg(inst.val, dt)` 把被存的值变成寄存器
- 再根据 `inst.ptr` 是全局 / alloca / 普通指针选择：
  - 全局：`LA + STR [addr]`
  - alloca：`STR` + FrameIndex
  - 普通指针：`STR [addr]`

---

## 4. 数组元素访问：GEP（地址计算） + load/store（真正访存）

在 IR 里，“访问数组元素”往往拆成两步：
1) `getelementptr`（GEP）算出元素地址
2) `load/store` 用这个地址做访存

对应代码：
- IRIsel::visit(GEPInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L709](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L709)

它的核心流程是：
- 先拿到 base 指针（可能是全局数组符号、也可能是 alloca/形参指针）
- 把多维索引线性化成“元素个数偏移”，再乘元素大小变成“字节偏移”
- 最后 `ADD dst, base, byteOff`

随后在 `LoadInst/StoreInst` 的“普通指针分支”里：
- `addr = getOrCreateVReg(p->regNum, I64)`
- `LDR/STR [addr]`

---

## 5. 二元运算指令：ArithmeticInst（图片重点）

对应代码：
- IRIsel::visit(ArithmeticInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L373](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L373)

### 5.1 浮点运算

- `FADD/FSUB/FMUL/FDIV` 直接翻译成 AArch64 的 `fadd/fsub/fmul/fdiv`（内部操作符名是 `Operator::FADD` 等）
- 两个操作数都用 `getValueReg` 取到寄存器

### 5.2 整数运算

- ADD/SUB/MUL/DIV（有符号除法）等直接翻译
- 特殊：`MOD`（取模）会展开成三条：
  1) `q = SDIV lhs, rhs`
  2) `t = MUL q, rhs`
  3) `dst = SUB lhs, t`
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L409](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L409)

### 5.3 立即数限制（为什么很多时候要先把立即数装进寄存器）

教材强调“二元运算的两个源操作数都可能是立即数，但机器指令不一定允许”。
你的实现里采取了“保守但正确”的方式：
- `getValueReg` 遇到立即数，会用 `emitLoadImmInt/emitLoadImmF32` 先装到临时 vreg
- 只有移位（SHL/ASHR/LSHR）时，如果 rhs 是立即数，才直接用 `ImmeOperand`
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L428](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L428)

---

## 6. 比较 + 条件分支：Icmp/Fcmp + BrCond（图片重点）

图片里讲：`BrCond` 往往依赖前面的 `Cmp`。
你的后端做法是：
- `IcmpInst/FcmpInst` 生成 `CMP/FCMP + CSET`，把比较结果“变成一个 i1/i32 的寄存器值”。
- `BrCondInst` 则把 `cond != 0` 当条件：`cmp cond, 0; bne true; b false`。

### 6.1 IcmpInst：CMP + CSET

对应代码：
- IRIsel::visit(IcmpInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L463](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L463)

注意一个细节：
- `cmp wzr, #0` 在 GNU as 里会被拒绝，所以遇到 `rhs==0` 时用寄存器形式 `cmp lhs, wzr/xzr`
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L476](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L476)

`CSET` 的 cond code 映射见：
- `mapIcmpToCset`
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L448](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L448)

### 6.2 FcmpInst：FCMP + CSET

对应代码：
- IRIsel::visit(FcmpInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L505](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L505)

### 6.3 BrUncondInst：无条件跳转

对应代码：
- IRIsel::visit(BrUncondInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L521](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L521)

直接生成：
- `B label`

### 6.4 BrCondInst：条件跳转

对应代码：
- IRIsel::visit(BrCondInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L529](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L529)

生成序列（和你截图讲解一致）：
1) `CMP cond, 0`
2) `BNE true`
3) `B false`

---

## 7. RetInst：返回值 + RET（图片重点）

对应代码：
- IRIsel::visit(RetInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L685](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L685)

逻辑：
- 有返回值时，把返回值搬到约定的返回寄存器：
  - 整数/指针：x0/w0
  - 浮点：v0（在实现里用 `Register(0, dt, false)`）
- 然后插入 `RET`（注意：此时还没插入真正的 epilogue）

真正的“恢复 sp/fp/lr”在 StackLowering 里做：
- 找到每个 `RET`，在前面插入 epilogue
  - [../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L499](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L499)

---

## 8. CallInst：传参 + 调用 + 取回返回值（图片重点）

对应代码：
- IRIsel::visit(CallInst)
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L542](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L542)

### 8.1 参数传递规则（你可以当作“搬运”问题）

- 整数/指针参数：优先放 x0-x7（超过的放栈）
- 浮点参数：优先放 v0-v7（超过的放栈）

实现步骤：
1) 统计超过寄存器数量的参数个数，决定“额外出栈参数区”大小
  - `setParamAreaSize(extraStack * 8)`
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L610](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L610)

2) 逐个参数：
- 能放寄存器的：`MOV` 或 `FMOV` 搬过去
- 放不下的：`STR` 到 `[sp, #stackOff]`
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L618](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L618)

3) 发起调用：
- `BL funcName`
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L661](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L661)

4) 如果有返回值：从 x0/v0 搬回目标 vreg
  - [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L664](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L664)

### 8.2 LLVM intrinsic（memset/memcpy/memmove）的特殊处理

为避免链接时报 `undefined reference to llvm.memset...`，后端把它们映射到 libc 的 `memset/memcpy/memmove`：
- [../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L558](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L558)

---

## 9. 函数序言/尾声（图片重点）：为什么要在 StackLowering 才插入

你截图里讲的：
- 函数开头保存 fp/lr，建立新栈帧，分配栈空间
- 函数返回前恢复 fp/lr，回收栈空间

在这份后端里，它们在 **StackLoweringPass** 里完成：

### 9.1 Prologue（函数开头）

- 插入位置：entry block 最开头
- 代码：
  - [../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L151](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L151)

生成：
1) `stp x29, x30, [sp, #-16]!`
2) `mov x29, sp`
3) `sub sp, sp, #stackSize`（stackSize 太大就先装到寄存器再 sub）

### 9.2 Epilogue（函数返回前）

- 插入位置：每个 `RET` 前
- 代码：
  - [../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L499](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L499)

关键指令包括：
- `add sp, sp, #stackSize`
- `ldp x29, x30, [sp], #16`
- 然后才 `ret`

---

## 10. 栈上变量/临时寄存器到底怎么落到 `[sp, #off]`：FrameIndex 的落地

IRIsel 阶段对 alloca 相关的 load/store 只做了“挂一个 FrameIndex 标记”。
真正把它变成具体偏移，是在 StackLowering 里：

- 处理 `FILoadInst/FIStoreInst`（spill slot）
  - [../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L189](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L189)
- 处理 `use_fiops + fiop` 的目标指令（包括 alloca 产生的 LDR/STR/ADD）
  - [../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L217](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L217)

直觉理解：
- IRIsel 说：“这是第 N 个 alloca 的地址/访存。”
- StackLowering 说：“我现在知道 N 对应的栈偏移是多少了，替换进去。”

---

## 11. 你最后看到的汇编是怎么打印出来的

- Codegen 会遍历所有 block 的 `insts`，逐条 `emitInstruction`
  - [../backend/targets/aarch64/aarch64_codegen.cpp#L94](../backend/targets/aarch64/aarch64_codegen.cpp#L94)

里面有几处和你截图强相关：
- `LA` 打印成 `ldr reg, =symbol`
  - [../backend/targets/aarch64/aarch64_codegen.cpp#L110](../backend/targets/aarch64/aarch64_codegen.cpp#L110)
- `CMP` / `CSET` 的输出格式、cond code 映射
  - [../backend/targets/aarch64/aarch64_codegen.cpp#L167](../backend/targets/aarch64/aarch64_codegen.cpp#L167)

---

## 12. 建议你从哪几段开始读（最少路径）

如果你完全零基础，建议按这个顺序点开：

1) 总入口（知道流水线怎么串起来）
- [../backend/targets/aarch64/aarch64_target.cpp#L41](../backend/targets/aarch64/aarch64_target.cpp#L41)

2) 先看三类“最像教材”的指令：load/store/branch/ret/call
- load/store/alloca：[../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L291](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L291)
- icmp/brcond：[../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L463](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L463)
- call：[../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L542](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L542)
- ret：[../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L685](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L685)

3) 再看 StackLowering（理解为什么 offset 要等到最后才知道）
- [../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L132](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L132)

4) 最后看 Codegen（把 Operator 打印成真实汇编字符串）
- [../backend/targets/aarch64/aarch64_codegen.cpp#L94](../backend/targets/aarch64/aarch64_codegen.cpp#L94)
