# AArch64 后端实现与修复记录（本次对话版）

本文档总结了本次聊天过程中，为 AArch64（armv8）后端跑通 Basic/Advanced（按用户要求仅跑 O1）所涉及的关键实现与修复点，并提供可点击跳转的源码定位链接。

> 结果快照（对话截止时）：
> - Basic（arm, O1）：100/100
> - Advanced（arm, O1）：94/100（按“≥90 即停止修改”要求停止继续修复）

提示：本文所有跳转统一使用“相对路径链接”（例如 `../backend/...`），通常不会触发安全提示，也不会打开新的窗口。

---

## 1. 后端流水线（Pass 顺序）

AArch64 后端的主流水线在这里定义：

- 文件位置： [backend/targets/aarch64/aarch64_target.cpp](../backend/targets/aarch64/aarch64_target.cpp)
  - 关键范围：L41-L77
  - 定位（L41）：[backend/targets/aarch64/aarch64_target.cpp#L41](../backend/targets/aarch64/aarch64_target.cpp#L41)

顺序概览：

1) IR lowering 指令选择：`IRIsel`（逐条 IR lowering，不走 SelectionDAG）
2) Pre-RA：`FrameLowering`、`PhiElimination`
3) RA：`LinearScanRA`（当前采用“最小正确实现：spill-all”版本）
4) Post-RA：`StackLowering`（FrameIndex、伪指令 lowering + 汇编合法化）
5) `Codegen` 输出汇编

---

## 2. IR lowering（逐条 lowering）关键修复：IRIsel

实现文件：

- [backend/targets/aarch64/isel/aarch64_ir_isel.cpp](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp)

### 2.1 避免 GNU as 不接受的 `cmp wzr, #0`

问题：GNU as 会拒绝某些写法（例如 `cmp wzr, #0`），导致 Advanced/Basic 出现汇编错误。

修复：当比较对象为 0 时，改用“寄存器形式”的 `cmp reg, wzr/xzr`。

