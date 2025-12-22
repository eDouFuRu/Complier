#include <frontend/ast/visitor/sementic_check/ast_checker.h>
#include <limits>
#include <climits>
#include <type_traits>
#include <functional>

namespace FE::AST
{ /*
   * 本文件实现了两个typeInfer函数。读懂这段代码，你能更好地理解如何在编译期进行常量计算。
   */
    static Type* promoteType(Type* a, Type* b)
    {
        Type_t kindA = a->getBaseType();
        Type_t kindB = b->getBaseType();

        if (kindA == Type_t::FLOAT || kindB == Type_t::FLOAT) return floatType; // 浮点优先：任一为 float -> float
        if (kindA == Type_t::LL || kindB == Type_t::LL) return llType;         // 其次 long long
        return intType;                                                        // 否则整型提升到 int
    }

    static Type* getResultType(Type* operandType, Operator op)
    {
        if (op == Operator::GT || op == Operator::GE || op == Operator::LT || op == Operator::LE ||
            op == Operator::EQ || op == Operator::NEQ || op == Operator::AND || op == Operator::OR ||
            op == Operator::NOT)
            return boolType; // 比较/逻辑运算统一返回 bool（I1）

        if (op == Operator::ADD || op == Operator::SUB)
            if (operandType->getBaseType() == Type_t::BOOL) return intType;

        return operandType;
    }

    template <typename T>
    static T getValue(const VarValue& val)
    {
        Type_t valType = val.type->getBaseType();

        if constexpr (std::is_same_v<T, int>)
        {
            switch (valType)
            {
                case Type_t::BOOL: return static_cast<int>(val.boolValue);
                case Type_t::INT: return val.intValue;
                case Type_t::LL: return static_cast<int>(val.llValue);
                case Type_t::FLOAT: return static_cast<int>(val.floatValue);
                default: return 0;
            }
        }
        else if constexpr (std::is_same_v<T, long long>)
        {
            switch (valType)
            {
                case Type_t::BOOL: return static_cast<long long>(val.boolValue);
                case Type_t::INT: return static_cast<long long>(val.intValue);
                case Type_t::LL: return val.llValue;
                case Type_t::FLOAT: return static_cast<long long>(val.floatValue);
                default: return 0LL;
            }
        }
        else if constexpr (std::is_same_v<T, float>)
        {
            switch (valType)
            {
                case Type_t::BOOL: return static_cast<float>(val.boolValue);
                case Type_t::INT: return static_cast<float>(val.intValue);
                case Type_t::LL: return static_cast<float>(val.llValue);
                case Type_t::FLOAT: return val.floatValue;
                default: return 0.0f;
            }
        }
        else if constexpr (std::is_same_v<T, bool>)
        {
            switch (valType)
            {
                case Type_t::BOOL: return val.boolValue;
                case Type_t::INT: return val.intValue != 0;
                case Type_t::LL: return val.llValue != 0;
                case Type_t::FLOAT: return val.floatValue != 0.0f;
                default: return false;
            }
        }
        else
            static_assert(sizeof(T) == 0, "Unsupported type");
    }

    template <typename T>
    static VarValue makeVarValue(T value)
    {
        if constexpr (std::is_same_v<T, int>)
            return VarValue(static_cast<int>(value));
        else if constexpr (std::is_same_v<T, long long>)
            return VarValue(static_cast<long long>(value));
        else if constexpr (std::is_same_v<T, float>)
            return VarValue(static_cast<float>(value));
        else if constexpr (std::is_same_v<T, bool>)
            return VarValue(static_cast<bool>(value));
        else
            static_assert(sizeof(T) == 0, "Unsupported type");
    }

    static ExprValue handleIntegerResult(long long result, Type* preferredType, bool isConst)
    {
        ExprValue exprVal;
        exprVal.isConstexpr = isConst;

        if (preferredType->getBaseType() == Type_t::FLOAT)
            exprVal.value = VarValue(static_cast<float>(result));
        else if (result >= std::numeric_limits<int>::min() && result <= std::numeric_limits<int>::max() &&
                 preferredType->getBaseType() != Type_t::LL)
            exprVal.value = VarValue(static_cast<int>(result));
        else
            exprVal.value = VarValue(result);

        return exprVal;
    }

