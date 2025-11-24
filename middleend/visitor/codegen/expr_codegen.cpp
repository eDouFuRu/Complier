#include <middleend/visitor/codegen/ast_codegen.h>

namespace ME
{
    void ASTCodeGen::visit(FE::AST::LeftValExpr& node, Module* m)
    {
        (void)m;
        if (!node.entry) return;

        // 右值场合：先计算地址，再根据元素类型 load
        Operand* addr = getLValAddress(node, m);
        if (!addr) return;

        DataType t = DataType::I32;
        if (node.attr.val.value.type)
        {
            switch (node.attr.val.value.type->getBaseType())
            {
                case FE::AST::Type_t::INT:
                case FE::AST::Type_t::LL: t = DataType::I32; break;
                case FE::AST::Type_t::FLOAT: t = DataType::F32; break;
                default: t = DataType::I32; break;
            }
        }
        size_t res = getNewRegId();
        auto*  load = createLoadInst(t, addr, res);
        insert(load);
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
        (void)m;
        if (!node.expr) return;
        apply(*this, *node.expr, m);
        size_t src = getMaxReg();

        auto bt = node.expr->attr.val.value.type ? node.expr->attr.val.value.type->getBaseType()
                                                 : FE::AST::Type_t::INT;
        switch (node.op)
        {
            case FE::AST::Operator::ADD:
            {
                // 一元 + ：不改变数值，直接复用子表达式结果
                break;
            }
            case FE::AST::Operator::SUB:
            {
                // -x 等价于 0 - x
                size_t dst = getNewRegId();
                if (bt == FE::AST::Type_t::FLOAT)
                {
                    insert(createArithmeticF32Inst_ImmeLeft(Operator::FSUB, 0.0f, src, dst));
                }
                else
                {
                    // 对整数与布尔统一按 i32 处理：若 src 为 i1，先 zext 到 i32
                    size_t intReg = src;
                    if (bt != FE::AST::Type_t::INT && bt != FE::AST::Type_t::LL)
                    {
                        intReg = getNewRegId();
                        insert(createZextInst(src, intReg, 1, 32));
                    }
                    insert(createArithmeticI32Inst_ImmeLeft(Operator::SUB, 0, intReg, dst));
                }
                break;
            }
            case FE::AST::Operator::NOT:
            {
                // !x：
                // - 若 x 为整型/浮点，先按 I32 语义比较 x == 0，得到 i1；
                // - 若 x 已是 i1，则先 zext 到 i32，再比较 i32 == 0，避免 i1/i32 混用。
                auto et = node.expr->attr.val.value.type ? node.expr->attr.val.value.type->getBaseType()
                                                         : FE::AST::Type_t::INT;
                if (et == FE::AST::Type_t::INT || et == FE::AST::Type_t::LL || et == FE::AST::Type_t::FLOAT)
                {
                    size_t r = getNewRegId();
                    insert(createIcmpInst_ImmeRight(ICmpOp::EQ, src, 0, r));
                }
                else
                {
                    // 视为布尔：src 是 i1，zext -> i32 再比较
                    size_t i32Reg = getNewRegId();
                    insert(createZextInst(src, i32Reg, 1, 32));
                    size_t r = getNewRegId();
                    insert(createIcmpInst_ImmeRight(ICmpOp::EQ, i32Reg, 0, r));
                }
                break;
            }
            default: break;
        }
    }

