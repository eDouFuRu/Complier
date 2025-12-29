# 函数内联优化（Inline）实现说明

> 目标：把 `call @callee(args...)` 直接替换为被调函数（callee）的 IR 代码，从而：
> - 消除函数调用开销
> - 暴露更多跨函数优化机会（CSE/SCCP/LICM/ADCE 等）
> - 让后续优化更容易命中（例如常量实参传播到 callee 内部）
>
> 本实现是“保守但稳定”的内联：只内联**单基本块**且足够小的函数，避免复杂 CFG 克隆带来的角落问题。

---

## 读前 3 分钟：零基础理解“函数内联”到底在干嘛

如果你对函数内联完全不了解，可以先把它理解成：

> 把“调用函数”这一句 `call`，改写成“把被调函数的函数体代码复制（克隆）一份，直接贴到调用点”，并把参数/返回值接好。

### 1) 在 IR 里，一次函数调用通常长什么样？

在本项目的 IR 中，调用点一般是一条 `CALL` 指令（对应 `CallInst`），可以粗略理解为：

- `call @foo(%a, %b, 123)`：
  - `@foo` 是要调用的函数名
  - `(%a, %b, 123)` 是实参列表（参数）
  - 如果 `foo` 有返回值：`%r = call @foo(...)`，那 `%r` 是“接收返回值的寄存器”
  - 如果 `foo` 返回 `void`：就没有 `%r =` 这一部分

### 2) 为什么“复制粘贴函数体”不是一句话就完了？

因为编译器里的 IR 不是源代码字符串，而是结构化的“基本块 + SSA 寄存器”。内联要保证：

- **语义不变**：内联后程序算出来的结果要和调用前一致
- **SSA 不冲突**：被调函数里原本的寄存器编号，不能和调用者已有的寄存器编号撞车
- **控制流正确**：被调函数的 `ret` 不能真的“从调用者函数返回”，而是要“跳回 call 之后继续执行”
- **phi/前驱要对**：如果你拆块或改了边，后继块的 `phi` 的 incoming label 也得同步更新

所以你会在实现里看到：参数映射、寄存器映射、拆块、ret 改 br、插 phi、替换 uses、invalidate 分析缓存等操作。

### 3) Operand 是什么？phi（φ）是什么？

这两个概念是你看懂“内联为什么要做一堆映射/替换”的关键。

#### Operand：指令里“参与运算的值”

你可以把 Operand 理解成 IR 的“值引用/值载体”，比如：

- 寄存器值：`%12`（SSA 寄存器编号）
- 立即数常量：`0`、`123`
- 标签（基本块编号）：用于 `br`/`phi` 的跳转目标或 incoming label

在代码里，很多指令字段（例如 `lhs/rhs/res/cond/ptr`）本质上都是 `Operand*`。
内联时必须把 callee 里的 operand 改写到 caller 的语境：

- 形参寄存器 operand → 调用点的实参 operand（`argMap`）
- callee 内部新定义的寄存器 operand → caller 分配的新寄存器 operand（`regMap`）

延伸阅读：
- [middleend/module/ir_operand.h](../middleend/module/ir_operand.h)

#### phi（φ）：SSA 里“按前驱选择值”的合流指令

`phi` 是 SSA 形式里专门用来表达“控制流合流点变量取值”的指令。

语义可以理解为：在某个基本块入口处定义

`%x = phi [v1, pred1], [v2, pred2], ...`

当程序是从 `pred1` 跳进来时，`%x` 取 `v1`；从 `pred2` 跳进来时，`%x` 取 `v2`。

为什么内联会用到 phi：

- 通用路径里会把 callee 的 `ret` 改写成跳转回 `contBlock`，这会让 `contBlock` 有多个前驱
- 如果 call 需要返回值，就必须在 `contBlock` 用 `phi` 合并“到底是哪条 ret 路径返回的值”

延伸阅读：
- [middleend/module/ir_instruction.h](../middleend/module/ir_instruction.h)

