# 标量公共子表达式消除（Scalar CSE）实现说明

> 目标：在**不改变程序语义**的前提下，把重复计算的“纯标量表达式”只算一次，后面直接复用第一次的结果。
>
> 你可以把它理解成：
>
> - 原来：`%b = a + 1`、过一会又写一遍 ` %c = a + 1`
> - 优化后：删掉第二次计算，把 `%c` 直接替换成 `%b`

本项目的实现是**保守但稳定**的 Scalar CSE：只做**基本块内**（local）的公共子表达式消除，并且只对“无副作用/可重复计算”的标量指令生效。

---

## 读前 3 分钟：零基础理解“公共子表达式消除”

### 1) 什么叫“公共子表达式”？

如果两条指令做了“同一件事”，而且它们使用的输入也一样，那第二次就是重复计算。

例如（伪 IR）：

```text
%1 = add i32 %a, 1
...
%2 = add i32 %a, 1
```

这里 `add i32 %a, 1` 就是公共子表达式：它出现了两次。

### 2) 为什么删掉第二次不会出错？

前提是：

- 这类表达式是**纯的（pure）**：相同输入一定得到相同输出，没有副作用
- 第一次算出来的结果在第二次使用之前是**可用的**（在 SSA 里通常就是“定义支配使用”）

在本项目里，Scalar CSE 只对一小类“纯标量指令”下手（算术、比较、类型转换、GEP），并且只在**同一个基本块内**做替换，这样正确性最容易保证。

### 3) 它和“删死代码（DCE/ADCE）”的区别是什么？

- **CSE**：发现“算了两遍一样的东西”，删掉重复那一遍，让后面用第一次的结果。
- **DCE/ADCE**：发现“算出来的东西根本没人用”，把这段无用计算删掉。

CSE 常常会让后续 DCE 更容易命中：因为删掉重复计算后，可能又产生更多“没人用”的中间结果。

---

## 0. 相关文件与入口

