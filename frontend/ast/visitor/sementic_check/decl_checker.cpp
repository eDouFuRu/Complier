#include <frontend/ast/visitor/sementic_check/ast_checker.h>
#include <debug.h>

namespace FE::AST
{
    bool ASTChecker::visit(Initializer& node)
    {
        // 示例实现：单个初始化器的语义检查
        // 1) 访问初始化值表达式
        // 2) 将子表达式的属性拷贝到当前节点
        ASSERT(node.init_val && "Null initializer value");
        bool res  = apply(*this, *node.init_val);
        node.attr = node.init_val->attr;
        return res;
    }

    bool ASTChecker::visit(InitializerList& node)
    {
        // 示例实现：初始化器列表的语义检查
        // 遍历列表中的每个初始化器并逐个访问
        if (!node.init_list) return true;
        bool res = true;
        for (auto* init : *(node.init_list))
        {
            if (!init) continue;
            res &= apply(*this, *init);
        }
        return res;
    }

    bool ASTChecker::visit(VarDeclarator& node)
    {
        bool ok = true;

        ASSERT(node.lval && "VarDeclarator without left value");
        ok &= apply(*this, *node.lval);

        node.attr.val.value.type  = node.lval->attr.val.value.type;
        node.attr.val.isConstexpr = false;

        if (node.init)
        {
            ok &= apply(*this, *node.init);

            if (node.init->attr.val.value.type == voidType)
            {
                errors.push_back("Initializer has void type at line " + std::to_string(node.line_num));
                ok = false;
            }
        }

        return ok;
    }

    bool ASTChecker::visit(ParamDeclarator& node)
    {
        Entry* entry = node.entry;

        VarAttr attr(node.type, false, symTable.getScopeDepth());
        auto*   exist = symTable.getSymbol(entry);
        if (exist && exist->scopeLevel == attr.scopeLevel)
        {
            errors.push_back("Redefinition of parameter '" + entry->getName() + "'");
            return false;
        }

        symTable.addSymbol(entry, attr);
        node.attr.val.value.type  = node.type;
        node.attr.val.isConstexpr = false;
        return true;
    }

    bool ASTChecker::visit(VarDeclaration& node)
    {
        bool ok = true;

        if (!node.decls) return true;

        for (auto* decl : *node.decls)
        {
            if (!decl) continue;

            Entry* entry = nullptr;
            if (auto* lval = dynamic_cast<LeftValExpr*>(decl->lval)) entry = lval->entry;

            VarAttr* storedAttr = nullptr;
            if (entry)
            {
                VarAttr attr(node.type, node.isConstDecl, symTable.getScopeDepth());
                auto*   exist = symTable.getSymbol(entry);
                if (exist && exist->scopeLevel == attr.scopeLevel)
                {
                    errors.push_back("Redefinition of variable '" + entry->getName() + "'");
                    ok = false;
                    continue;
                }

                symTable.addSymbol(entry, attr);
                storedAttr = symTable.getSymbol(entry);
            }

            ok &= apply(*this, *decl);

            if (!entry || !storedAttr) continue;

            if (node.isConstDecl)
            {
                if (!decl->init)
                {
                    errors.push_back("Const variable '" + entry->getName() + "' must have an initializer");
                    ok = false;
                }
                else if (auto* init = dynamic_cast<Initializer*>(decl->init))
                {
                    ExprNode* initExpr = init->init_val;
                    if (!initExpr || !initExpr->attr.val.isConstexpr)
                    {
                        errors.push_back("Const variable '" + entry->getName() +
                            "' must be initialized with a constant expression");
                        ok = false;
                    }
                    else
                    {
                        storedAttr->initList.clear();
                        storedAttr->initList.push_back(initExpr->attr.val.value);
                    }
                }
            }

            if (symTable.isGlobalScope()) glbSymbols[entry] = *storedAttr;
        }

        return ok;
    }
}  // namespace FE::AST
