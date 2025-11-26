#include <middleend/visitor/codegen/ast_codegen.h>

namespace ME
{
    struct LoopInfo
    {
        size_t condLabel;
        size_t endLabel;
    };

    static std::vector<LoopInfo> loopStack;
    void ASTCodeGen::visit(FE::AST::ExprStmt& node, Module* m)
    {
        if (!node.expr) return;
        apply(*this, *node.expr, m);
    }

    void ASTCodeGen::visit(FE::AST::FuncDeclStmt& node, Module* m)
    {
        DataType retT = convert(node.retType);
        FuncDefInst::argList argRegs;
        std::vector<size_t>  argValueRegs;

        auto*       funcDef = new FuncDefInst(retT, node.entry->getName());
        Function*   func    = new Function(funcDef);
        auto        paramIt = funcParams.find(node.entry);
        m->functions.emplace_back(func);
        enterFunc(func);

        if (paramIt != funcParams.end())
        {
            for (const auto& paramInfo : paramIt->second)
            {
                DataType pt  = convert(paramInfo.type);
                size_t   reg = getNewRegId();
                argRegs.emplace_back(pt, getRegOperand(reg));
                argValueRegs.push_back(reg);
            }
            funcDef->argRegs = argRegs;
        }
        // 建立入口块
        Block* entry = createBlock();
        setFuncEntry(entry);
        enterBlock(entry);
        name2reg.enterScope();
        // 形参分配 alloca 并存储传入寄存器
        if (paramIt != funcParams.end())
        {
            size_t idx = 0;
            for (const auto& paramInfo : paramIt->second)
            {
                DataType pt = convert(paramInfo.type);
                size_t   ptrReg = getNewRegId();
                insertAllocaInst(pt, ptrReg);
                if (paramInfo.entry)
                {
                    name2reg.addSymbol(paramInfo.entry, ptrReg);
                    FE::AST::VarAttr attr = (node.params && idx < node.params->size() && (*node.params)[idx])
                                                ? (*node.params)[idx]->attr.varAttr
                                                : FE::AST::VarAttr(paramInfo.type);
                    attr.type = paramInfo.type;
                    auto dims = attr.arrayDims;
                    while (!dims.empty() && dims.front() <= 0) dims.erase(dims.begin());
                    attr.arrayDims = dims;
                    name2reg.setSymbolAttr(paramInfo.entry, attr);
                }
                if (idx < argValueRegs.size()) insert(createStoreInst(pt, argValueRegs[idx], getRegOperand(ptrReg)));
                ++idx;
            }
        }
        // 函数体
        if (node.body) apply(*this, *node.body, m);
        // 如果最后一个块没有 terminator，补齐默认 ret
        if (blockNeedsTerminator(curBlock))
        {
            if (retT == DataType::VOID)
                insert(createRetInst());
            else if (retT == DataType::F32)
                insert(createRetInst(0.0f));
            else
                insert(createRetInst(0));
        }
        name2reg.exitScope();
        exitBlock();
        exitFunc();
    }

    void ASTCodeGen::visit(FE::AST::VarDeclStmt& node, Module* m)
    {
        // 全局已在 Root 中处理；函数体内委托给 VarDeclaration
        if (!node.decl) return;
        apply(*this, *node.decl, m);
    }

    void ASTCodeGen::visit(FE::AST::BlockStmt& node, Module* m)
    {
        name2reg.enterScope();
        if (node.stmts)
        {
            for (auto* s : *node.stmts)
            {
                if (!s) continue;
                apply(*this, *s, m);
            }
        }
        name2reg.exitScope();
    }

    void ASTCodeGen::visit(FE::AST::ReturnStmt& node, Module* m)
    {
        (void)m;
        DataType retT = curFunc->funcDef->retType;
        if (!node.retExpr)
        {
            insert(createRetInst());
            return;
        }
        apply(*this, *node.retExpr, m);
        size_t exprReg = getMaxReg();
        DataType exprT = convert(node.retExpr->attr.val.value.type);
        if (exprT != retT && retT != DataType::VOID)
        {
            auto insts = createTypeConvertInst(exprT, retT, exprReg);
            for (auto* inst : insts) insert(inst);
            exprReg = getMaxReg();
        }
        if (retT == DataType::VOID)
            insert(createRetInst());
        else
            insert(createRetInst(retT, exprReg));
    }