    void ASTCodeGen::handleAssign(FE::AST::LeftValExpr& lhs, FE::AST::ExprNode& rhs, Module* m)
    {
        (void)m;
        if (!lhs.entry) return;

        // 计算右值
        apply(*this, rhs, m);
        size_t valReg = getMaxReg();

        // 计算左值地址（标量或数组元素）
        Operand* addr = getLValAddress(lhs, m);
        if (!addr) return;

        DataType t = DataType::I32;
        if (rhs.attr.val.value.type)
        {
            switch (rhs.attr.val.value.type->getBaseType())
            {
                case FE::AST::Type_t::INT:
                case FE::AST::Type_t::LL: t = DataType::I32; break;
                case FE::AST::Type_t::FLOAT: t = DataType::F32; break;
                default: t = DataType::I32; break;
            }
        }

        auto* st = createStoreInst(t, valReg, addr);
        insert(st);
    }
    void ASTCodeGen::handleLogicalAnd(
        FE::AST::BinaryExpr& node, FE::AST::ExprNode& lhs, FE::AST::ExprNode& rhs, Module* m)
    {
        (void)node;
        (void)m;
        // 短路与: (lhs && rhs)
        // 结构:
        //   curBlock --lhs--> rhsBlock --rhs--> endBlock
        // 在 endBlock 中用 phi 合并布尔结果，返回寄存器为 phi 的值。

        // 生成 lhs，得到一个 i1 值（若不是 i1，在此转为 i1）
        apply(*this, lhs, m);
        size_t lhsReg = getMaxReg();

        // 确保 lhsReg 为 i1
        auto* ltype   = lhs.attr.val.value.type;
        bool  isBool  = (ltype && ltype->getBaseType() == FE::AST::Type_t::BOOL);
        if (!isBool)
        {
            size_t boolReg = getNewRegId();
            insert(createIcmpInst_ImmeRight(ICmpOp::NE, lhsReg, 0, boolReg));
            lhsReg = boolReg;
        }

        Block* cur      = curBlock;
        Block* rhsBlock = createBlock();
        Block* endBlock = createBlock();

        // lhs 为真时进入 rhsBlock，否则直接到 endBlock（结果为 false）
        insert(createBranchInst(lhsReg, rhsBlock->blockId, endBlock->blockId));

        // 在 rhsBlock 计算 rhs，得到 i1 值
        enterBlock(rhsBlock);
        apply(*this, rhs, m);
        size_t rhsReg = getMaxReg();
        auto*  rtype  = rhs.attr.val.value.type;
        bool   rIsBool = (rtype && rtype->getBaseType() == FE::AST::Type_t::BOOL);
        if (!rIsBool)
        {
            size_t boolReg = getNewRegId();
            insert(createIcmpInst_ImmeRight(ICmpOp::NE, rhsReg, 0, boolReg));
            rhsReg = boolReg;
        }
        insert(createBranchInst(endBlock->blockId));

        // 在 endBlock 中用 phi 合并来自 lhs 为假路径和 rhs 为真路径的结果
        enterBlock(endBlock);
        size_t resReg = getNewRegId();
        auto*  phi    = new PhiInst(DataType::I1, getRegOperand(resReg));
        phi->addIncoming(getImmeI32Operand(0), getLabelOperand(cur->blockId));      // lhs 为假 → false
        phi->addIncoming(getRegOperand(rhsReg), getLabelOperand(rhsBlock->blockId)); // lhs 为真 → rhs 结果
        insert(phi);
    }
    void ASTCodeGen::handleLogicalOr(
        FE::AST::BinaryExpr& node, FE::AST::ExprNode& lhs, FE::AST::ExprNode& rhs, Module* m)
    {
        (void)node;
        (void)m;
        // 短路或: (lhs || rhs)
        // 结构:
        //   curBlock --lhs--> endBlock / rhsBlock --rhs--> endBlock
        // 在 endBlock 中用 phi 合并布尔结果，返回寄存器为 phi 的值。

        apply(*this, lhs, m);
        size_t lhsReg = getMaxReg();
        auto*  ltype  = lhs.attr.val.value.type;
        bool   isBool = (ltype && ltype->getBaseType() == FE::AST::Type_t::BOOL);
        if (!isBool)
        {
            size_t boolReg = getNewRegId();
            insert(createIcmpInst_ImmeRight(ICmpOp::NE, lhsReg, 0, boolReg));
            lhsReg = boolReg;
        }

        Block* cur      = curBlock;
        Block* rhsBlock = createBlock();
        Block* endBlock = createBlock();

        // lhs 为真直接到 endBlock（结果为 true），否则到 rhsBlock
        insert(createBranchInst(lhsReg, endBlock->blockId, rhsBlock->blockId));

        // 在 rhsBlock 计算 rhs
        enterBlock(rhsBlock);
        apply(*this, rhs, m);
        size_t rhsReg  = getMaxReg();
        auto*  rtype   = rhs.attr.val.value.type;
        bool   rIsBool = (rtype && rtype->getBaseType() == FE::AST::Type_t::BOOL);
        if (!rIsBool)
        {
            size_t boolReg = getNewRegId();
            insert(createIcmpInst_ImmeRight(ICmpOp::NE, rhsReg, 0, boolReg));
            rhsReg = boolReg;
        }
        insert(createBranchInst(endBlock->blockId));

        // 在 endBlock 用 phi 合并：lhs 为真 → true；lhs 为假 → rhs 结果
        enterBlock(endBlock);
        size_t resReg = getNewRegId();
        auto*  phi    = new PhiInst(DataType::I1, getRegOperand(resReg));
        phi->addIncoming(getImmeI32Operand(1), getLabelOperand(cur->blockId));      // lhs 为真 → true
        phi->addIncoming(getRegOperand(rhsReg), getLabelOperand(rhsBlock->blockId)); // lhs 为假 → rhs
        insert(phi);
    }
    void ASTCodeGen::visit(FE::AST::BinaryExpr& node, Module* m)
    {
        if (node.op == FE::AST::Operator::ASSIGN)
        {
            auto* lhs = dynamic_cast<FE::AST::LeftValExpr*>(node.lhs);
            if (lhs && node.rhs) handleAssign(*lhs, *node.rhs, m);
            return;
        }

        if (node.op == FE::AST::Operator::AND)
        {
            if (node.lhs && node.rhs) handleLogicalAnd(node, *node.lhs, *node.rhs, m);
            return;
        }
        if (node.op == FE::AST::Operator::OR)
        {
            if (node.lhs && node.rhs) handleLogicalOr(node, *node.lhs, *node.rhs, m);
            return;
        }

        // 暂不实现短路逻辑，简单按普通算术/比较处理
        if (!node.lhs || !node.rhs) return;
        apply(*this, *node.lhs, m);
        size_t lhsReg = getMaxReg();
        apply(*this, *node.rhs, m);
        size_t rhsReg = getMaxReg();

        auto     bt = node.lhs->attr.val.value.type ? node.lhs->attr.val.value.type->getBaseType()
                                                    : FE::AST::Type_t::INT;
        DataType dt = (bt == FE::AST::Type_t::FLOAT) ? DataType::F32 : DataType::I32;

        // 关系运算：生成 i1 条件结果
        switch (node.op)
        {
            case FE::AST::Operator::LT:
            case FE::AST::Operator::LE:
            case FE::AST::Operator::GT:
            case FE::AST::Operator::GE:
            case FE::AST::Operator::EQ:
            case FE::AST::Operator::NEQ:
            {
                size_t dst = getNewRegId();
                if (dt == DataType::F32)
                {
                    FCmpOp cop;
                    switch (node.op)
                    {
                        case FE::AST::Operator::LT: cop = FCmpOp::OLT; break;
                        case FE::AST::Operator::LE: cop = FCmpOp::OLE; break;
                        case FE::AST::Operator::GT: cop = FCmpOp::OGT; break;
                        case FE::AST::Operator::GE: cop = FCmpOp::OGE; break;
                        case FE::AST::Operator::EQ: cop = FCmpOp::OEQ; break;
                        case FE::AST::Operator::NEQ: cop = FCmpOp::ONE; break;
                        default: cop = FCmpOp::OEQ; break;
                    }
                    insert(createFcmpInst(cop, lhsReg, rhsReg, dst));
                }
                else
                {
                    ICmpOp cop;
                    switch (node.op)
                    {
                        case FE::AST::Operator::LT: cop = ICmpOp::SLT; break;
                        case FE::AST::Operator::LE: cop = ICmpOp::SLE; break;
                        case FE::AST::Operator::GT: cop = ICmpOp::SGT; break;
                        case FE::AST::Operator::GE: cop = ICmpOp::SGE; break;
                        case FE::AST::Operator::EQ: cop = ICmpOp::EQ; break;
                        case FE::AST::Operator::NEQ: cop = ICmpOp::NE; break;
                        default: cop = ICmpOp::EQ; break;
                    }
                    insert(createIcmpInst(cop, lhsReg, rhsReg, dst));
                }
                return;
            }
            default:
                break;
        }

        // 普通算术运算
        size_t dst = getNewRegId();
        switch (node.op)
        {
            case FE::AST::Operator::ADD:
                if (dt == DataType::F32)
                    insert(createArithmeticF32Inst(Operator::FADD, lhsReg, rhsReg, dst));
                else
                    insert(createArithmeticI32Inst(Operator::ADD, lhsReg, rhsReg, dst));
                break;
            case FE::AST::Operator::SUB:
                if (dt == DataType::F32)
                    insert(createArithmeticF32Inst(Operator::FSUB, lhsReg, rhsReg, dst));
                else
                    insert(createArithmeticI32Inst(Operator::SUB, lhsReg, rhsReg, dst));
                break;
            case FE::AST::Operator::MUL:
                if (dt == DataType::F32)
                    insert(createArithmeticF32Inst(Operator::FMUL, lhsReg, rhsReg, dst));
                else
                    insert(createArithmeticI32Inst(Operator::MUL, lhsReg, rhsReg, dst));
                break;
            case FE::AST::Operator::DIV:
                if (dt == DataType::F32)
                    insert(createArithmeticF32Inst(Operator::FDIV, lhsReg, rhsReg, dst));
                else
                    insert(createArithmeticI32Inst(Operator::DIV, lhsReg, rhsReg, dst));
                break;
            default:
                break;
        }
    }

