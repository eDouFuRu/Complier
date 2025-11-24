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
        DataType retTy = DataType::VOID;
        if (node.retType)
        {
            switch (node.retType->getBaseType())
            {
                case FE::AST::Type_t::INT:
                case FE::AST::Type_t::LL: retTy = DataType::I32; break;
                case FE::AST::Type_t::FLOAT: retTy = DataType::F32; break;
                default: retTy = DataType::VOID; break;
            }
        }

        // 先只收集参数类型，暂不分配寄存器（此时 curFunc 还未设置）
        std::vector<DataType> paramTypes;
        if (node.params)
        {
            for (auto* p : *node.params)
            {
                if (!p || !p->entry) continue;
                DataType aTy = DataType::I32;
                if (p->type)
                {
                    if (p->type->getTypeGroup() == FE::AST::TypeGroup::POINTER)
                        aTy = DataType::PTR;
                    else
                    {
                        switch (p->type->getBaseType())
                        {
                            case FE::AST::Type_t::INT:
                            case FE::AST::Type_t::LL: aTy = DataType::I32; break;
                            case FE::AST::Type_t::FLOAT: aTy = DataType::F32; break;
                            default: aTy = DataType::I32; break;
                        }
                    }
                }
                paramTypes.push_back(aTy);
            }
        }

        FuncDefInst::argList dummyArgs;  // 真正的寄存器稍后分配
        auto* funcDef = new FuncDefInst(retTy, node.entry->getName(), dummyArgs);
        auto* func    = new Function(funcDef);
        m->functions.emplace_back(func);

        enterFunc(func);
        auto* entryBlock = createBlock();
        enterBlock(entryBlock);

        // 现在 curFunc 已经就绪，可以安全分配参数寄存器
        paramPtrTab.clear();
        if (node.params)
        {
            size_t idx = 0;
            FuncDefInst::argList realArgs;
            auto                  itTy = paramTypes.begin();
            for (auto* p : *node.params)
            {
                if (!p || !p->entry) continue;
                DataType aTy = (itTy != paramTypes.end()) ? *itTy : DataType::I32;
                if (itTy != paramTypes.end()) ++itTy;

                size_t reg = getNewRegId();
                realArgs.emplace_back(aTy, getRegOperand(reg));
                name2reg.addSymbol(p->entry, reg);
                paramPtrTab[idx++] = (aTy == DataType::PTR);
            }
            funcDef->argRegs = realArgs;
        }

        if (node.body)
            apply(*this, *node.body, m);

        // 只有当前块没有终结指令时才补默认 ret
        if (curBlock)
        {
            auto& insts  = curBlock->insts;
            bool  needRet = true;
            if (!insts.empty())
            {
                auto* last = insts.back();
                if (last && last->isTerminator()) needRet = false;
            }
            if (needRet)
            {
                Instruction* term = nullptr;
                switch (retTy)
                {
                    case DataType::I32: term = createRetInst(0); break;
                    case DataType::F32: term = createRetInst(0.0f); break;
                    default: term = createRetInst(); break;
                }
                insert(term);
            }
        }

        exitBlock();
        exitFunc();
    }

    void ASTCodeGen::visit(FE::AST::VarDeclStmt& node, Module* m)
    {
        (void)m;
        if (!node.decl) return;
        apply(*this, *node.decl, m);
    }

    void ASTCodeGen::visit(FE::AST::BlockStmt& node, Module* m)
    {
        (void)m;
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
        Instruction* inst = nullptr;
        // 简化处理：假定返回表达式已是正确类型
        if (!node.retExpr)
        {
            inst = createRetInst();
        }
        else
        {
            auto* expr = node.retExpr;
            apply(*this, *expr, m);
            size_t reg = getMaxReg();
            DataType rt = DataType::I32;
            if (expr->attr.val.value.type)
            {
                switch (expr->attr.val.value.type->getBaseType())
                {
                    case FE::AST::Type_t::INT:
                    case FE::AST::Type_t::LL: rt = DataType::I32; break;
                    case FE::AST::Type_t::FLOAT: rt = DataType::F32; break;
                    default: rt = DataType::VOID; break;
                }
            }
            inst = createRetInst(rt, reg);
        }
        insert(inst);
    }

    void ASTCodeGen::visit(FE::AST::WhileStmt& node, Module* m)
    {
        // while: 创建 cond/body/end 三个基本块
        auto* func      = curFunc;
        auto* condBlock = createBlock();
        auto* bodyBlock = createBlock();
        auto* endBlock  = createBlock();

        // 跳到条件块
        insert(createBranchInst(condBlock->blockId));

        // 条件块
        enterBlock(condBlock);
        if (node.cond)
        {
            apply(*this, *node.cond, m);
            size_t condReg = getMaxReg();

            // 若条件不是 i1，统一转成 (cond != 0) 作为 i1
            auto*  t  = node.cond->attr.val.value.type;
            bool   isBool = (t && t->getBaseType() == FE::AST::Type_t::BOOL);
            if (!isBool)
            {
                size_t boolReg = getNewRegId();
                insert(createIcmpInst_ImmeRight(ICmpOp::NE, condReg, 0, boolReg));
                condReg = boolReg;
            }

            insert(createBranchInst(condReg, bodyBlock->blockId, endBlock->blockId));
        }
        else
        {
            // 无条件 true
            insert(createBranchInst(bodyBlock->blockId));
        }

        // 循环体
        loopStack.push_back({condBlock->blockId, endBlock->blockId});
        enterBlock(bodyBlock);
        if (node.body) apply(*this, *node.body, m);
        // 体结束后回到条件块
        insert(createBranchInst(condBlock->blockId));
        loopStack.pop_back();

        // 结束块
        enterBlock(endBlock);
        (void)func;
    }

    void ASTCodeGen::visit(FE::AST::IfStmt& node, Module* m)
    {
        auto* thenBlock = createBlock();
        auto* elseBlock = createBlock();
        auto* endBlock  = createBlock();

        // 先生成条件表达式
        if (node.cond)
        {
            apply(*this, *node.cond, m);
            size_t condReg = getMaxReg();

            auto* t      = node.cond->attr.val.value.type;
            bool  isBool = (t && t->getBaseType() == FE::AST::Type_t::BOOL);
            if (!isBool)
            {
                size_t boolReg = getNewRegId();
                insert(createIcmpInst_ImmeRight(ICmpOp::NE, condReg, 0, boolReg));
                condReg = boolReg;
            }

            insert(createBranchInst(condReg, thenBlock->blockId,
                                    (node.elseStmt ? elseBlock->blockId : endBlock->blockId)));
        }

        // then 分支
        enterBlock(thenBlock);
        if (node.thenStmt) apply(*this, *node.thenStmt, m);
        insert(createBranchInst(endBlock->blockId));

        // else 分支
        if (node.elseStmt)
        {
            enterBlock(elseBlock);
            apply(*this, *node.elseStmt, m);
            insert(createBranchInst(endBlock->blockId));
        }

        // 结束块
        enterBlock(endBlock);
    }

    void ASTCodeGen::visit(FE::AST::BreakStmt& node, Module* m)
    {
        (void)node;
        (void)m;
        if (loopStack.empty()) return;
        auto  info = loopStack.back();
        auto* br   = createBranchInst(info.endLabel);
        insert(br);
    }

    void ASTCodeGen::visit(FE::AST::ContinueStmt& node, Module* m)
    {
        (void)node;
        (void)m;
        if (loopStack.empty()) return;
        auto  info = loopStack.back();
        auto* br   = createBranchInst(info.condLabel);
        insert(br);
    }

    void ASTCodeGen::visit(FE::AST::ForStmt& node, Module* m)
    {
        // for(init; cond; step) body;
        if (node.init) apply(*this, *node.init, m);

        auto* condBlock = createBlock();
        auto* bodyBlock = createBlock();
        auto* stepBlock = createBlock();
        auto* endBlock  = createBlock();

        insert(createBranchInst(condBlock->blockId));

        enterBlock(condBlock);
        if (node.cond)
        {
            apply(*this, *node.cond, m);
            size_t condReg = getMaxReg();

            auto* t      = node.cond->attr.val.value.type;
            bool  isBool = (t && t->getBaseType() == FE::AST::Type_t::BOOL);
            if (!isBool)
            {
                size_t boolReg = getNewRegId();
                insert(createIcmpInst_ImmeRight(ICmpOp::NE, condReg, 0, boolReg));
                condReg = boolReg;
            }

            insert(createBranchInst(condReg, bodyBlock->blockId, endBlock->blockId));
        }
        else
        {
            insert(createBranchInst(bodyBlock->blockId));
        }

        loopStack.push_back({condBlock->blockId, endBlock->blockId});

        enterBlock(bodyBlock);
        if (node.body) apply(*this, *node.body, m);
        insert(createBranchInst(stepBlock->blockId));

        enterBlock(stepBlock);
        if (node.step) apply(*this, *node.step, m);
        insert(createBranchInst(condBlock->blockId));

        loopStack.pop_back();

        enterBlock(endBlock);
    }
}  // namespace ME