---

## 0. 相关文件与入口

- Pass 接口定义： [middleend/pass/inline.h](../middleend/pass/inline.h#L1-L24)
- Pass 主实现： [middleend/pass/inline.cpp](../middleend/pass/inline.cpp)
- 优化流水线中的调用位置（-O1）： [main.cpp](../main.cpp#L318-L361)
- 分析缓存失效（CFG 会因内联改变）： [middleend/pass/analysis/analysis_manager.cpp](../middleend/pass/analysis/analysis_manager.cpp#L25-L35)

---

## 1) InlinePass 如何被调用（优化调用过程）

在 `main.cpp` 的 `optimizeLevel > 0` 分支中，内联位于 mem2reg 之后、标量优化之前：

- [main.cpp](../main.cpp#L318-L361)
  - `RemoveUnreachable` → `UnifyReturn` → `Mem2Reg` → `Inline` → `ScalarCSE` → `SCCP` → `ScalarLICM` → `ADCE` → `RemoveUnreachable`

**为什么放在 mem2reg 之后？**
- 内联需要克隆大量指令；如果 callee 里还保留 `alloca/load/store`，会把“可提升的栈变量”也复制进 caller，既影响性能也增加后续 mem2reg 负担。
- 所以内联实现里也写了注释：如果还出现 `alloca/store/load`，理论上应已被 mem2reg 清掉（见 [inline.cpp](../middleend/pass/inline.cpp#L744-L748)）。

---

## 2) 内联的总体策略（实现原理概览）

本实现采取“模块级内联”视角：
- 需要在整个 Module 中查找被调函数定义（callee），因此 `InlinePass` 是 `ModulePass`。
- 对每个函数（caller）收集所有可内联的 callsite，然后逐个处理。

核心流程分两层：

1. `InlinePass::runOnModule`：多轮迭代，直到不再发生内联（或达到上限）
   - 固定点迭代最多 3 轮，并限制总 callsite 数（防止爆炸）
  - 见 [inline.cpp](../middleend/pass/inline.cpp#L440-L462)

2. `InlinePass::inlineInFunction`：在单个 caller 中处理其 callsites
   - 先收集 callsites（避免边遍历边改容器导致迭代器失效）
   - 再逐个进行“快路径（单块 ret 直接拼接）”或“通用路径（拆块 + 克隆块/指令）”
  - 见 [inline.cpp](../middleend/pass/inline.cpp#L466-L803)

### 2.1 这份实现采用“保守但稳”的原因

你现在这份 Inline 的关键设计点是：只内联 **单基本块** 的 callee。

这样做的直接好处是：

- 被调函数没有复杂 CFG（没有多块、多回边、多层嵌套控制流）
- `ret` 的位置可控，返回值合并逻辑更简单
- 很多“角落 bug”（例如多出口、复杂 phi 修复）在这个实验规模里可以直接绕开

代价是：多基本块函数不会被内联（但实验与常见测试通常允许这种保守策略）。

---

## 3) 哪些函数会被内联（可内联判定）

### 3.1 基本限制：只内联单基本块、小函数

判定函数：`isInlinable(const Function& callee)`

- [inline.cpp](../middleend/pass/inline.cpp#L399-L414)
  - 必须有 `funcDef`
  - 不内联“终结型函数”（`funcDef->isTerminator()` 为 true）
  - **只内联 `callee.blocks.size() == 1` 的函数**（保守策略）
  - 只接受常见返回类型（`VOID/I32/F32`）
  - 指令数阈值：`countNonDebugInsts(callee) <= kInlineInstThreshold`（默认 120）

> 这条“单块限制”是整个实现稳定性的关键：
> - 避免复杂 CFG 克隆（多出口、多回边、多层 phi）
> - 让返回值合并、phi 修正等操作大幅简化

### 3.2 避免直接递归

- `isDirectRecursion(caller, callee)`：同名函数直接递归则跳过
- [inline.cpp](../middleend/pass/inline.cpp#L416-L418)
- callsite 收集时检查：见 [inline.cpp](../middleend/pass/inline.cpp#L483-L487)

---

## 4) 关键数据结构与工具函数

### 4.1 模块内查找 callee

- `lookupCallee(Module& m, const std::string& name)`
- 线性扫描 `m.functions` 找 `funcDef->funcName == name`
- [inline.cpp](../middleend/pass/inline.cpp#L67-L74)

### 4.2 CFG 后继提取（用于“可达范围替换”与“旧后继 phi 修正”）

- `getSuccLabelsFromTerminator(term)`
- 支持 `br_uncond`/`br_cond`
- [inline.cpp](../middleend/pass/inline.cpp#L26-L45)

### 4.3 可达范围替换：替换 call 返回值寄存器的 uses

内联后需要把 `call` 的结果寄存器 `%r_call` 用“内联体计算出来的值”替换。

函数：`replaceRegUsesInBlockReachable(func, startLabel, replaceMap)`

- 从 `startLabel` 开始 BFS 遍历可达块
- 对块内每条指令的源操作数进行替换
- 同时处理 `phi` 的 incoming value
- [inline.cpp](../middleend/pass/inline.cpp#L76-L210)

**为什么不是全函数替换？**
- call 结果的 SSA 寄存器只在 call 之后的可达区域有意义
- 从 `callBlock` 或 `contBlock` 起做可达遍历更精确，也更快

### 4.4 phi 前驱标签修正：拆块后旧后继的 phi incoming 需要改 pred

当把 `callBlock` 在 call 处分裂成 `callBlock` + `contBlock` 时：
- 原本 `callBlock -> succ` 的边会变成 `contBlock -> succ`
- succ 块里的 `phi` 里来自 `callBlock` 的 incoming label 必须改成 `contBlock`

实现：`rewritePhiPredLabelInSuccessors(func, succLabels, oldPred, newPred)`
- [inline.cpp](../middleend/pass/inline.cpp#L212-L233)

### 4.5 统一的 def/use 获取（避免每个 Pass 重复写 dynamic_cast 链）

为了避免在多个优化里重复实现“这条指令定义了哪个寄存器/使用了哪些寄存器”的 helper（新增指令时要到处改、维护成本高），目前把通用的 def/use 获取收敛到了一个公共工具头文件：

- [middleend/visitor/utils/getter_visitor.h](../middleend/visitor/utils/getter_visitor.h)
  - `getDefRegOperand(Instruction*)`：返回 def 的寄存器 Operand（没有则为 nullptr）
  - `forEachUsedReg(Instruction*, fn)`：遍历该指令使用到的寄存器编号

InlinePass 中涉及“扫描 callee 中每条指令的 def 寄存器并做重映射”等逻辑，会复用这套统一接口。

---

## 5) 内联实现细节：从 callsite 到“代码被替换”

### 5.1 收集 callsites（避免容器失效）

在 `inlineInFunction` 开头：
- 扫描 caller 的所有块/指令
- 发现 `CALL` 就查 callee 是否存在且可内联、且非直接递归
- 把 `{blockId, callInst*}` 收集进 `callsites`

见 [inline.cpp](../middleend/pass/inline.cpp#L476-L492)。


**为什么要先“收集”，再“逐个处理”？**

因为内联会：
- 删除 `call` 指令
- 往当前 block 插入很多克隆出来的新指令
- 甚至可能创建新 block 并移动指令

如果你一边遍历 `block->insts` 一边做上述修改，很容易把迭代器/下标弄乱，导致漏处理、重复处理或访问非法内存。
所以先把 callsite 的位置记录下来，属于“编译器里很常见的稳妥写法”。

### 5.2 处理单个 callsite 前的“防 UAF（use-after-free）”拷贝

内联会删除 call 指令，因此先把关键信息复制出来：
- `calleeName`、`callArgs`、`callResOp/callResReg`、`callRetType`

见 [inline.cpp](../middleend/pass/inline.cpp#L502-L513)。

> 这一步非常关键：如果先 `delete callInst` 再访问 `callInst->args/funcName`，就会 UAF。

下面用“零基础口吻”把这些字段都讲清楚：

#### `calleeName`：你要内联的是谁？

- 类型上它就是 `call` 指令里记录的函数名（比如 `"foo"`）
- 用途：通过 `lookupCallee(module, calleeName)` 在 Module 里找到函数定义 `Function* callee`
- 为什么要先存一份：内联过程中你会删除 `call`，删完就不能再从 `call` 里取名字

#### `callArgs`：这次调用传了哪些实参？

- `callArgs` 是 `call` 的参数列表（本实现里每个参数通常是 `(DataType, Operand*)`）
- 用途：建立“形参 → 实参”的映射（`argMap`），把 callee 内部对形参寄存器的使用替换成 caller 现场的 Operand
- 为什么必须做：否则 callee 里的 `%arg0/%arg1` 在 caller 里根本没有定义，内联后 IR 直接不合法

#### `callResOp` / `callResReg`：返回值要放到哪里？

这两个可以把它理解成同一件事的两种形式：

- `callResOp`：`call` 指令的结果 Operand（如果函数有返回值，一般是一个寄存器 Operand）
- `callResReg`：把 `callResOp` 进一步取出寄存器编号（比如 `%57` 的 `57`）

用途：

- 当 callee 计算出返回值后，你需要把 caller 里所有“使用了 `%callResReg` 的地方”替换成“内联体得到的返回值 Operand”
- 也就是把：
  - `%r = call @foo(...)`
  - `... use %r ...`
  变成：
  - `... clone foo body ... produce %v ...`
  - `... use %v ...`

为什么需要 `callResReg` 这种“纯数字编号”：

- 做替换时你会建立 `replaceMap[oldReg] = newOperand`，用 reg 编号当 key 非常方便

#### `callRetType`：这次调用的返回类型是什么？

- `callRetType` 是这条 `call` 指令“期望的返回类型”（如 `I32/F32/VOID`）
- 用途：做健壮性检查，例如：
  - 如果 `call` 有返回值（`callResOp != nullptr`），但 callee 实际上不会产生对应返回值（例如没有 `ret` value），就不应该内联
- 为什么要存一份：同样是避免删掉 `call` 之后拿不到类型信息

---

## 6) 快路径：单块 callee + 直接 ret → 直接“拼接指令”

当 callee 满足：
- `callee.blocks.size()==1`
- 该块 terminator 是 `ret`

就走 fast path：把 callee 的非 ret 指令克隆后直接插到 call 前，然后删掉 call。

实现入口： [inline.cpp](../middleend/pass/inline.cpp#L529-L617)

### 快路径为什么更快/更简单？

因为它不需要创建新 block、不需要改 CFG 边，只需要：

1. 在 call 前面插入“克隆出来的 callee 指令”（像把函数体贴过来）
2. 删除 `call`
3. 用 callee 的 `ret` 值替换掉 call 的结果寄存器 uses

这适用于“callee 就是一段直线代码，最后 ret”的情况。

### 6.1 参数映射（formal reg → actual operand）

- callee 的 `funcDef->argRegs` 给出形参寄存器
- call 的 `args` 给出实参 operand
- 形成 `argMap[formalReg] = actualOperand`

见 [inline.cpp](../middleend/pass/inline.cpp#L546-L569)。

### 6.2 局部寄存器重映射（callee 的 def reg → caller 新 reg）

为避免寄存器号冲突：
- 扫描 callee 块内每条指令的 def 寄存器
- 如果不是形参寄存器，就分配 caller 的新 reg：`caller.getNewRegId()`

见 [inline.cpp](../middleend/pass/inline.cpp#L570-L579)。

**为什么要重映射寄存器？（SSA 冲突问题）**

在 SSA 里，一个寄存器编号代表一个定义点。
callee 里原来的 `%1/%2/%3` 是在 callee 函数内部定义的；如果你把这些指令复制到 caller 里，caller 里可能已经有 `%1/%2/%3` 这些编号了。

不重映射就会出现：
- 同一个寄存器编号被定义两次
- 或者 use 读到了“caller 里原本的 `%1`”而不是“callee 里复制出来的 `%1`”

所以需要 `regMap[oldReg] = caller.getNewRegId()`，给每个 callee 的 def 分配一个新的 caller 寄存器号。

### 6.3 克隆并插入指令

- 对 callee 块逐条克隆，遇到 `ret` 停止
- 把克隆指令插入到 `call` 之前

见 [inline.cpp](../middleend/pass/inline.cpp#L580-L592)。

### 6.4 计算返回值并替换 call 结果 uses

- 从 callee 的 `ret` 取 `retInst->res`
- 经过 `remapOperandWithArgs` 得到“在 caller 语境下”的 Operand
- 删除 call 指令
- 用 `replaceRegUsesInBlockReachable(caller, callBlock->blockId, {callResReg -> retVal})` 替换 uses

见：
- 计算 retVal：[inline.cpp](../middleend/pass/inline.cpp#L593-L597)
- 删除 call：[inline.cpp](../middleend/pass/inline.cpp#L598-L603)
- 替换 uses：[inline.cpp](../middleend/pass/inline.cpp#L606-L613)

---

## 7) 通用路径：拆块 + 克隆块/指令（仍然只面向“单块 callee”，但结构更通用）

当 fast path 条件不满足时，会走通用路径：

### 7.1 拆分 callBlock：创建 contBlock 并移动 call 后指令

- 新建 continuation block：`contBlock = caller.createBlock()`
- 把 call 后面的所有指令（包括原 terminator）移动到 contBlock

见 [inline.cpp](../middleend/pass/inline.cpp#L619-L642)。

**为什么必须修 phi 的 incoming label？**

拆块前，可能存在边：`callBlock -> succ`。
拆块后，`callBlock` 的 terminator 被移动到了 `contBlock`，边就变成：`contBlock -> succ`。

但 succ 块里的 `phi` 往往写着“来自哪个前驱块”——如果还留着 `callBlock` 作为 incoming label，IR 的 CFG 语义就对不上了。
所以要把 `phi` 里来自 `callBlock` 的 incoming label 改成 `contBlock`。

同时会记录旧的后继 `oldSuccs`（从“将被移动走的 terminator”提取）：
- [inline.cpp](../middleend/pass/inline.cpp#L623-L633)

### 7.2 修正旧后继的 phi incoming（pred 从 callBlock 改为 contBlock）

- [rewritePhiPredLabelInSuccessors](../middleend/pass/inline.cpp#L212-L233)
- 调用点： [inline.cpp](../middleend/pass/inline.cpp#L645)

### 7.3 删除 call，并在 callBlock 末尾跳到“克隆后的 callee 入口块”

- 删除 call： [inline.cpp](../middleend/pass/inline.cpp#L648-L649)
- 为 callee 的每个 block 创建一个新 block，并建立 `labelMap[oldLabel]=newLabel`
  - [inline.cpp](../middleend/pass/inline.cpp#L653-L659)
- 在 callBlock 末尾插入 `br newEntryLabel`
  - [inline.cpp](../middleend/pass/inline.cpp#L667)

### 7.4 参数映射与寄存器映射

- 参数映射（同快路径）： [inline.cpp](../middleend/pass/inline.cpp#L669-L687)
- 寄存器映射：扫描 callee 全部指令的 def 寄存器，统一分配 caller 新寄存器
  - [inline.cpp](../middleend/pass/inline.cpp#L684-L734)

### 7.5 克隆指令：ret 变 br contBlock，并收集返回值来源

克隆逻辑在 `cloneInst(...)`：
- 对绝大多数指令：
  - remap 源操作数（考虑 argMap + regMap）
  - remap 目的寄存器（regMap）
- 对 `br`：用 labelMap 重映射目标
- 对 `phi`：重映射 incoming 的 label 与 value

见 [inline.cpp](../middleend/pass/inline.cpp#L247-L397)。

**关键：对 `ret` 的特殊处理**
- 如果 `ret` 有返回值，把返回值 remap 后记录到 `retIncoming`
- 直接返回一条 `br_uncond contLabel`，让控制流回到 call 后续执行

见 [inline.cpp](../middleend/pass/inline.cpp#L331-L341)。

在克隆时，把每个 `ret` 产生的返回值归集到 `returnIncoming`，并补上“pred label = 当前克隆块 label”
- [inline.cpp](../middleend/pass/inline.cpp#L735-L765)

### 7.6 返回值合并：多 ret → 在 contBlock 插入 phi

如果 call 有返回值：
- 只有一个返回来源：直接用该 value
- 多个返回来源：
  - 在 contBlock 头部插入 `phi`，incoming 来自每个 ret 所在克隆块
  - `mergedVal = phiRes`

见 [inline.cpp](../middleend/pass/inline.cpp#L768-L794)。

**为什么有时需要 phi 合并返回值？**

即使你只内联“单基本块函数”，也可能出现多条 `ret`（例如前面有条件选择后直接 `ret`）。
这些 `ret` 在内联后会变成多条来自不同前驱块的边，汇合到 `contBlock`。

如果 `call` 有返回值，你必须在汇合点用 `phi` 表达“到底是哪条路径返回的值”，否则 `call` 的结果在 `contBlock` 就不确定。

然后把 call 结果寄存器在 contBlock 可达范围内替换掉：
- `replaceRegUsesInBlockReachable(caller, contBlock->blockId, {callResReg -> mergedVal})`
- [inline.cpp](../middleend/pass/inline.cpp#L788-L792)

---

## 8) 为什么要 invalidate 分析缓存

内联会：
- 新增基本块
- 移动指令
- 改写分支边

因此 CFG / DomInfo / 其它分析缓存必须失效。

- 在每次 callsite 完成后调用： [inline.cpp](../middleend/pass/inline.cpp#L794-L798)
- 失效机制实现： [analysis_manager.cpp](../middleend/pass/analysis/analysis_manager.cpp#L25-L35)

---

## 9) 这份 Inline 的“保守性”与正确性边界（报告里建议写清楚）

- 只内联单块函数：见 [inline.cpp](../middleend/pass/inline.cpp#L405)
  - 优点：避免 CFG 克隆复杂性
  - 缺点：多块函数不会被内联
- 直接递归不内联：见 [inline.cpp](../middleend/pass/inline.cpp#L483-L487)
- callsite 数与迭代轮数有上限：见 [inline.cpp](../middleend/pass/inline.cpp#L440-L462)
  - 防止极端用例导致代码尺寸爆炸
- 返回值合并通过 `phi`：见 [inline.cpp](../middleend/pass/inline.cpp#L768-L787)
  - 这要求 IR 的 `PhiInst` 语义正确、并且 contBlock 作为 join 点对所有 ret 块可达

---

## 10) 如何验证“内联确实生效”（建议）

1. 对比 `-O0` 与 `-O1` 输出 `.ll`：
   - call 指令数量减少
   - caller 中出现了原 callee 的算术/icmp 等指令
2. 观察后续优化效果：
   - 内联后常量实参进入 callee，SCCP 更容易把分支常量化
   - 内联后公共表达式跨调用点暴露，CSE 命中率上升

---

## 11) 小结

- InlinePass 在 [inline.cpp](../middleend/pass/inline.cpp) 中实现，采用“单块、小函数、非递归”的保守内联。
- 通过 `argMap/regMap/labelMap` 完成 operand、寄存器与标签的重映射。
- 通过拆块与 phi 前驱修正保证 CFG/SSA 一致。
- 通过把 `ret` 改写为 `br contBlock` 并在 contBlock 合并返回值来维持语义。
