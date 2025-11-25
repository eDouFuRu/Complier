#include <frontend/ast/visitor/sementic_check/ast_checker.h>
#include <debug.h>

namespace FE::AST
{
    size_t ASTChecker::calcArraySize(const std::vector<int>& dims) const
    {
        if (dims.empty()) return 1;
        size_t total = 1;
        for (int dim : dims)
        {
            if (dim <= 0) return 0;
            total *= static_cast<size_t>(dim);
        }
        return total;
    }

    VarValue ASTChecker::makeZeroValue(Type* type) const
    {
        if (!type) return VarValue(0);
        switch (type->getBaseType())
        {
            case Type_t::FLOAT: return VarValue(0.0f);
            case Type_t::BOOL: return VarValue(0);
            case Type_t::INT:
            case Type_t::LL:
            default: return VarValue(0);
        }
    }

    VarValue ASTChecker::convertConstValue(const ExprValue& expr, Type* targetType) const
    {
        if (!targetType) return VarValue(0);
        switch (targetType->getBaseType())
        {
            case Type_t::FLOAT: return VarValue(expr.value.getFloat());
            case Type_t::BOOL: return VarValue(expr.value.getBool());
            case Type_t::INT:
            case Type_t::LL:
            default: return VarValue(expr.value.getInt());
        }
    }

    void ASTChecker::flattenInitializer(InitDecl* init, std::vector<Initializer*>& leaves) const
    {
        if (!init) return;
        if (auto* single = dynamic_cast<Initializer*>(init))
        {
            leaves.push_back(single);
            return;
        }
        if (auto* list = dynamic_cast<InitializerList*>(init))
        {
            if (!list->init_list) return;
            for (auto* child : *list->init_list) flattenInitializer(child, leaves);
        }
    }

    bool ASTChecker::finalizeFlexibleArrayDim(
        VarAttr& attr, size_t initializerCount, const std::string& name, bool hasInitializer)
    {
        if (attr.arrayDims.empty() || attr.arrayDims.front() != -1) return true;
        if (!hasInitializer || initializerCount == 0)
        {
            errors.push_back("Array '" + name + "' with unspecified size requires an initializer");
            return false;
        }

        size_t stride = 1;
        for (size_t i = 1; i < attr.arrayDims.size(); ++i)
        {
            if (attr.arrayDims[i] <= 0)
            {
                errors.push_back("Invalid array dimension for '" + name + "'");
                return false;
            }
            stride *= static_cast<size_t>(attr.arrayDims[i]);
        }
        if (stride == 0) stride = 1;
        size_t firstDim = (initializerCount + stride - 1) / stride;
        if (firstDim == 0) firstDim = 1;
        attr.arrayDims.front() = static_cast<int>(firstDim);
        return true;
    }

    bool ASTChecker::buildConstInitList(Type* baseType, InitDecl* init, VarAttr& attr, const std::string& name)
    {
        std::vector<Initializer*> leaves;
        flattenInitializer(init, leaves);
        if (!finalizeFlexibleArrayDim(attr, leaves.size(), name, init != nullptr)) return false;

        std::vector<VarValue> values;
        bool                  ok = true;
        for (auto* leaf : leaves)
        {
            if (!leaf || !leaf->init_val || !leaf->init_val->attr.val.isConstexpr)
            {
                errors.push_back("Initializer for '" + name + "' must be a constant expression");
                ok = false;
                continue;
            }
            values.push_back(convertConstValue(leaf->init_val->attr.val, baseType));
        }
        if (!ok) return false;

        if (attr.arrayDims.empty())
        {
            attr.initList.clear();
            if (!values.empty())
            {
                attr.initList.push_back(values.front());
                if (values.size() > 1)
                {
                    errors.push_back("Too many initializers for scalar '" + name + "'");
                    return false;
                }
            }
            else
            {
                attr.initList.push_back(makeZeroValue(baseType));
            }
            return true;
        }

        size_t total = calcArraySize(attr.arrayDims);
        if (total == 0)
        {
            errors.push_back("Invalid array size for '" + name + "'");
            return false;
        }
        attr.initList.assign(total, makeZeroValue(baseType));
        size_t limit = values.size() < total ? values.size() : total;
        for (size_t i = 0; i < limit; ++i) attr.initList[i] = values[i];
        if (values.size() > total)
        {
            errors.push_back("Too many initializers for array '" + name + "'");
            return false;
        }
        return true;
    }

    bool ASTChecker::extractArrayDims(
        std::vector<ExprNode*>* dimExprs, VarAttr& attr, bool allowFirstUnsized, int lineNum)
    {
        attr.arrayDims.clear();
        if (!dimExprs || dimExprs->empty()) return true;

        bool ok = true;
        for (size_t idx = 0; idx < dimExprs->size(); ++idx)
        {
            auto* dimExpr = (*dimExprs)[idx];
            if (!dimExpr) continue;
            ok &= apply(*this, *dimExpr);
            if (!dimExpr->attr.val.isConstexpr)
            {
                errors.push_back("Array dimension must be a constant expression at line " + std::to_string(lineNum));
                return false;
            }

            int dimVal = dimExpr->attr.val.value.getInt();
            if (allowFirstUnsized && idx == 0 && dimVal < 0)
            {
                attr.arrayDims.push_back(-1);
                continue;
            }

            if (dimVal <= 0)
            {
                errors.push_back("Array dimension must be positive at line " + std::to_string(lineNum));
                return false;
            }

            attr.arrayDims.push_back(dimVal);
        }

        return ok;
    }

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

            if (node.init->singleInit && node.init->attr.val.value.type == voidType)
            {
                errors.push_back("Initializer has void type at line " + std::to_string(node.line_num));
                ok = false;
            }
        }

        if (auto* lval = dynamic_cast<LeftValExpr*>(node.lval))
        {
            auto* attr = symTable.getSymbol(lval->entry);
            if (attr)
            {
                if (!extractArrayDims(lval->indices, *attr, true, node.line_num)) ok = false;
                node.attr.varAttr = *attr;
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
        VarAttr* storedAttr = symTable.getSymbol(entry);
        if (storedAttr)
        {
            if (!extractArrayDims(node.dims, *storedAttr, true, node.line_num)) return false;
            node.attr.varAttr = *storedAttr;
        }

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

            bool needConstEval = node.isConstDecl || symTable.isGlobalScope();
            const std::string varName = entry ? entry->getName() : "";

            if (decl->init)
            {
                if (needConstEval)
                {
                    if (!buildConstInitList(node.type, decl->init, *storedAttr, varName)) ok = false;
                }
                else if (!storedAttr->arrayDims.empty() && storedAttr->arrayDims.front() == -1)
                {
                    std::vector<Initializer*> leaves;
                    flattenInitializer(decl->init, leaves);
                    if (!finalizeFlexibleArrayDim(*storedAttr, leaves.size(), varName, true)) ok = false;
                }
            }
            else
            {
                if (node.isConstDecl)
                {
                    errors.push_back("Const variable '" + varName + "' must have an initializer");
                    ok = false;
                }
                if (!storedAttr->arrayDims.empty() && storedAttr->arrayDims.front() == -1)
                {
                    errors.push_back("Array '" + varName + "' with unspecified size requires an initializer");
                    ok = false;
                }
            }

            decl->attr.varAttr = *storedAttr;

            if (symTable.isGlobalScope()) glbSymbols[entry] = *storedAttr;
        }

        return ok;
    }
}  // namespace FE::AST
