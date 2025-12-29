# 函数内联优化（Inline）实现说明

> 目标：把 `call @callee(args...)` 直接替换为被调函数（callee）的 IR 代码，从而：
> - 消除函数调用开销
> - 暴露更多跨函数优化机会（CSE/SCCP/LICM/ADCE 等）
> - 让后续优化更容易命中（例如常量实参传播到 callee 内部）
>
> 本实现是“保守但稳定”的内联：只内联**单基本块**且足够小的函数，避免复杂 CFG 克隆带来的角落问题。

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
- 所以内联实现里也写了注释：如果还出现 `alloca/store/load`，理论上应已被 mem2reg 清掉（见 [inline.cpp](../middleend/pass/inline.cpp#L736-L741)）。

---

## 2) 内联的总体策略（实现原理概览）

本实现采取“模块级内联”视角：
- 需要在整个 Module 中查找被调函数定义（callee），因此 `InlinePass` 是 `ModulePass`。
- 对每个函数（caller）收集所有可内联的 callsite，然后逐个处理。

核心流程分两层：

1. `InlinePass::runOnModule`：多轮迭代，直到不再发生内联（或达到上限）
   - 固定点迭代最多 3 轮，并限制总 callsite 数（防止爆炸）
   - 见 [inline.cpp](../middleend/pass/inline.cpp#L433-L455)

2. `InlinePass::inlineInFunction`：在单个 caller 中处理其 callsites
   - 先收集 callsites（避免边遍历边改容器导致迭代器失效）
   - 再逐个进行“快路径（单块 ret 直接拼接）”或“通用路径（拆块 + 克隆块/指令）”
   - 见 [inline.cpp](../middleend/pass/inline.cpp#L459-L784)

---

## 3) 哪些函数会被内联（可内联判定）

### 3.1 基本限制：只内联单基本块、小函数

判定函数：`isInlinable(const Function& callee)`

- [inline.cpp](../middleend/pass/inline.cpp#L392-L407)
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
- [inline.cpp](../middleend/pass/inline.cpp#L409-L411)
- callsite 收集时检查：见 [inline.cpp](../middleend/pass/inline.cpp#L476-L481)

---

## 4) 关键数据结构与工具函数

### 4.1 模块内查找 callee

- `lookupCallee(Module& m, const std::string& name)`
- 线性扫描 `m.functions` 找 `funcDef->funcName == name`
- [inline.cpp](../middleend/pass/inline.cpp#L66-L73)

### 4.2 CFG 后继提取（用于“可达范围替换”与“旧后继 phi 修正”）

- `getSuccLabelsFromTerminator(term)`
- 支持 `br_uncond`/`br_cond`
- [inline.cpp](../middleend/pass/inline.cpp#L25-L44)

### 4.3 可达范围替换：替换 call 返回值寄存器的 uses

内联后需要把 `call` 的结果寄存器 `%r_call` 用“内联体计算出来的值”替换。

函数：`replaceRegUsesInBlockReachable(func, startLabel, replaceMap)`

- 从 `startLabel` 开始 BFS 遍历可达块
- 对块内每条指令的源操作数进行替换
- 同时处理 `phi` 的 incoming value
- [inline.cpp](../middleend/pass/inline.cpp#L75-L209)

**为什么不是全函数替换？**
- call 结果的 SSA 寄存器只在 call 之后的可达区域有意义
- 从 `callBlock` 或 `contBlock` 起做可达遍历更精确，也更快

### 4.4 phi 前驱标签修正：拆块后旧后继的 phi incoming 需要改 pred

当把 `callBlock` 在 call 处分裂成 `callBlock` + `contBlock` 时：
- 原本 `callBlock -> succ` 的边会变成 `contBlock -> succ`
- succ 块里的 `phi` 里来自 `callBlock` 的 incoming label 必须改成 `contBlock`

实现：`rewritePhiPredLabelInSuccessors(func, succLabels, oldPred, newPred)`
- [inline.cpp](../middleend/pass/inline.cpp#L211-L232)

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

见 [inline.cpp](../middleend/pass/inline.cpp#L459-L485)。

### 5.2 处理单个 callsite 前的“防 UAF（use-after-free）”拷贝

内联会删除 call 指令，因此先把关键信息复制出来：
- `calleeName`、`callArgs`、`callResOp/callResReg`、`callRetType`

见 [inline.cpp](../middleend/pass/inline.cpp#L497-L506)。

> 这一步非常关键：如果先 `delete callInst` 再访问 `callInst->args/funcName`，就会 UAF。

---

## 6) 快路径：单块 callee + 直接 ret → 直接“拼接指令”

当 callee 满足：
- `callee.blocks.size()==1`
- 该块 terminator 是 `ret`

就走 fast path：把 callee 的非 ret 指令克隆后直接插到 call 前，然后删掉 call。

实现入口： [inline.cpp](../middleend/pass/inline.cpp#L511-L599)

### 6.1 参数映射（formal reg → actual operand）

- callee 的 `funcDef->argRegs` 给出形参寄存器
- call 的 `args` 给出实参 operand
- 形成 `argMap[formalReg] = actualOperand`

见 [inline.cpp](../middleend/pass/inline.cpp#L528-L547)。

### 6.2 局部寄存器重映射（callee 的 def reg → caller 新 reg）

为避免寄存器号冲突：
- 扫描 callee 块内每条指令的 def 寄存器
- 如果不是形参寄存器，就分配 caller 的新 reg：`caller.getNewRegId()`

见 [inline.cpp](../middleend/pass/inline.cpp#L549-L560)。

### 6.3 克隆并插入指令

- 对 callee 块逐条克隆，遇到 `ret` 停止
- 把克隆指令插入到 `call` 之前

见 [inline.cpp](../middleend/pass/inline.cpp#L562-L573)。

### 6.4 计算返回值并替换 call 结果 uses

- 从 callee 的 `ret` 取 `retInst->res`
- 经过 `remapOperandWithArgs` 得到“在 caller 语境下”的 Operand
- 删除 call 指令
- 用 `replaceRegUsesInBlockReachable(caller, callBlock->blockId, {callResReg -> retVal})` 替换 uses

见：
- 计算 retVal：[inline.cpp](../middleend/pass/inline.cpp#L575-L579)
- 删除 call：[inline.cpp](../middleend/pass/inline.cpp#L580-L585)
- 替换 uses：[inline.cpp](../middleend/pass/inline.cpp#L586-L592)

---

## 7) 通用路径：拆块 + 克隆块/指令（仍然只面向“单块 callee”，但结构更通用）

当 fast path 条件不满足时，会走通用路径：

### 7.1 拆分 callBlock：创建 contBlock 并移动 call 后指令

- 新建 continuation block：`contBlock = caller.createBlock()`
- 把 call 后面的所有指令（包括原 terminator）移动到 contBlock

见 [inline.cpp](../middleend/pass/inline.cpp#L601-L624)。

同时会记录旧的后继 `oldSuccs`（从“将被移动走的 terminator”提取）：
- [inline.cpp](../middleend/pass/inline.cpp#L603-L615)

### 7.2 修正旧后继的 phi incoming（pred 从 callBlock 改为 contBlock）

- [rewritePhiPredLabelInSuccessors](../middleend/pass/inline.cpp#L211-L232)
- 调用点： [inline.cpp](../middleend/pass/inline.cpp#L626-L627)

### 7.3 删除 call，并在 callBlock 末尾跳到“克隆后的 callee 入口块”

- 删除 call： [inline.cpp](../middleend/pass/inline.cpp#L629-L631)
- 为 callee 的每个 block 创建一个新 block，并建立 `labelMap[oldLabel]=newLabel`
  - [inline.cpp](../middleend/pass/inline.cpp#L633-L641)
- 在 callBlock 末尾插入 `br newEntryLabel`
  - [inline.cpp](../middleend/pass/inline.cpp#L648-L649)

### 7.4 参数映射与寄存器映射

- 参数映射（同快路径）： [inline.cpp](../middleend/pass/inline.cpp#L651-L665)
- 寄存器映射：扫描 callee 全部指令的 def 寄存器，统一分配 caller 新寄存器
  - [inline.cpp](../middleend/pass/inline.cpp#L667-L714)

### 7.5 克隆指令：ret 变 br contBlock，并收集返回值来源

克隆逻辑在 `cloneInst(...)`：
- 对绝大多数指令：
  - remap 源操作数（考虑 argMap + regMap）
  - remap 目的寄存器（regMap）
- 对 `br`：用 labelMap 重映射目标
- 对 `phi`：重映射 incoming 的 label 与 value

见 [inline.cpp](../middleend/pass/inline.cpp#L265-L408)。

**关键：对 `ret` 的特殊处理**
- 如果 `ret` 有返回值，把返回值 remap 后记录到 `retIncoming`
- 直接返回一条 `br_uncond contLabel`，让控制流回到 call 后续执行

见 [inline.cpp](../middleend/pass/inline.cpp#L349-L358)。

在克隆时，把每个 `ret` 产生的返回值归集到 `returnIncoming`，并补上“pred label = 当前克隆块 label”
- [inline.cpp](../middleend/pass/inline.cpp#L716-L749)

### 7.6 返回值合并：多 ret → 在 contBlock 插入 phi

如果 call 有返回值：
- 只有一个返回来源：直接用该 value
- 多个返回来源：
  - 在 contBlock 头部插入 `phi`，incoming 来自每个 ret 所在克隆块
  - `mergedVal = phiRes`

见 [inline.cpp](../middleend/pass/inline.cpp#L751-L776)。

然后把 call 结果寄存器在 contBlock 可达范围内替换掉：
- `replaceRegUsesInBlockReachable(caller, contBlock->blockId, {callResReg -> mergedVal})`
- [inline.cpp](../middleend/pass/inline.cpp#L773-L776)

---

## 8) 为什么要 invalidate 分析缓存

内联会：
- 新增基本块
- 移动指令
- 改写分支边

因此 CFG / DomInfo / 其它分析缓存必须失效。

- 在每次 callsite 完成后调用： [inline.cpp](../middleend/pass/inline.cpp#L778-L780)
- 失效机制实现： [analysis_manager.cpp](../middleend/pass/analysis/analysis_manager.cpp#L25-L35)

---

## 9) 这份 Inline 的“保守性”与正确性边界（报告里建议写清楚）

- 只内联单块函数：见 [inline.cpp](../middleend/pass/inline.cpp#L414-L416)
  - 优点：避免 CFG 克隆复杂性
  - 缺点：多块函数不会被内联
- 直接递归不内联：见 [inline.cpp](../middleend/pass/inline.cpp#L476-L481)
- callsite 数与迭代轮数有上限：见 [inline.cpp](../middleend/pass/inline.cpp#L439-L455)
  - 防止极端用例导致代码尺寸爆炸
- 返回值合并通过 `phi`：见 [inline.cpp](../middleend/pass/inline.cpp#L751-L771)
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