    template <typename T>
    static ExprValue performUnaryOp(const ExprValue& operand, Operator op, Type* resultType,
        std::vector<std::string>& errors, int lineNum, bool& hasError)
    {
        ExprValue result;
        result.isConstexpr = operand.isConstexpr;
        result.value.type  = resultType;

        if (!result.isConstexpr) return result;

        T value = getValue<T>(operand.value);

        switch (op)
        {
            case Operator::ADD: result.value = makeVarValue(+value); break;
            case Operator::SUB:
                if constexpr (std::is_same_v<T, int>)
                {
                    if (value == INT_MIN)
                        return handleIntegerResult(2147483648LL, resultType, operand.isConstexpr);
                    else
                        return handleIntegerResult(-static_cast<long long>(value), resultType, operand.isConstexpr);
                }
                else
                    result.value = makeVarValue(-value);
                break;
            case Operator::NOT: result.value = makeVarValue(!value); break;
            default:
                errors.push_back("Invalid unary operator: " + toString(op) + " at line " + std::to_string(lineNum));
                hasError           = true;
                result.value       = VarValue();
                result.value.type  = voidType;
                result.isConstexpr = false;
                return result;
        }

        return result;
    }

    template <typename T>
    static ExprValue performBinaryOp(const ExprValue& lhs, const ExprValue& rhs, Operator op, Type* resultType,
        std::vector<std::string>& errors, int lineNum, bool& hasError)
    {
        ExprValue result;
        result.isConstexpr = lhs.isConstexpr && rhs.isConstexpr;
        result.value.type  = resultType;

        if ((op == Operator::DIV || op == Operator::MOD) && rhs.isConstexpr) // 仅在右操作数编译期可知时做除零/模零检查
        {
            T rvalue = getValue<T>(rhs.value);
            if (rvalue == 0)
            {
            errors.push_back(toString(op) + " operation with zero divisor at line " + std::to_string(lineNum)); // 直接报错并阻断常量折叠，返回 voidType
                hasError           = true;
                result.value       = VarValue();
                result.value.type  = voidType;
                result.isConstexpr = false;
                return result;
            }
        }

        if (!result.isConstexpr) return result; // 若不是常量表达式，保留类型但不在前端求值

        T lvalue = getValue<T>(lhs.value);
        T rvalue = getValue<T>(rhs.value);

        if (op == Operator::MOD && std::is_same_v<T, float>)
        {
            errors.push_back("Invalid modulus operation for float at line " + std::to_string(lineNum));
            result.value       = VarValue();
            result.value.type  = voidType;
            result.isConstexpr = false;
            return result;
        }

        if ((op == Operator::BITOR || op == Operator::BITAND) && std::is_same_v<T, float>)
        {
            errors.push_back("Invalid bitwise operation for float at line " + std::to_string(lineNum));
            result.value       = VarValue();
            result.value.type  = voidType;
            result.isConstexpr = false;
            return result;
        }

        switch (op)
        {
            case Operator::ADD:
                if constexpr (std::is_integral_v<T>)
                    return handleIntegerResult(static_cast<long long>(lvalue) + static_cast<long long>(rvalue),
                        resultType,
                        result.isConstexpr);
                else
                    result.value = makeVarValue(lvalue + rvalue);
                break;
            case Operator::SUB:
                if constexpr (std::is_integral_v<T>)
                    return handleIntegerResult(static_cast<long long>(lvalue) - static_cast<long long>(rvalue),
                        resultType,
                        result.isConstexpr);
                else
                    result.value = makeVarValue(lvalue - rvalue);
                break;
            case Operator::MUL:
                if constexpr (std::is_integral_v<T>)
                    return handleIntegerResult(static_cast<long long>(lvalue) * static_cast<long long>(rvalue),
                        resultType,
                        result.isConstexpr);
                else
                    result.value = makeVarValue(lvalue * rvalue);
                break;
            case Operator::DIV:
                if constexpr (std::is_integral_v<T>)
                    return handleIntegerResult(static_cast<long long>(lvalue) / static_cast<long long>(rvalue),
                        resultType,
                        result.isConstexpr);
                else
                    result.value = makeVarValue(lvalue / rvalue);
                break;
            case Operator::MOD:
                if constexpr (std::is_integral_v<T>)
                    return handleIntegerResult(static_cast<long long>(lvalue) % static_cast<long long>(rvalue),
                        resultType,
                        result.isConstexpr);
                break;
            case Operator::GT: result.value = makeVarValue(lvalue > rvalue); break;
            case Operator::GE: result.value = makeVarValue(lvalue >= rvalue); break;
            case Operator::LT: result.value = makeVarValue(lvalue < rvalue); break;
            case Operator::LE: result.value = makeVarValue(lvalue <= rvalue); break;
            case Operator::EQ: result.value = makeVarValue(lvalue == rvalue); break;
            case Operator::NEQ: result.value = makeVarValue(lvalue != rvalue); break;
            case Operator::BITOR:
                if constexpr (std::is_integral_v<T>) result.value = makeVarValue(lvalue | rvalue);
                break;
            case Operator::BITAND:
                if constexpr (std::is_integral_v<T>) result.value = makeVarValue(lvalue & rvalue);
                break;
            case Operator::AND: result.value = makeVarValue(lvalue && rvalue); break;
            case Operator::OR: result.value = makeVarValue(lvalue || rvalue); break;
            case Operator::ASSIGN: result.value = makeVarValue(rvalue); break;
            default:
                errors.push_back("Invalid binary operator: " + toString(op) + " at line " + std::to_string(lineNum));
                result.value       = VarValue();
                result.value.type  = voidType;
                result.isConstexpr = false;
                return result;
        }

        return result;
    }

