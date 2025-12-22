#include <middleend/visitor/codegen/ast_codegen.h>

namespace ME
{
    void ASTCodeGen::visit(FE::AST::LeftValExpr& node, Module* m)
    {
        Operand* ptrOp = materializeLValuePtr(node, m);
        if (!ptrOp) return;
        lval2ptr[&node] = ptrOp;

        const auto* attr     = getVarAttr(node.entry);
        auto        dims     = normalizeArrayDims(attr);
        bool        hasIndex = node.indices && !node.indices->empty();
        bool        exprBasic = node.attr.val.value.type &&
                         node.attr.val.value.type->getTypeGroup() == FE::AST::TypeGroup::BASIC;
        bool        exprIsPointer = node.attr.val.value.type &&
                             node.attr.val.value.type->getTypeGroup() == FE::AST::TypeGroup::POINTER;
        bool attrBasic = false;
        bool attrIsPointer = false;
        if (attr)
        {
            auto* baseType = stripPointerType(attr->type);
            attrBasic      = baseType && baseType->getTypeGroup() == FE::AST::TypeGroup::BASIC;
            attrIsPointer  = attr->type && attr->type->getTypeGroup() == FE::AST::TypeGroup::POINTER;
        }
        bool scalarLike = exprBasic || attrBasic || exprIsPointer || attrIsPointer;
        bool needLoad   = (scalarLike && (dims.empty() || hasIndex || attrIsPointer));
        if (needLoad)
        {
            DataType dt = convert(node.attr.val.value.type);
            if (dt == DataType::UNK || dt == DataType::VOID)
            {
                dt = deduceScalarDataType(attr, node.attr.val.value.type);
                if (dt == DataType::UNK) dt = DataType::I32;
            }
            size_t   reg = getNewRegId();
            insert(createLoadInst(dt, ptrOp, reg));
        }
    }

    void ASTCodeGen::visit(FE::AST::LiteralExpr& node, Module* m)
    {
        (void)m;

        size_t reg = getNewRegId();
        switch (node.literal.type->getBaseType())
        {
            case FE::AST::Type_t::INT:
            case FE::AST::Type_t::LL:  // treat as I32
            {
                int             val  = node.literal.getInt();
                ArithmeticInst* inst = createArithmeticI32Inst_ImmeAll(Operator::ADD, val, 0, reg);  // reg = val + 0
                insert(inst);
                break;
            }
            case FE::AST::Type_t::FLOAT:
            {
                float           val  = node.literal.getFloat();
                ArithmeticInst* inst = createArithmeticF32Inst_ImmeAll(Operator::FADD, val, 0, reg);  // reg = val + 0
                insert(inst);
                break;
            }
            default: ERROR("Unsupported literal type");
        }
    }

    void ASTCodeGen::visit(FE::AST::UnaryExpr& node, Module* m)
    {
        handleUnaryCalc(*node.expr, node.op, curBlock, m);
    }

