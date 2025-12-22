#include <frontend/ast/visitor/sementic_check/ast_checker.h>
#include <debug.h>

namespace FE::AST
{
    bool ASTChecker::visit(LeftValExpr& node)
    {
        Entry* entry = node.entry;
        auto*  attr  = symTable.getSymbol(entry);
        if (!attr)
        {
            errors.push_back("Use of undeclared variable '" + entry->getName() + "'");
            node.attr.val.value.type  = voidType;
            node.attr.val.isConstexpr = false;
            return false;
        }

        Type* resolvedType = attr->type;
        size_t indexCount = (node.indices) ? node.indices->size() : 0;
        size_t remaining  = indexCount;
        while (remaining > 0 && resolvedType && resolvedType->getTypeGroup() == TypeGroup::POINTER)
        {
            auto* ptrType = dynamic_cast<PtrType*>(resolvedType);
            if (!ptrType || ptrType->base == resolvedType) break;
            resolvedType = ptrType->base;
            --remaining;
        }
        node.attr.val.value.type = resolvedType ? resolvedType : attr->type;
        bool isScalar            = attr->arrayDims.empty();
        node.attr.val.isConstexpr = isScalar && attr->isConstDecl && !attr->initList.empty();
        if (node.attr.val.isConstexpr) node.attr.val.value = attr->initList.front();

        return true;
    }

    bool ASTChecker::visit(LiteralExpr& node)
    {
        // 示例实现：字面量表达式的语义检查
        // 字面量总是编译期常量，直接设置属性
        node.attr.val.isConstexpr = true;
        node.attr.val.value       = node.literal;
        return true;
    }

    bool ASTChecker::visit(UnaryExpr& node)
    {
        bool ok = apply(*this, *node.expr);
        if (!ok) return false;

        Type* operandType = node.expr->attr.val.value.type;
        if (!operandType || operandType == voidType)
        {
            errors.push_back("Unary operator applied to void operand at line " + std::to_string(node.line_num));
            return false;
        }

        bool      hasError = false;
        ExprValue ev       = typeInfer(node.expr->attr.val, node.op, node, hasError);
        node.attr.val      = ev;

        if (hasError)
        {
            errors.push_back("Invalid unary expression at line " + std::to_string(node.line_num));
            return false;
        }

        return true;
    }

    bool ASTChecker::visit(BinaryExpr& node)
    {
        bool ok = true;
        ok &= apply(*this, *node.lhs);
        ok &= apply(*this, *node.rhs);
        if (!ok) return false;

        auto* lhsType = node.lhs->attr.val.value.type;
        auto* rhsType = node.rhs->attr.val.value.type;

        // 赋值单独处理：左边必须是 LeftValExpr
        if (node.op == Operator::ASSIGN)
        {
            auto* lhsLval = dynamic_cast<LeftValExpr*>(node.lhs);
            if (!lhsLval)
            {
                errors.push_back("Left-hand side of assignment is not assignable at line " +
                    std::to_string(node.line_num));
                return false;
            }
            if (!rhsType || rhsType == voidType)
            {
                errors.push_back("Right-hand side of assignment has void type at line " +
                    std::to_string(node.line_num));
                return false;
            }
        }

        if ((node.op != Operator::ASSIGN) &&
            ((lhsType && lhsType == voidType) || (rhsType && rhsType == voidType)))
        {
            errors.push_back("Binary operator applied to void operand at line " + std::to_string(node.line_num));
            return false;
        }

        bool      hasError = false;
        ExprValue ev       = typeInfer(node.lhs->attr.val, node.rhs->attr.val, node.op, node, hasError);
        node.attr.val      = ev;

        if (hasError)
        {
            errors.push_back("Invalid binary expression at line " + std::to_string(node.line_num));
            return false;
        }

        return true;
    }

    bool ASTChecker::visit(CallExpr& node)
    {
        auto* entry = node.func;
        auto  it    = funcDecls.find(entry); // 先查 funcDecls，确保函数在符号表/库函数表中有声明
        if (it == funcDecls.end())
        {
            errors.push_back("Call to undefined function '" + entry->getName() + "'");
            node.attr.val.value.type  = voidType;
            node.attr.val.isConstexpr = false;
            return false;
        }

        FuncDeclStmt* decl = it->second;
        size_t        expect = decl->params ? decl->params->size() : 0;
        size_t        actual = node.args ? node.args->size() : 0;
        bool          ok     = true; // 根据已注册原型对比实参与形参数量

        if (expect != actual)
        {
            errors.push_back("Function '" + entry->getName() + "' expects " + std::to_string(expect) +
                " arguments but " + std::to_string(actual) + " provided");
            ok = false;
        }

        if (node.args)
        {
            for (size_t idx = 0; idx < node.args->size(); ++idx)
            {
                auto* arg = (*node.args)[idx];
                if (!arg) continue;
                ok &= apply(*this, *arg); // 递归检查每个实参表达式

                Type* argType = arg->attr.val.value.type;
                if (!argType || argType == voidType)
                {
                    errors.push_back("Argument " + std::to_string(idx + 1) + " of function '" + entry->getName() +
                        "' has void type"); // 拒绝 void 实参，防止非法库函数调用
                    ok = false;
                }
            }
        }

        node.attr.val.value.type  = decl->retType; // 将返回类型写回，后续类型传播依赖库函数原型
        node.attr.val.isConstexpr = false;
        return ok;
    }

    bool ASTChecker::visit(CommaExpr& node)
    {
        bool ok = true;
        if (!node.exprs || node.exprs->empty()) return true;

        for (auto* e : *node.exprs)
        {
            if (!e) continue;
            ok &= apply(*this, *e);
        }

        ExprNode* last = node.exprs->back();
        if (last) node.attr.val = last->attr.val;
        return ok;
    }
}  // namespace FE::AST
