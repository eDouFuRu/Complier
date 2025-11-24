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
        ASSERT(node.lval && "VarDeclarator with null lval");

        bool res = apply(*this, *node.lval);

        // lval.attr 已由 LeftValExpr 设置好类型信息
        if (node.init)
        {
            res &= apply(*this, *node.init);
        }

        return res;
    }

    bool ASTChecker::visit(ParamDeclarator& node)
    {
        using FE::Sym::Entry;

        VarAttr attr;
        attr.type       = node.type;
        attr.isConstDecl = false;
        attr.scopeLevel  = symTable.getScopeDepth();

        // 数组形参退化为指针类型
        if (node.dims && !node.dims->empty())
        {
            attr.type = TypeFactory::getPtrType(node.type);
        }

        auto* exist = symTable.getSymbol(node.entry);
        if (exist && exist->scopeLevel == attr.scopeLevel)
        {
            errors.emplace_back("redefinition of parameter '" + node.entry->getName() + "'");
            return false;
        }

        symTable.addSymbol(node.entry, attr);
        node.attr.val.value.type = attr.type;
        return true;
    }

    bool ASTChecker::visit(VarDeclaration& node)
    {
        bool res = true;

        if (!node.decls) return true;

        for (auto* decl : *node.decls)
        {
            if (!decl) continue;

            auto* lval = dynamic_cast<LeftValExpr*>(decl->lval);
            if (!lval)
            {
                errors.emplace_back("invalid declarator");
                res = false;
                continue;
            }

            VarAttr attr;
            attr.type        = node.type;
            attr.isConstDecl = node.isConstDecl;
            attr.scopeLevel  = symTable.getScopeDepth();

            // 数组维度
            if (lval->indices)
            {
                for (auto* dimExpr : *lval->indices)
                {
                    if (!dimExpr) continue;
                    bool ok = apply(*this, *dimExpr);
                    res &= ok;
                    if (!ok) continue;
                    if (!dimExpr->attr.val.value.type ||
                        dimExpr->attr.val.value.type->getBaseType() != Type_t::INT)
                    {
                        errors.emplace_back("array dimension must be int");
                        res = false;
                    }
                    else if (!dimExpr->attr.val.isConstexpr)
                    {
                        errors.emplace_back("array dimension must be constant expression");
                        res = false;
                    }
                    else
                    {
                        attr.arrayDims.push_back(dimExpr->attr.val.getInt());
                    }
                }
                attr.type = TypeFactory::getPtrType(node.type);
            }

            auto* exist = symTable.getSymbol(lval->entry);
            if (exist && exist->scopeLevel == attr.scopeLevel)
            {
                errors.emplace_back("redefinition of variable '" + lval->entry->getName() + "'");
                res = false;
                continue;
            }

            symTable.addSymbol(lval->entry, attr);
            if (symTable.isGlobalScope()) glbSymbols[lval->entry] = attr;

            if (decl->init)
            {
                res &= apply(*this, *decl->init);
            }
        }

        return res;
    }
}  // namespace FE::AST