    void ASTCodeGen::handleAssign(FE::AST::LeftValExpr& lhs, FE::AST::ExprNode& rhs, Module* m)
    {
        Operand* ptrOp = materializeLValuePtr(lhs, m);
        if (!ptrOp) return;

        apply(*this, rhs, m);
        size_t rhsReg   = getMaxReg();
        auto*  rhsType  = rhs.attr.val.value.type;
        auto*  lhsType  = lhs.attr.val.value.type;
        DataType dtR    = convert(rhsType);
        const auto* lhsAttr = getVarAttr(lhs.entry);
        DataType dtL    = convert(lhsType);
        if (dtL == DataType::UNK || dtL == DataType::VOID)
        {
            dtL = deduceScalarDataType(lhsAttr, lhsType);
            if (dtL == DataType::UNK) dtL = DataType::I32;
        }
        size_t  finalRg = rhsReg;
        if (dtR != dtL)
        {
            auto convInsts = createTypeConvertInst(dtR, dtL, rhsReg);
            for (auto* inst : convInsts) insert(inst);
            finalRg = getMaxReg();
        }
        insert(createStoreInst(dtL, finalRg, ptrOp));
        // 赋值表达式结果：从 lhs 重新 load
        size_t resReg = getNewRegId();
        insert(createLoadInst(dtL, ptrOp, resReg));
    }
    void ASTCodeGen::handleLogicalAnd(
        FE::AST::BinaryExpr& node, FE::AST::ExprNode& lhs, FE::AST::ExprNode& rhs, Module* m)
    {
        (void)node; (void)m;
        // 当前块中计算 lhs
        apply(*this, lhs, m);
        size_t lhsReg  = getMaxReg();
        DataType lhsTy = convert(lhs.attr.val.value.type); // 先算 lhs，必要时再转成 i1 参与短路判断
        // 转换为 i1
        if (lhsTy != DataType::I1)
        {
            auto insts = createTypeConvertInst(lhsTy, DataType::I1, lhsReg);
            for (auto* inst : insts) insert(inst);
            lhsReg = getMaxReg();
        }
        size_t predFalse = curBlock->blockId; // lhs 为假直接落到汇合块，记录这个前驱用于 phi
        // 创建 RHS 与结束块
        Block* rhsBlock = createBlock();
        Block* endBlock = createBlock();
        size_t rhsLabel = rhsBlock->blockId;
        size_t endLabel = endBlock->blockId;
        insert(createBranchInst(lhsReg, rhsLabel, endLabel)); // lhs 真跳 rhs，假跳 end，实现 && 短路
        // 进入 RHS 
        enterBlock(rhsLabel);
        apply(*this, rhs, m);
        size_t rhsReg  = getMaxReg();
        DataType rhsTy = convert(rhs.attr.val.value.type);
        if (rhsTy != DataType::I1)
        {
            auto insts = createTypeConvertInst(rhsTy, DataType::I1, rhsReg);
            for (auto* inst : insts) insert(inst);
            rhsReg = getMaxReg();
        }
        size_t rhsExitLabel = curBlock->blockId; // rhs 计算完所在块，提供 phi 另一条 incoming
        insert(createBranchInst(endLabel));      // rhs 跑完无条件并入 end
        // 汇合块
        enterBlock(endLabel);
        size_t phiRes = getNewRegId();            // phi 汇合真假两路：假路常量 0，真路 rhs 结果
        auto*  phi    = new PhiInst(DataType::I1, getRegOperand(phiRes));
        phi->addIncoming(getImmeI32Operand(0), getLabelOperand(predFalse));
        phi->addIncoming(getRegOperand(rhsReg), getLabelOperand(rhsExitLabel));
        insert(phi);
    }
    void ASTCodeGen::handleLogicalOr(
        FE::AST::BinaryExpr& node, FE::AST::ExprNode& lhs, FE::AST::ExprNode& rhs, Module* m)
    {
        (void)node; (void)m;
        apply(*this, lhs, m);
        size_t lhsReg  = getMaxReg();
        DataType lhsTy = convert(lhs.attr.val.value.type);
        if (lhsTy != DataType::I1)
        {
            auto insts = createTypeConvertInst(lhsTy, DataType::I1, lhsReg);
            for (auto* inst : insts) insert(inst);
            lhsReg = getMaxReg();
        }
        size_t predTrue = curBlock->blockId; // lhs 为真直接作为真值并入 end
        Block* rhsBlock = createBlock();
        Block* endBlock = createBlock();
        size_t rhsLabel = rhsBlock->blockId;
        size_t endLabel = endBlock->blockId;
        // 如果 lhs 为真直接跳 end（结果为真），否则进入 rhs
        insert(createBranchInst(lhsReg, endLabel, rhsLabel)); // lhs 真短路到 end，假进入 rhs
        enterBlock(rhsLabel);
        apply(*this, rhs, m);
        size_t rhsReg  = getMaxReg();
        DataType rhsTy = convert(rhs.attr.val.value.type);
        if (rhsTy != DataType::I1)
        {
            auto insts = createTypeConvertInst(rhsTy, DataType::I1, rhsReg);
            for (auto* inst : insts) insert(inst);
            rhsReg = getMaxReg();
        }
        size_t rhsExitLabel = curBlock->blockId; // rhs 完成所在块，供 phi 的假路
        insert(createBranchInst(endLabel));      // rhs 完成后汇合到 end
        enterBlock(endLabel);
        size_t phiRes = getNewRegId();            // phi：真路直接拿 lhs，假路拿 rhs
        auto*  phi    = new PhiInst(DataType::I1, getRegOperand(phiRes));
        phi->addIncoming(getRegOperand(lhsReg), getLabelOperand(predTrue));
        phi->addIncoming(getRegOperand(rhsReg), getLabelOperand(rhsExitLabel));
        insert(phi);
    }
    void ASTCodeGen::visit(FE::AST::BinaryExpr& node, Module* m)
    {
        if (node.op == FE::AST::Operator::ASSIGN)
        {
            auto* lhs = dynamic_cast<FE::AST::LeftValExpr*>(node.lhs);
            if (!lhs) return; // 非法赋值忽略
            handleAssign(*lhs, *node.rhs, m);
            return;
        }
        if (node.op == FE::AST::Operator::AND)
        {
            handleLogicalAnd(node, *node.lhs, *node.rhs, m);
            return;
        }
        if (node.op == FE::AST::Operator::OR)
        {
            handleLogicalOr(node, *node.lhs, *node.rhs, m);
            return;
        }
        // 常规算术/比较
        handleBinaryCalc(*node.lhs, *node.rhs, node.op, curBlock, m);
    }