    void ASTCodeGen::visit(FE::AST::CallExpr& node, Module* m)
    {
        (void)m;
        if (!node.func) return;

        DataType retTy = DataType::VOID;
        if (node.attr.val.value.type)
        {
            switch (node.attr.val.value.type->getBaseType())
            {
                case FE::AST::Type_t::INT:
                case FE::AST::Type_t::LL: retTy = DataType::I32; break;
                case FE::AST::Type_t::FLOAT: retTy = DataType::F32; break;
                default: retTy = DataType::VOID; break;
            }
        }

        CallInst::argList args;
        if (node.args)
        {
            for (auto* a : *node.args)
            {
                if (!a) continue;
                apply(*this, *a, m);
                size_t   areg = getMaxReg();
                DataType at   = DataType::I32;  // 期望类型（根据 AST 推断）
                if (a->attr.val.value.type)
                {
                    switch (a->attr.val.value.type->getBaseType())
                    {
                        case FE::AST::Type_t::INT:
                        case FE::AST::Type_t::LL: at = DataType::I32; break;
                        case FE::AST::Type_t::FLOAT: at = DataType::F32; break;
                        case FE::AST::Type_t::BOOL: at = DataType::I1; break;
                        default: at = DataType::I32; break;
                    }
                }

                // 实际 IR 中的类型：比较/逻辑表达式为 i1，其它按 I32/F32 处理
                DataType realTy = DataType::I32;
                if (a->attr.val.value.type)
                {
                    switch (a->attr.val.value.type->getBaseType())
                    {
                        case FE::AST::Type_t::FLOAT: realTy = DataType::F32; break;
                        case FE::AST::Type_t::BOOL: realTy = DataType::I1; break;
                        default: realTy = DataType::I32; break;
                    }
                }

                if (realTy != at)
                {
                    auto convs = createTypeConvertInst(realTy, at, areg);
                    for (auto* inst : convs) insert(inst);
                    if (!convs.empty()) areg = getMaxReg();
                }

                args.emplace_back(at, getRegOperand(areg));
            }
        }

        Instruction* inst = nullptr;
        if (retTy == DataType::VOID)
            inst = createCallInst(retTy, node.func->getName(), args);
        else
        {
            size_t res = getNewRegId();
            inst       = createCallInst(retTy, node.func->getName(), args, res);
        }
        insert(inst);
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