    static ExprValue dispatchUnaryOp(Type_t kind, const ExprValue& operand, Operator op, Type* resultType,
        std::vector<std::string>& errors, int lineNum, bool& hasError)
    {
        switch (kind)
        {
            case Type_t::BOOL:
            case Type_t::INT: return performUnaryOp<int>(operand, op, resultType, errors, lineNum, hasError);
            case Type_t::LL: return performUnaryOp<long long>(operand, op, resultType, errors, lineNum, hasError);
            case Type_t::FLOAT: return performUnaryOp<float>(operand, op, resultType, errors, lineNum, hasError);
            default:
                ExprValue result;
                result.value       = VarValue();
                result.value.type  = voidType;
                result.isConstexpr = false;
                hasError           = true;
                return result;
        }
    }

    static ExprValue dispatchBinaryOp(Type_t kind, const ExprValue& lhs, const ExprValue& rhs, Operator op,
        Type* resultType, std::vector<std::string>& errors, int lineNum, bool& hasError)
    {
        switch (kind)
        {
            case Type_t::BOOL:
            case Type_t::INT: return performBinaryOp<int>(lhs, rhs, op, resultType, errors, lineNum, hasError);
            case Type_t::LL: return performBinaryOp<long long>(lhs, rhs, op, resultType, errors, lineNum, hasError);
            case Type_t::FLOAT: return performBinaryOp<float>(lhs, rhs, op, resultType, errors, lineNum, hasError);
            default:
                ExprValue result;
                result.value       = VarValue();
                result.value.type  = voidType;
                result.isConstexpr = false;
                hasError           = true;
                return result;
        }
    }

    ExprValue ASTChecker::typeInfer(const ExprValue& operand, Operator op, const Node& node, bool& hasError)
    {
        Type* operandType = operand.value.type;
        Type* resultType  = getResultType(operandType, op);

        return dispatchUnaryOp(operandType->getBaseType(), operand, op, resultType, errors, node.line_num, hasError);
    }

    ExprValue ASTChecker::typeInfer(
        const ExprValue& lhs, const ExprValue& rhs, Operator op, const Node& node, bool& hasError)
    {
        Type* promotedType = promoteType(lhs.value.type, rhs.value.type); // 二元隐式类型提升：float > ll > int/bool
        Type* resultType   = getResultType(promotedType, op);             // 再根据操作符决定最终结果类型（比较->bool 等）

        return dispatchBinaryOp(promotedType->getBaseType(), lhs, rhs, op, resultType, errors, node.line_num, hasError);
    }

    // 示例：const int a = 5; int b = a + 3.5 + !a;
    //   AST 结构（简化）：
    //     Decl a (const int, init=Literal 5 类型=int)
    //     Decl b (int, init=Binary(+)
    //         lhs = Binary(+, lhs=Identifier a 类型=int, rhs=Literal 3.5 类型=float)
    //         rhs = Unary(!, operand=Identifier a 类型=int)
    //     )
    //   类型推导：
    //     identifier a -> int（常量，但类型仍为 int）
    //     literal 3.5 -> float
    //     lhs Binary(+)：promoteType(int,float)=float，resultType=float
    //       dispatchBinaryOp 以 float 计算，结果类型 float
    //     rhs Unary(!)：operand int，getResultType -> bool，dispatchUnaryOp 以 int 求值，结果 bool
    //     顶层 Binary(+)：左 float，右 bool；promoteType(float,bool)=float，resultType=float
    //       bool 参与加法被提升为 float（先 bool->int，再 int->float），最终 b 的类型为 float（此实现中语义为 float），后端再根据声明 int b 可能触发类型检查/转换
}  // namespace FE::AST
