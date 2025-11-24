#include <frontend/ast/visitor/sementic_check/ast_checker.h>
#include <debug.h>

namespace FE::AST
{
    bool ASTChecker::visit(LeftValExpr& node)
    {
        auto* attr = symTable.getSymbol(node.entry);
        if (!attr)
        {
            errors.emplace_back("use of undeclared identifier '" + node.entry->getName() + "'");
            node.attr.val.value.type = voidType;
            node.attr.val.isConstexpr = false;
            return false;
        }

        Type* ty = attr->type;

        // 处理数组下标：这里只做维度数量检查，元素类型仍按基础类型处理
        if (node.indices && !node.indices->empty())
        {
            for (auto* idx : *node.indices)
            {
                if (!idx) continue;
                bool ok = apply(*this, *idx);
                if (!ok) return false;
                if (!idx->attr.val.value.type ||
                    idx->attr.val.value.type->getBaseType() != Type_t::INT)
                {
                    errors.emplace_back("array index must be int");
                    return false;
                }
            }
        }

        node.attr.val.value.type = ty;
        node.attr.val.isConstexpr = false;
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
        bool res = apply(*this, *node.expr);
        if (!res) return false;

        bool      hasError = false;
        ExprValue ev       = typeInfer(node.expr->attr.val, node.op, node, hasError);
        if (hasError)
        {
            errors.emplace_back("invalid operand to unary expression");
            return false;
        }
        node.attr.val = ev;
        return true;
    }

    bool ASTChecker::visit(BinaryExpr& node)
    {
        bool res = apply(*this, *node.lhs);
        res &= apply(*this, *node.rhs);
        if (!res) return false;

        bool hasError = false;
        auto ev       = typeInfer(node.lhs->attr.val, node.rhs->attr.val, node.op, node, hasError);

        if (hasError)
        {
            errors.emplace_back("invalid operands to binary expression");
            return false;
        }

        // 额外：检查除以常量0
        if (node.op == Operator::DIV || node.op == Operator::MOD)
        {
            if (node.rhs->attr.val.isConstexpr &&
                node.rhs->attr.val.value.type &&
                (node.rhs->attr.val.value.type->getBaseType() == Type_t::INT ||
                    node.rhs->attr.val.value.type->getBaseType() == Type_t::LL) &&
                node.rhs->attr.val.getInt() == 0)
            {
                errors.emplace_back("division by constant zero");
                hasError = true;
            }
        }

        if (hasError) return false;
        node.attr.val = ev;
        return true;
    }

    bool ASTChecker::visit(CallExpr& node)
    {
        auto it = funcDecls.find(node.func);
        if (it == funcDecls.end())
        {
            errors.emplace_back("call to undeclared function '" + node.func->getName() + "'");
            node.attr.val.value.type = voidType;
            node.attr.val.isConstexpr = false;
            return false;
        }

        FuncDeclStmt* decl = it->second;
        size_t        paramCnt = decl->params ? decl->params->size() : 0;
        size_t        argCnt   = node.args ? node.args->size() : 0;
        bool          res      = true;

        if (paramCnt != argCnt)
        {
            errors.emplace_back("function '" + node.func->getName() + "' called with wrong number of arguments");
            res = false;
        }

        if (node.args)
        {
            for (size_t i = 0; i < node.args->size(); ++i)
            {
                auto* arg = (*node.args)[i];
                if (!arg) continue;
                res &= apply(*this, *arg);
                if (!decl->params || i >= decl->params->size()) continue;
                Type* expect = (*decl->params)[i]->attr.val.value.type;
                Type* actual = arg->attr.val.value.type;
                if (expect && actual && expect->getBaseType() != actual->getBaseType())
                {
                    errors.emplace_back("argument type mismatch when calling '" + node.func->getName() + "'");
                    res = false;
                }
            }
        }

        node.attr.val.value.type = decl->retType;
        node.attr.val.isConstexpr = false;
        return res;
    }

    bool ASTChecker::visit(CommaExpr& node)
    {
        if (!node.exprs || node.exprs->empty()) return true;

        bool res = true;
        for (auto* e : *node.exprs)
        {
            if (!e) continue;
            res &= apply(*this, *e);
            node.attr.val = e->attr.val;
        }
        return res;
    }
}  // namespace FE::AST