    void ASTCodeGen::visit(FE::AST::WhileStmt& node, Module* m)
    {
        (void)m;
        Block* condBlock = createBlock();
        Block* bodyBlock = createBlock();
        Block* endBlock  = createBlock();
        size_t condLabel = condBlock->blockId;
        size_t bodyLabel = bodyBlock->blockId;
        size_t endLabel  = endBlock->blockId;
        // 跳转到条件
        insert(createBranchInst(condLabel));
        // 条件块
        enterBlock(condLabel);
        apply(*this, *node.cond, m);
        size_t condReg = getMaxReg();
        DataType cTy   = convert(node.cond->attr.val.value.type);
        if (cTy != DataType::I1)
        {
            auto insts = createTypeConvertInst(cTy, DataType::I1, condReg);
            for (auto* inst : insts) insert(inst);
            condReg = getMaxReg();
        }
        insert(createBranchInst(condReg, bodyLabel, endLabel));
        // 循环标签记录
        pushLoopLabels(condLabel, endLabel);
        // 体块
        enterBlock(bodyLabel);
        if (node.body) apply(*this, *node.body, m);
        if (curBlock && blockNeedsTerminator(curBlock))
            insert(createBranchInst(condLabel));
        // 退出块
        enterBlock(endLabel);
        popLoopLabels();
    }

    void ASTCodeGen::visit(FE::AST::IfStmt& node, Module* m)
    {
        (void)m;
        Block* thenBlock = createBlock();
        Block* elseBlock = node.elseStmt ? createBlock() : nullptr;
        Block* endBlock  = createBlock();
        size_t thenLabel = thenBlock->blockId;
        size_t endLabel  = endBlock->blockId;
        size_t elseLabel = elseBlock ? elseBlock->blockId : endLabel;
        apply(*this, *node.cond, m);
        size_t condReg = getMaxReg();
        DataType cTy   = convert(node.cond->attr.val.value.type);
        if (cTy != DataType::I1)
        {
            auto insts = createTypeConvertInst(cTy, DataType::I1, condReg);
            for (auto* inst : insts) insert(inst);
            condReg = getMaxReg();
        }
        insert(createBranchInst(condReg, thenLabel, elseLabel));
        // then
        enterBlock(thenLabel);
        if (node.thenStmt) apply(*this, *node.thenStmt, m);
        if (blockNeedsTerminator(curBlock)) insert(createBranchInst(endLabel));
        // else
        if (elseBlock)
        {
            enterBlock(elseLabel);
            apply(*this, *node.elseStmt, m);
            if (blockNeedsTerminator(curBlock)) insert(createBranchInst(endLabel));
        }
        // end
        enterBlock(endLabel);
    }

    void ASTCodeGen::visit(FE::AST::BreakStmt& node, Module* m)
    {
        (void)node; (void)m;
        if (inLoop()) insert(createBranchInst(curLoopEnd()));
    }

    void ASTCodeGen::visit(FE::AST::ContinueStmt& node, Module* m)
    {
        (void)node; (void)m;
        if (inLoop()) insert(createBranchInst(curLoopStart()));
    }

    void ASTCodeGen::visit(FE::AST::ForStmt& node, Module* m)
    {
        (void)m;
        // init 在当前块执行
        if (node.init) apply(*this, *node.init, m);
        Block* condBlock = createBlock();
        Block* bodyBlock = createBlock();
        Block* stepBlock = createBlock();
        Block* endBlock  = createBlock();
        size_t condLabel = condBlock->blockId;
        size_t bodyLabel = bodyBlock->blockId;
        size_t stepLabel = stepBlock->blockId;
        size_t endLabel  = endBlock->blockId;
        insert(createBranchInst(condLabel));
        // 条件
        enterBlock(condLabel);
        if (node.cond)
        {
            apply(*this, *node.cond, m);
            size_t condReg = getMaxReg();
            DataType cTy   = convert(node.cond->attr.val.value.type);
            if (cTy != DataType::I1)
            {
                auto insts = createTypeConvertInst(cTy, DataType::I1, condReg);
                for (auto* inst : insts) insert(inst);
                condReg = getMaxReg();
            }
            insert(createBranchInst(condReg, bodyLabel, endLabel));
        }
        else
        {
            // 无条件进入 body
            insert(createBranchInst(bodyLabel));
        }
        pushLoopLabels(stepLabel, endLabel); // continue 跳 step，break 跳 end
        // body
        enterBlock(bodyLabel);
        if (node.body) apply(*this, *node.body, m);
        if (blockNeedsTerminator(curBlock)) insert(createBranchInst(stepLabel));
        // step
        enterBlock(stepLabel);
        if (node.step) apply(*this, *node.step, m);
        if (blockNeedsTerminator(curBlock)) insert(createBranchInst(condLabel));
        // end
        enterBlock(endLabel);
        popLoopLabels();
    }
}  // namespace ME
