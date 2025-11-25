#include <middleend/visitor/codegen/ast_codegen.h>
#include <debug.h>

namespace ME
{
    void ASTCodeGen::visit(FE::AST::Initializer& node, Module* m)
    {
        (void)m;
        ERROR("Initializer should not appear here, at line %d", node.line_num);
    }
    void ASTCodeGen::visit(FE::AST::InitializerList& node, Module* m)
    {
        (void)m;
        ERROR("InitializerList should not appear here, at line %d", node.line_num);
    }
    void ASTCodeGen::visit(FE::AST::VarDeclarator& node, Module* m)
    {
        (void)m;
        ERROR("VarDeclarator should not appear here, at line %d", node.line_num);
    }
    void ASTCodeGen::visit(FE::AST::ParamDeclarator& node, Module* m)
    {
        (void)m;
        ERROR("ParamDeclarator should not appear here, at line %d", node.line_num);
    }

    void ASTCodeGen::visit(FE::AST::VarDeclaration& node, Module* m)
    {
        (void)m;
        // 仅在函数体内生成局部变量（全局已在 Root 中处理）
        if (!curFunc) return;
        if (!node.decls) return;
        DataType baseDt = convert(node.type);
        for (auto* decl : *node.decls)
        {
            if (!decl) continue;
            auto* lval = dynamic_cast<FE::AST::LeftValExpr*>(decl->lval);
            if (!lval) continue;
            size_t ptrReg = getNewRegId();
            FE::AST::VarAttr varAttr = decl->attr.varAttr;
            auto              dims    = normalizeArrayDims(&varAttr);
            varAttr.arrayDims         = dims;

            if (!dims.empty())
                insertAllocaInst(baseDt, ptrReg, dims);
            else
                insertAllocaInst(baseDt, ptrReg);

            if (lval->entry)
            {
                name2reg.addSymbol(lval->entry, ptrReg);
                name2reg.setSymbolAttr(lval->entry, varAttr);
            }

            Operand* ptrOp = getRegOperand(ptrReg);
            if (decl->init)
            {
                if (!dims.empty())
                {
                    storeArrayInitializer(decl->init, ptrOp, baseDt, dims, m);
                }
                else if (auto* initExpr = dynamic_cast<FE::AST::Initializer*>(decl->init))
                {
                    if (initExpr->init_val)
                    {
                        apply(*this, *initExpr->init_val, m);
                        size_t   initReg = getMaxReg();
                        DataType initDt  = convert(initExpr->init_val->attr.val.value.type);
                        if (initDt != baseDt)
                        {
                            auto insts = createTypeConvertInst(initDt, baseDt, initReg);
                            for (auto* inst : insts) insert(inst);
                            initReg = getMaxReg();
                        }
                        insert(createStoreInst(baseDt, initReg, ptrOp));
                    }
                }
            }
            else
            {
                if (!dims.empty())
                {
                    zeroInitializeMemory(ptrOp, baseDt, dims);
                }
                else
                {
                    size_t zeroReg = getNewRegId();
                    if (baseDt == DataType::F32)
                        insert(createArithmeticF32Inst_ImmeAll(Operator::FADD, 0.0f, 0.0f, zeroReg));
                    else
                        insert(createArithmeticI32Inst_ImmeAll(Operator::ADD, 0, 0, zeroReg));
                    insert(createStoreInst(baseDt, zeroReg, ptrOp));
                }
            }
        }
    }
}  // namespace ME