    void ASTCodeGen::visit(FE::AST::CallExpr& node, Module* m)
    {
        (void)m;
        auto fIt = funcDecls.find(node.func);
        DataType retT = DataType::VOID;
        std::vector<CallInst::argPair> args;
        std::vector<DataType>          expectTypes;
        auto                           paramIt = funcParams.find(node.func);
        if (paramIt != funcParams.end())
        {
            for (const auto& info : paramIt->second) expectTypes.push_back(convert(info.type));
        }
        else if (fIt != funcDecls.end())
        {
            auto* decl = fIt->second;
            if (decl && decl->params)
            {
                for (auto* param : *decl->params)
                {
                    if (!param) continue;
                    auto* paramType = param->type;
                    bool   isArrayParam = param->dims && !param->dims->empty();
                    if (isArrayParam && paramType) paramType = FE::AST::TypeFactory::getPtrType(paramType);
                    expectTypes.push_back(convert(paramType));
                }
            }
        }
        if (node.args)
        {
            for (size_t idx = 0; idx < node.args->size(); ++idx)
            {
                auto* a = (*node.args)[idx];
                apply(*this, *a, m);
                size_t reg = getMaxReg();
                DataType at = convert(a->attr.val.value.type);
                DataType expect = (idx < expectTypes.size()) ? expectTypes[idx] : at;
                if (expect == DataType::PTR)
                {
                    Operand* ptrOp = nullptr;
                    if (auto* lval = dynamic_cast<FE::AST::LeftValExpr*>(a))
                    {
                        auto it = lval2ptr.find(lval);
                        if (it != lval2ptr.end())
                        {
                            const auto* lvalAttr = getVarAttr(lval->entry);
                            bool        attrIsPointer =
                                lvalAttr && lvalAttr->type &&
                                lvalAttr->type->getTypeGroup() == FE::AST::TypeGroup::POINTER;
                            auto dims = normalizeArrayDims(lvalAttr);
                            if (!attrIsPointer && !dims.empty()) ptrOp = decayArrayToScalarPtr(*lval, it->second);
                        }
                    }
                    if (!ptrOp && at == DataType::PTR) ptrOp = getRegOperand(reg);
                    if (!ptrOp) ptrOp = getRegOperand(reg);
                    args.emplace_back(DataType::PTR, ptrOp);
                }
                else
                {
                    if (at != expect)
                    {
                        auto insts = createTypeConvertInst(at, expect, reg);
                        for (auto* inst : insts) insert(inst);
                        reg = getMaxReg();
                        at  = expect;
                    }
                    args.emplace_back(at, getRegOperand(reg));
                }
            }
        }
        if (fIt != funcDecls.end()) retT = convert(fIt->second->retType);
        size_t resReg = 0;
        Operand* resOp = nullptr;
        if (retT != DataType::VOID)
        {
            resReg = getNewRegId();
            resOp  = getRegOperand(resReg);
        }
        insert(new CallInst(retT, node.func->getName(), args, resOp));
    }

    void ASTCodeGen::visit(FE::AST::CommaExpr& node, Module* m)
    {
        (void)m;
        if (!node.exprs) return;
        for (auto* e : *node.exprs)
        {
            if (!e) continue;
            apply(*this, *e, m);
        }
    }
}  // namespace ME
