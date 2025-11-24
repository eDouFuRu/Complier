#include <middleend/visitor/codegen/ast_codegen.h>
#include <debug.h>

namespace ME
{
    void ASTCodeGen::visit(FE::AST::Initializer& node, Module* m)
    {
        // 标量初始化器：就是一个表达式，生成其值即可
        (void)m;
        if (!node.init_val) return;
        apply(*this, *node.init_val, m);
    }
    void ASTCodeGen::visit(FE::AST::InitializerList& node, Module* m)
    {
        // 数组初始化列表：依序生成每个子初始化器的 IR
        (void)m;
        if (!node.init_list) return;
        for (auto* init : *node.init_list)
        {
            if (!init) continue;
            apply(*this, *init, m);
        }
    }
    void ASTCodeGen::visit(FE::AST::VarDeclarator& node, Module* m)
    {
        (void)node;
        (void)m;
        // VarDeclarator 在 VarDeclaration 中统一处理，这里不生成 IR
    }

    void ASTCodeGen::visit(FE::AST::ParamDeclarator& node, Module* m)
    {
        (void)node;
        (void)m;
        // 函数参数在 FuncDeclStmt 中统一处理，这里不生成 IR
    }

    void ASTCodeGen::visit(FE::AST::VarDeclaration& node, Module* m)
    {
        (void)m;
        if (!node.decls) return;

        for (auto* decl : *node.decls)
        {
            if (!decl || !decl->lval) continue;
            auto* lval = dynamic_cast<FE::AST::LeftValExpr*>(decl->lval);
            if (!lval || !lval->entry) continue;

            // 当前只实现标量局部变量：为其分配 alloca
            DataType dt = DataType::I32;
            if (node.type)
            {
                switch (node.type->getBaseType())
                {
                    case FE::AST::Type_t::INT:
                    case FE::AST::Type_t::LL: dt = DataType::I32; break;
                    case FE::AST::Type_t::FLOAT: dt = DataType::F32; break;
                    default: dt = DataType::I32; break;
                }
            }

            size_t ptrReg = getNewRegId();
            auto*  alloca = createAllocaInst(dt, ptrReg);
            insert(alloca);
            name2reg.addSymbol(lval->entry, ptrReg);

            // 可选初始化表达式：decl->init
            if (decl->init)
            {
                apply(*this, *decl->init, m);
                size_t valReg = getMaxReg();
                auto*  st     = createStoreInst(dt, valReg, getRegOperand(ptrReg));
                insert(st);
            }
        }
    }
}  // namespace ME