- `IRIsel::visit(ME::IcmpInst&)`：见 [backend/targets/aarch64/isel/aarch64_ir_isel.cpp#463](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp)（L463-L489）
- `IRIsel::visit(ME::BrCondInst&)`：见 [backend/targets/aarch64/isel/aarch64_ir_isel.cpp](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp)（L529-L540）
  - 定位：
    - IcmpInst（L463）：[backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L463](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L463)
    - BrCondInst（L529）：[backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L529](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L529)

### 2.2 处理 `llvm.memset/memcpy/memmove`：避免链接错误

背景：中端在数组初始化等场景会发出 `llvm.memset.*`（以及 `memcpy/memmove`）这类 intrinsic。

- intrinsic 的声明/生成来源（中端）：
  - 文件位置： [middleend/visitor/codegen/ast_codegen.cpp](../middleend/visitor/codegen/ast_codegen.cpp)
  - 声明范围：L109-L112
  - 发出调用范围：L555-L567
  - 定位：
    - 声明（L109）：[middleend/visitor/codegen/ast_codegen.cpp#L109](../middleend/visitor/codegen/ast_codegen.cpp#L109)
    - 发出调用（L555）：[middleend/visitor/codegen/ast_codegen.cpp#L555](../middleend/visitor/codegen/ast_codegen.cpp#L555)

问题：我们的路径是“自写后端生成 AArch64 汇编 → gcc/ld 链接”，链接器并不知道 `llvm.memset.*` 符号，会直接报 `undefined reference`。

修复：在后端把这些 intrinsic 名称映射成标准 libc 符号（`memset/memcpy/memmove`）并 `bl` 调用。

- `IRIsel::visit(ME::CallInst&)`：见 [backend/targets/aarch64/isel/aarch64_ir_isel.cpp](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp)（L542-L593）
  - 定位（L542）：[backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L542](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L542)

### 2.3 GEP（数组地址计算）语义修正：Advanced 大幅提升的关键

问题：Advanced 中多维数组、数组形参（例如 `int a[][20]`）等场景会大量依赖 GEP。此前 GEP 线性化步长计算不符合 LLVM 风格语义，导致大量 WA/RE/TLE。

修复：按注释中的规则实现“第 0 个索引步长为 `prod(dims)`（整个数组对象大小）”，后续索引按维度递减步长。

- `IRIsel::visit(ME::GEPInst&)`：见 [backend/targets/aarch64/isel/aarch64_ir_isel.cpp](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp)（L709-L814）
  - 定位（L709）：[backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L709](../backend/targets/aarch64/isel/aarch64_ir_isel.cpp#L709)

---

## 3. Post-RA：StackLowering（FrameIndex、合法化、大偏移访存）

实现文件：

- [backend/targets/aarch64/passes/lowering/stack_lowering.cpp](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp)

### 3.1 ADD/SUB immediate 编码限制：修复 “immediate out of range”

问题：AArch64 的 `add/sub (immediate)` 立即数只支持 12-bit（可选 LSL#12）。像 `16368` 这种值无法直接编码，导致汇编报错。

修复：新增 `fitsAddSubImm` 判断；不可编码时把 offset materialize 到临时寄存器，再用寄存器形式 `ADD`。

- `fitsAddSubImm`：见 [backend/targets/aarch64/passes/lowering/stack_lowering.cpp](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp)（L48-L60）
- FrameIndex -> `add dst, sp, #off`：见 [backend/targets/aarch64/passes/lowering/stack_lowering.cpp](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp)（L257-L290）
  - 定位：
    - fitsAddSubImm（L48）：[backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L48](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L48)
    - FrameIndex ADD（L257）：[backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L257](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L257)

### 3.2 Post-RA w/x 混用合法化（插入扩展 / 替换视图）

问题：spill-all RA 会让大量值落到固定 scratch 物理寄存器；同时类型宽度传播不完美，会出现 w/x 视图混用，GNU as 会拒绝例如 `add x9, x9, w10` 这类写法。

修复：在 Post-RA 扫描常见整数 ALU/CMP 指令：

- 需要 64-bit 语义时：遇到 32-bit 源操作数，插入 `sxtw` 扩展到 64-bit 临时寄存器
- 需要 32-bit 语义时：遇到 64-bit 源操作数，替换为同 rId 的 w 视图

- Post-RA 合法化主逻辑：见 [backend/targets/aarch64/passes/lowering/stack_lowering.cpp](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp)（L302-L428）
  - 定位（L302）：[backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L302](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L302)

### 3.3 大偏移 LDR/STR：地址 materialize 且避免覆盖 store 源寄存器

问题：当 `ldr/str` 的 offset 超出编码范围，需要先计算地址到临时基址寄存器再访问；但如果错误地固定用 x9 作为临时寄存器，会在 `str w9, [sp, #large_off]` 这类场景把“要 store 的值”覆盖成“地址”，造成 WA/TLE。

修复：约定使用 x16/x17（IP0/IP1）作为 StackLowering 专用 temp，避免与 RA 常用 scratch（x9-x13）冲突，同时规避覆盖 store 源寄存器。

- 大偏移 fix-up：见 [backend/targets/aarch64/passes/lowering/stack_lowering.cpp](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp)（L430-L497）
  - 定位（L430）：[backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L430](../backend/targets/aarch64/passes/lowering/stack_lowering.cpp#L430)

---

## 4. AArch64 指令与 move 策略：i32 -> i64 使用 `SXTW`

实现文件：

- [backend/targets/aarch64/aarch64_defs.h](../backend/targets/aarch64/aarch64_defs.h)

问题：SysY 的 `int` 是有符号 32 位。某些场景需要把 i32 值放进 64 位寄存器参与地址/算术运算，如果错误用 `uxtw` 做零扩展，会把负数扩成极大的正数，触发越界/WA/崩溃。

修复：新增 `Operator::SXTW` 并在 `createMove` 的 i32->i64 路径选择 `sxtw`。

- `SXTW` 指令枚举：见 [backend/targets/aarch64/aarch64_defs.h](../backend/targets/aarch64/aarch64_defs.h)（L29-L74）
- `createMove` i32->i64 分支：见 [backend/targets/aarch64/aarch64_defs.h](../backend/targets/aarch64/aarch64_defs.h)（L242-L272）
  - 定位：
    - SXTW 枚举（L29）：[backend/targets/aarch64/aarch64_defs.h#L29](../backend/targets/aarch64/aarch64_defs.h#L29)
    - createMove（L242）：[backend/targets/aarch64/aarch64_defs.h#L242](../backend/targets/aarch64/aarch64_defs.h#L242)

---

## 5. RA：回到稳定的“spill-all”以保证正确性

实现文件：

- [backend/ra/linear_scan.cpp](../backend/ra/linear_scan.cpp)

说明：对话中曾尝试更激进的“块内缓存式”以减少访存降低 TLE，但引入大量回归（RE/WA/TLE）。最终按“先正确再优化”的策略回退到最小正确实现：

- 每个 vreg 一个 spill slot
- 每条指令 use 前插入 `FILoad` reload 到固定 scratch
- 每条指令 def 后插入 `FIStore` spill 回栈槽

- `LinearScanRA::allocateFunction` spill-all 主逻辑：见 [backend/ra/linear_scan.cpp](../backend/ra/linear_scan.cpp)（L97-L190）
  - 定位（L97）：[backend/ra/linear_scan.cpp#L97](../backend/ra/linear_scan.cpp#L97)

---

## 6. 复现与验证（对话要求：只跑 O1）

常用命令（示例）：

- 仅跑 arm O1 Basic：`python3 test.py --stage arm --opt 1 --group Basic`
- 仅跑 arm O1 Advanced：`python3 test.py --stage arm --opt 1 --group Advanced`

构建：`make`