- Pass 接口定义： [middleend/pass/scalar_cse.h](../middleend/pass/scalar_cse.h)
- Pass 主实现： [middleend/pass/scalar_cse.cpp](../middleend/pass/scalar_cse.cpp)
- 优化流水线（-O1）： [main.cpp](../main.cpp#L318-L361)
- 统一 def/use 工具（用于取 def 寄存器）： [middleend/visitor/utils/getter_visitor.h](../middleend/visitor/utils/getter_visitor.h)

---

## 1) 这份 ScalarCSE 的总体策略（一句话）

**对每个基本块单独做一遍扫描**：

1. 维护一张表 `expr2reg`：把“表达式 key”映射到“第一次计算该表达式的结果寄存器 Operand”。
2. 从前往后遍历每条指令：
   - 如果它是可做 CSE 的“纯标量表达式”，就把它转成 key。
   - 如果 key 没见过：记录 `expr2reg[key] = def`。
   - 如果 key 已见过：说明重复计算，建立替换关系 `repl[defReg] = existingReg`，并删除这条重复指令。

实现位置： [ScalarCSEPass::runOnFunction](../middleend/pass/scalar_cse.cpp#L329-L400)

---

## 2) 哪些指令会被当作“可消除的标量公共子表达式”？

本实现很保守：只处理“看起来像数学/纯计算”的指令。

判定函数：`isScalarPureCandidate(Instruction*)`

- 直接支持：`ArithmeticInst`（加减乘除、浮点加乘、位运算等）
- 额外支持：
  - `ICMP` / `FCMP`（整数/浮点比较）
  - `GETELEMENTPTR`（地址计算，本质是纯算术）
  - `SITOFP` / `FPTOSI` / `ZEXT`（类型转换）

见： [isScalarPureCandidate](../middleend/pass/scalar_cse.cpp#L106-L121)

**为什么不处理 `load/store/call`？**

- `load` 读内存：即使地址相同，两次 load 之间可能被 store 改过内存。
- `call` 有潜在副作用：也可能改内存/读 IO。
- `store` 本身就是写内存副作用。

所以它们不属于“纯表达式”，在没有更强 alias/side-effect 分析前，不应该做 CSE。

---

## 3) “表达式 key” 是怎么构造的？（这是 CSE 的核心）

CSE 的关键是：**怎样判断两条指令“在语义上等价”**。

这份实现把指令转成一个结构体 `InstKey`：

- `op`：opcode（例如 `ADD/ICMP/GEP/...`）
- `dt`：数据类型（例如 `i32/f32`）
- `extra0/extra1`：存放比较条件等小额外信息（例如 `icmp` 的 cond）
- `ints`：存放 `GEP` 的维度信息 `dims`
- `ops`：把每个源操作数转换成 `OperandKey` 后放进去

见：
- `InstKey` / `InstKeyHash`： [scalar_cse.cpp](../middleend/pass/scalar_cse.cpp#L69-L104)
- `buildKey`： [buildKey](../middleend/pass/scalar_cse.cpp#L123-L194)

### 3.1 OperandKey：把“操作数”也变成可比较的 key

`OperandKey = (OperandType, payload)`

- 对寄存器操作数：payload 用寄存器号（例如 `%12` → `"12"`）
- 其它操作数：payload 用 `toString()`（例如立即数、label 等）

见： [makeOperandKey](../middleend/pass/scalar_cse.cpp#L41-L52)

### 3.2 处理交换律：a+b 和 b+a 要认为相同

如果 opcode 是可交换的（`ADD/MUL/FADD/FMUL/BITAND/BITXOR`），
就对 `(lhs, rhs)` 做一个排序，保证 key 规范化。

见：
- `isCommutativeOp`： [scalar_cse.cpp](../middleend/pass/scalar_cse.cpp#L54-L67)
- `buildKey` 里对算术指令的交换处理： [scalar_cse.cpp](../middleend/pass/scalar_cse.cpp#L123-L146)

---

## 4) 删除重复指令后，怎么把后面的使用都改掉？

这里用了一张替换表 `repl`：

- key：被删掉那条指令定义的寄存器号（例如 `%37`）
- value：应该替换成的等价 operand（例如第一次计算结果 `%12`）

当发现重复表达式时：

1. `repl[defReg] = existingReg`
2. `delete inst; erase(it)` 删除这条重复指令

见： [runOnFunction 内部的删除逻辑](../middleend/pass/scalar_cse.cpp#L342-L383)

### 4.1 rewriteOperandsInInst：把“用到的寄存器”按 repl 替换

为了让替换生效，需要把后面所有指令里“用到被删寄存器”的地方，替换为 `existing`。

实现方式：遍历一条指令的各个 operand 字段（lhs/rhs/cond/args/phi incoming 等），遇到寄存器就尝试用 `repl` 改写。

- `rewriteOperandsInInst`： [scalar_cse.cpp](../middleend/pass/scalar_cse.cpp#L222-L319)

它支持的指令种类比较全（包括 `CALL/RET/PHI` 等），原因是：

- CSE 本身只删“纯表达式”指令
- 但**被替换的寄存器**可能在任意指令里被使用

### 4.2 resolveOperand：处理替换链（并做路径压缩）

可能出现链式替换：

- `%a -> %b`
- `%b -> %c`

如果每次只替一层，就会很慢还容易漏。

`resolveOperand` 会沿着链一直追到最终代表值，并把起点直接压缩到最终值：

- `%a` 直接指向 `%c`

见： [resolveOperand](../middleend/pass/scalar_cse.cpp#L196-L219)

---

## 5) 为什么说这是“保守但稳定”的 CSE？（正确性边界）

### 5.1 只做“基本块内”

每个块都有自己的 `expr2reg`，不会跨基本块复用表达式结果。

- 优点：实现简单，基本不会踩到 dominance/phi/路径可达性等复杂角落
- 缺点：跨块的公共子表达式（global CSE）不会被消除

对应代码：每个块里新建一次 `expr2reg`： [scalar_cse.cpp](../middleend/pass/scalar_cse.cpp#L342)

### 5.2 只对“纯标量表达式”生效

它不会对内存相关、可能有副作用的指令做 CSE，这也是保守安全的关键。

对应代码： [isScalarPureCandidate](../middleend/pass/scalar_cse.cpp#L106-L121)

---

## 6) 一个更直观的小例子（从“前”到“后”）

假设某个基本块里有：

```text
%10 = add i32 %a, 1
%11 = mul i32 %10, 2
%12 = add i32 %a, 1
%13 = sub i32 %12, 3
```

CSE 发现第 1 行和第 3 行表达式相同：

- `%12 = add i32 %a, 1` 是重复

优化后会变成：

```text
%10 = add i32 %a, 1
%11 = mul i32 %10, 2
; %12 被删
%13 = sub i32 %10, 3
```

也就是把 `%12` 的所有 uses 改成 `%10`。

---

## 7) 为什么最后要 invalidate 分析缓存？

ScalarCSE 会删除指令、改写 operand（def-use 关系变化），所以需要让可能缓存了结果的分析失效。

- 调用点： [scalar_cse.cpp](../middleend/pass/scalar_cse.cpp#L400)
- 失效机制： [middleend/pass/analysis/analysis_manager.cpp](../middleend/pass/analysis/analysis_manager.cpp#L25)

---

## 8) 小结

- 这份 ScalarCSE 是“基本块内”的公共子表达式消除，稳健易实现。
- 通过 `buildKey` 把“指令语义”编码成 key，解决“如何判断相等”。
- 通过 `repl + rewriteOperandsInInst` 做全函数级的寄存器替换，删掉重复指令。
- 由于只处理纯标量表达式，因此正确性风险低，适合实验与 -O1 管线。
