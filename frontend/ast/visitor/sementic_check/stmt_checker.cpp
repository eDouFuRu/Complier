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
        auto* entry = node.entry;

        if (funcDecls.find(entry) != funcDecls.end())
        {
            errors.emplace_back("redefinition of function '" + entry->getName() + "'");
            return false;
        }

        funcDecls[entry] = &node;
        if (entry->getName() == "main") mainExists = true;

        // 进入函数作用域
        symTable.enterScope();
        curFuncRetType = node.retType;
        funcHasReturn  = false;

        bool res = true;

        // 处理形参
        if (node.params)
        {
            for (auto* p : *node.params)
            {
                if (!p) continue;
                res &= apply(*this, *p);
            }
        }

        // 处理函数体
        if (node.body)
        {
            res &= apply(*this, *node.body);
        }

        symTable.exitScope();

        // main 函数必须返回 int
        if (entry->getName() == "main" && node.retType != intType)
        {
            errors.emplace_back("main function must return int");
            res = false;
        }

        return res;
    }

    bool ASTChecker::visit(VarDeclStmt& node)
    {
        if (!node.decl) return true;
        return apply(*this, *node.decl);
    }

    bool ASTChecker::visit(BlockStmt& node)
    {
        symTable.enterScope();
        bool res = true;
        if (node.stmts)
        {
            for (auto* s : *node.stmts)
            {
                if (!s) continue;
                res &= apply(*this, *s);
            }
        }
        symTable.exitScope();
        return res;
    }

    bool ASTChecker::visit(ReturnStmt& node)
    {
        funcHasReturn = true;

        if (!node.retExpr)
        {
            if (curFuncRetType != voidType)
            {
                errors.emplace_back("non-void function must return a value");
                return false;
            }
            return true;
        }

        bool res = apply(*this, *node.retExpr);
        if (!res) return false;

        Type* retTy = node.retExpr->attr.val.value.type;
        if (curFuncRetType == voidType)
        {
            errors.emplace_back("void function should not return a value");
            return false;
        }

        if (retTy && curFuncRetType && retTy->getBaseType() != curFuncRetType->getBaseType())
        {
            errors.emplace_back("return type mismatch");
            return false;
        }

        return true;
    }

    bool ASTChecker::visit(WhileStmt& node)
    {
        bool res = true;
        if (node.cond)
        {
            res &= apply(*this, *node.cond);
            if (node.cond->attr.val.value.type == voidType)
            {
                errors.emplace_back("while condition has void type");
                res = false;
            }
        }

        ++loopDepth;
        if (node.body) res &= apply(*this, *node.body);
        --loopDepth;
        return res;
    }

    bool ASTChecker::visit(IfStmt& node)
    {
        bool res = true;
        if (node.cond)
        {
            res &= apply(*this, *node.cond);
            if (node.cond->attr.val.value.type == voidType)
            {
                errors.emplace_back("if condition has void type");
                res = false;
            }
        }

        if (node.thenStmt) res &= apply(*this, *node.thenStmt);
        if (node.elseStmt) res &= apply(*this, *node.elseStmt);
        return res;
    }

    bool ASTChecker::visit(BreakStmt& node)
    {
        (void)node;
        if (loopDepth == 0)
        {
            errors.emplace_back("break statement not within loop");
            return false;
        }
        return true;
    }

    bool ASTChecker::visit(ContinueStmt& node)
    {
        (void)node;
        if (loopDepth == 0)
        {
            errors.emplace_back("continue statement not within loop");
            return false;
        }
        return true;
    }

    bool ASTChecker::visit(ForStmt& node)
    {
        bool res = true;
        symTable.enterScope();

        if (node.init) res &= apply(*this, *node.init);
        if (node.cond)
        {
            res &= apply(*this, *node.cond);
            if (node.cond->attr.val.value.type == voidType)
            {
                errors.emplace_back("for condition has void type");
                res = false;
            }
        }

        ++loopDepth;
        if (node.body) res &= apply(*this, *node.body);
        --loopDepth;

        if (node.step) res &= apply(*this, *node.step);

        symTable.exitScope();
        return res;
    }
}  // namespace FE::AST
