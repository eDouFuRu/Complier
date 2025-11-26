#include <frontend/ast/visitor/sementic_check/ast_checker.h>
#include <debug.h>

namespace FE::AST
{
    bool ASTChecker::visit(ExprStmt& node)
    {
        // 示例实现：表达式语句的语义检查
        // 空表达式直接通过，否则访问内部表达式
        if (!node.expr) return true;
        return apply(*this, *node.expr);
    }

    bool ASTChecker::visit(FuncDeclStmt& node)
    {
        Entry* entry = node.entry;

        if (funcDecls.find(entry) != funcDecls.end())
        {
            errors.push_back("Redefinition of function '" + entry->getName() + "'");
            return false;
        }

        funcDecls[entry] = &node;

        if (entry->getName() == "main") mainExists = true;

        curFuncRetType = node.retType;
        funcHasReturn  = false;

        symTable.enterScope();

        bool ok = true;
        auto& paramInfos = funcParams[entry];
        paramInfos.clear();
        if (node.params)
        {
            for (auto* p : *node.params)
            {
                if (!p) continue;
                ok &= apply(*this, *p);

                bool isArrayParam = (p->dims && !p->dims->empty());
                Type* paramType   = p->type;
                if (isArrayParam && paramType)
                    paramType = TypeFactory::getPtrType(paramType);
                bool isPtr = paramType && paramType->getTypeGroup() == TypeGroup::POINTER;
                paramInfos.emplace_back(p->entry, paramType, isPtr);
            }
        }

        if (node.body) ok &= apply(*this, *node.body);

        symTable.exitScope();

        return ok;
    }

    bool ASTChecker::visit(VarDeclStmt& node)
    {
        if (!node.decl) return true;
        return apply(*this, *node.decl);
    }

    bool ASTChecker::visit(BlockStmt& node)
    {
        symTable.enterScope();
        bool ok = true;
        if (node.stmts)
        {
            for (auto* s : *node.stmts)
            {
                if (!s) continue;
                ok &= apply(*this, *s);
            }
        }
        symTable.exitScope();
        return ok;
    }

    bool ASTChecker::visit(ReturnStmt& node)
    {
        funcHasReturn = true;

        if (!curFuncRetType) curFuncRetType = voidType;

        if (!node.retExpr)
        {
            if (curFuncRetType != voidType)
            {
                errors.push_back("Non-void function must return a value");
                return false;
            }
            return true;
        }

        if (curFuncRetType == voidType)
        {
            errors.push_back("Void function should not return a value at line " + std::to_string(node.line_num));
            return false;
        }

        bool ok = apply(*this, *node.retExpr);
        if (!ok) return false;

        Type* retExprType = node.retExpr->attr.val.value.type;
        if (!retExprType || retExprType == voidType)
        {
            errors.push_back("Return expression has void type at line " + std::to_string(node.line_num));
            return false;
        }
        return true;
    }

    bool ASTChecker::visit(WhileStmt& node)
    {
        bool ok = true;
        if (node.cond)
        {
            ok &= apply(*this, *node.cond);
            if (node.cond)
            {
                Type* condType = node.cond->attr.val.value.type;
                if (!condType || condType == voidType)
                {
                    errors.push_back("While condition has void type at line " +
                        std::to_string(node.cond->line_num));
                    ok = false;
                }
            }
        }

        ++loopDepth;
        if (node.body) ok &= apply(*this, *node.body);
        --loopDepth;

        return ok;
    }

    bool ASTChecker::visit(IfStmt& node)
    {
        bool ok = true;
        if (node.cond)
        {
            ok &= apply(*this, *node.cond);
            if (node.cond)
            {
                Type* condType = node.cond->attr.val.value.type;
                if (!condType || condType == voidType)
                {
                    errors.push_back("If condition has void type at line " +
                        std::to_string(node.cond->line_num));
                    ok = false;
                }
            }
        }
        if (node.thenStmt) ok &= apply(*this, *node.thenStmt);
        if (node.elseStmt) ok &= apply(*this, *node.elseStmt);
        return ok;
    }

    bool ASTChecker::visit(BreakStmt& node)
    {
        (void)node;
        if (loopDepth == 0)
        {
            errors.push_back("break statement not within loop");
            return false;
        }
        return true;
    }

    bool ASTChecker::visit(ContinueStmt& node)
    {
        (void)node;
        if (loopDepth == 0)
        {
            errors.push_back("continue statement not within loop");
            return false;
        }
        return true;
    }

    bool ASTChecker::visit(ForStmt& node)
    {
        bool ok = true;
        symTable.enterScope();
        if (node.init) ok &= apply(*this, *node.init);
        if (node.cond)
        {
            ok &= apply(*this, *node.cond);
            if (node.cond)
            {
                Type* condType = node.cond->attr.val.value.type;
                if (!condType || condType == voidType)
                {
                    errors.push_back("For condition has void type at line " +
                        std::to_string(node.cond->line_num));
                    ok = false;
                }
            }
        }

        ++loopDepth;
        if (node.body) ok &= apply(*this, *node.body);
        --loopDepth;

        if (node.step) ok &= apply(*this, *node.step);

        symTable.exitScope();
        return ok;
    }
}  // namespace FE::AST
