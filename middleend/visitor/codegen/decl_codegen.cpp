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
            auto              dims    = normalizeArrayDims(&varAttr); // 归一化维度：去掉不定长/非正首维，形如 [5][4][3]
            varAttr.arrayDims         = dims;

            if (!dims.empty())
                insertAllocaInst(baseDt, ptrReg, dims); // 局部数组：在入口块前插 alloca elemType [dims]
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
                    // 数组初始化：先 memset 0，再按初始化列表逐元素写入。
                    // 对于示例 int a[5][4][3] = {{{2,3},1}};
                    //   dims = {5,4,3}，totalElems = 5*4*3=60
                    //   emitArrayInitializer 按行主序线性游标 cursor 写：
                    //     blockStart=0, stride=4*3=12（每个第一维块），processed 追踪已填子块；
                    //     child list {{{2,3},1}} 先递归填 level=1 子块，stride=3（第二维），
                    //       在最内层 scalar emit：cursor 对应多维索引线性化 -> (0,0,0)=2, (0,0,1)=3, (0,0,2)=1，剩余元素保持 0。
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
