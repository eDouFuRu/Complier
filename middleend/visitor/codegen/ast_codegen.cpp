#include <middleend/visitor/codegen/ast_codegen.h>
#include <debug.h>
#include <algorithm>

namespace ME
{
    Operand* ASTCodeGen::getLValAddress(FE::AST::LeftValExpr& node, Module* m)
    {
        (void)m;
        if (!node.entry) return nullptr;

        // 基址：局部 alloca 指针或全局变量指针
        size_t  baseReg = name2reg.getReg(node.entry);
        Operand* basePtr = nullptr;
        if (baseReg == static_cast<size_t>(-1))
        {
            basePtr = getGlobalOperand(node.entry->getName());
        }
        else
        {
            basePtr = getRegOperand(baseReg);
        }

        // 无下标：直接返回基址（标量或数组首地址）
        if (!node.indices || node.indices->empty()) return basePtr;

        // 有下标：使用 VarAttr 的 arrayDims 生成 GEP
        std::vector<int>      dims;
        std::vector<Operand*> idxs;

        if (baseReg != static_cast<size_t>(-1))
        {
            auto it = reg2attr.find(baseReg);
            if (it != reg2attr.end()) dims = it->second.arrayDims;
        }
        if (dims.empty())
        {
            auto it = glbSymbols.find(node.entry);
            if (it != glbSymbols.end()) dims = it->second.arrayDims;
        }

        if (!node.indices) return basePtr;
        for (auto* idxExpr : *node.indices)
        {
            if (!idxExpr) continue;
            apply(*this, *idxExpr, m);
            size_t idxReg = getMaxReg();
            idxs.push_back(getRegOperand(idxReg));
        }

        size_t resReg = getNewRegId();
        DataType elemTy = DataType::I32;
        if (node.attr.val.value.type)
        {
            switch (node.attr.val.value.type->getBaseType())
            {
                case FE::AST::Type_t::INT:
                case FE::AST::Type_t::LL: elemTy = DataType::I32; break;
                case FE::AST::Type_t::FLOAT: elemTy = DataType::F32; break;
                default: elemTy = DataType::I32; break;
            }
        }

        auto* gep = createGEP_I32Inst(elemTy, basePtr, dims, idxs, resReg);
        insert(gep);
        return getRegOperand(resReg);
    }

    void ASTCodeGen::libFuncRegister(Module* m)
    {
        auto& decls = m->funcDecls;

        // int getint();
        decls.emplace_back(new FuncDeclInst(DataType::I32, "getint"));

        // int getch();
        decls.emplace_back(new FuncDeclInst(DataType::I32, "getch"));

        // int getarray(int a[]);
        decls.emplace_back(new FuncDeclInst(DataType::I32, "getarray", {DataType::PTR}));

        // float getfloat();
        decls.emplace_back(new FuncDeclInst(DataType::F32, "getfloat"));

        // int getfarray(float a[]);
        decls.emplace_back(new FuncDeclInst(DataType::I32, "getfarray", {DataType::PTR}));

        // void putint(int a);
        decls.emplace_back(new FuncDeclInst(DataType::VOID, "putint", {DataType::I32}));

        // void putch(int a);
        decls.emplace_back(new FuncDeclInst(DataType::VOID, "putch", {DataType::I32}));

        // void putarray(int n, int a[]);
        decls.emplace_back(new FuncDeclInst(DataType::VOID, "putarray", {DataType::I32, DataType::PTR}));

        // void putfloat(float a);
        decls.emplace_back(new FuncDeclInst(DataType::VOID, "putfloat", {DataType::F32}));

        // void putfarray(int n, float a[]);
        decls.emplace_back(new FuncDeclInst(DataType::VOID, "putfarray", {DataType::I32, DataType::PTR}));

        // void starttime(int lineno);
        decls.emplace_back(new FuncDeclInst(DataType::VOID, "_sysy_starttime", {DataType::I32}));

        // void stoptime(int lineno);
        decls.emplace_back(new FuncDeclInst(DataType::VOID, "_sysy_stoptime", {DataType::I32}));

        // llvm memset
        decls.emplace_back(new FuncDeclInst(
            DataType::VOID, "llvm.memset.p0.i32", {DataType::PTR, DataType::I8, DataType::I32, DataType::I1}));
    }

    void ASTCodeGen::handleGlobalVarDecl(FE::AST::VarDeclStmt* decls, Module* m)
    {
        if (!decls) return;
        // 基础实现：仅支持标量 int / float，默认零初始化或常量初始化
        if (!decls->decl) return;
        auto* varDecl = decls->decl;
        if (!varDecl->decls) return;
        for (auto* v : *varDecl->decls)
        {
            if (!v) continue;
            auto* lval = dynamic_cast<FE::AST::LeftValExpr*>(v->lval);
            if (!lval) continue;
            auto* entry = lval->entry;
            auto  it    = glbSymbols.find(entry);
            if (it == glbSymbols.end()) continue; // 非全局
            FE::AST::VarAttr attr = it->second;
            DataType          dt   = convert(attr.type);

            if (!attr.arrayDims.empty())
            {
                if (attr.initList.empty()) attr.initList = it->second.initList;
                attr.arrayDims = it->second.arrayDims;
                m->globalVars.emplace_back(new GlbVarDeclInst(dt, entry->getName(), attr));
                continue;
            }
            // 常量初始化：如果有 init 且是 constexpr，取得值
            if (v->init)
            {
                if (auto* initExpr = dynamic_cast<FE::AST::Initializer*>(v->init))
                {
                    if (initExpr->init_val && initExpr->init_val->attr.val.isConstexpr)
                    {
                        const auto& constVal = initExpr->init_val->attr.val.value;
                        Operand*    immOp    = nullptr;
                        switch (dt)
                        {
                            case DataType::F32:
                            {
                                float fimm = constVal.getFloat();
                                immOp       = getImmeF32Operand(fimm);
                                break;
                            }
                            case DataType::I1:
                            {
                                int bimm = constVal.getBool() ? 1 : 0;
                                immOp    = getImmeI32Operand(bimm);
                                break;
                            }
                            case DataType::I32:
                            default:
                            {
                                int imm = constVal.getInt();
                                immOp    = getImmeI32Operand(imm);
                                break;
                            }
                        }
                        if (immOp)
                        {
                            m->globalVars.emplace_back(new GlbVarDeclInst(dt, entry->getName(), immOp));
                            continue;
                        }
                    }
                }
            }
            // 默认零初始化
            if (dt == DataType::F32)
                m->globalVars.emplace_back(new GlbVarDeclInst(dt, entry->getName(), getImmeF32Operand(0.0f)));
            else
                m->globalVars.emplace_back(new GlbVarDeclInst(dt, entry->getName(), getImmeI32Operand(0)));
        }
    }

    void ASTCodeGen::visit(FE::AST::Root& node, Module* m)
    {
        // 示例：注册库函数
        libFuncRegister(m);
        // 遍历 Root 顶层语句
        if (node.getStmts())
        {
            for (auto* s : *node.getStmts())
            {
                if (!s) continue;
                // 全局变量声明
                if (auto* vd = dynamic_cast<FE::AST::VarDeclStmt*>(s))
                {
                    handleGlobalVarDecl(vd, m);
                }
            }
            // 第二轮处理函数定义（避免在变量声明时进入函数环境）
            for (auto* s : *node.getStmts())
            {
                if (!s) continue;
                if (auto* fd = dynamic_cast<FE::AST::FuncDeclStmt*>(s)) apply(*this, *fd, m);
            }
        }
    }

    LoadInst* ASTCodeGen::createLoadInst(DataType t, Operand* ptr, size_t resReg)
    {
        return new LoadInst(t, ptr, getRegOperand(resReg));
    }

    StoreInst* ASTCodeGen::createStoreInst(DataType t, size_t valReg, Operand* ptr)
    {
        return new StoreInst(t, getRegOperand(valReg), ptr);
    }
    StoreInst* ASTCodeGen::createStoreInst(DataType t, Operand* val, Operand* ptr)
    {
        return new StoreInst(t, val, ptr);
    }

    ArithmeticInst* ASTCodeGen::createArithmeticI32Inst(Operator op, size_t lhsReg, size_t rhsReg, size_t resReg)
    {
        return new ArithmeticInst(
            op, DataType::I32, getRegOperand(lhsReg), getRegOperand(rhsReg), getRegOperand(resReg));
    }
    ArithmeticInst* ASTCodeGen::createArithmeticI32Inst_ImmeLeft(Operator op, int lhsVal, size_t rhsReg, size_t resReg)
    {
        return new ArithmeticInst(
            op, DataType::I32, getImmeI32Operand(lhsVal), getRegOperand(rhsReg), getRegOperand(resReg));
    }
    ArithmeticInst* ASTCodeGen::createArithmeticI32Inst_ImmeAll(Operator op, int lhsVal, int rhsVal, size_t resReg)
    {
        return new ArithmeticInst(
            op, DataType::I32, getImmeI32Operand(lhsVal), getImmeI32Operand(rhsVal), getRegOperand(resReg));
    }
    ArithmeticInst* ASTCodeGen::createArithmeticF32Inst(Operator op, size_t lhsReg, size_t rhsReg, size_t resReg)
    {
        return new ArithmeticInst(
            op, DataType::F32, getRegOperand(lhsReg), getRegOperand(rhsReg), getRegOperand(resReg));
    }
    ArithmeticInst* ASTCodeGen::createArithmeticF32Inst_ImmeLeft(
        Operator op, float lhsVal, size_t rhsReg, size_t resReg)
    {
        return new ArithmeticInst(
            op, DataType::F32, getImmeF32Operand(lhsVal), getRegOperand(rhsReg), getRegOperand(resReg));
    }
    ArithmeticInst* ASTCodeGen::createArithmeticF32Inst_ImmeAll(Operator op, float lhsVal, float rhsVal, size_t resReg)
    {
        return new ArithmeticInst(
            op, DataType::F32, getImmeF32Operand(lhsVal), getImmeF32Operand(rhsVal), getRegOperand(resReg));
    }

    IcmpInst* ASTCodeGen::createIcmpInst(ICmpOp cond, size_t lhsReg, size_t rhsReg, size_t resReg)
    {
        return new IcmpInst(DataType::I32, cond, getRegOperand(lhsReg), getRegOperand(rhsReg), getRegOperand(resReg));
    }
    IcmpInst* ASTCodeGen::createIcmpInst_ImmeRight(ICmpOp cond, size_t lhsReg, int rhsVal, size_t resReg)
    {
        return new IcmpInst(
            DataType::I32, cond, getRegOperand(lhsReg), getImmeI32Operand(rhsVal), getRegOperand(resReg));
    }
    FcmpInst* ASTCodeGen::createFcmpInst(FCmpOp cond, size_t lhsReg, size_t rhsReg, size_t resReg)
    {
        return new FcmpInst(DataType::F32, cond, getRegOperand(lhsReg), getRegOperand(rhsReg), getRegOperand(resReg));
    }
    FcmpInst* ASTCodeGen::createFcmpInst_ImmeRight(FCmpOp cond, size_t lhsReg, float rhsVal, size_t resReg)
    {
        return new FcmpInst(
            DataType::F32, cond, getRegOperand(lhsReg), getImmeF32Operand(rhsVal), getRegOperand(resReg));
    }

    FP2SIInst* ASTCodeGen::createFP2SIInst(size_t srcReg, size_t destReg)
    {
        return new FP2SIInst(getRegOperand(srcReg), getRegOperand(destReg));
    }
    SI2FPInst* ASTCodeGen::createSI2FPInst(size_t srcReg, size_t destReg)
    {
        return new SI2FPInst(getRegOperand(srcReg), getRegOperand(destReg));
    }
    ZextInst* ASTCodeGen::createZextInst(size_t srcReg, size_t destReg, size_t srcBits, size_t destBits)
    {
        ASSERT(srcBits == 1 && destBits == 32 && "Currently only support i1 to i32 zext");
        return new ZextInst(DataType::I1, DataType::I32, getRegOperand(srcReg), getRegOperand(destReg));
    }

    GEPInst* ASTCodeGen::createGEP_I32Inst(
        DataType t, Operand* ptr, std::vector<int> dims, std::vector<Operand*> is, size_t resReg)
    {
        return new GEPInst(t, DataType::I32, ptr, getRegOperand(resReg), dims, is);
    }

    CallInst* ASTCodeGen::createCallInst(DataType t, std::string funcName, CallInst::argList args, size_t resReg)
    {
        return new CallInst(t, funcName, args, getRegOperand(resReg));
    }
    CallInst* ASTCodeGen::createCallInst(DataType t, std::string funcName, CallInst::argList args)
    {
        return new CallInst(t, funcName, args);
    }
    CallInst* ASTCodeGen::createCallInst(DataType t, std::string funcName, size_t resReg)
    {
        return new CallInst(t, funcName, getRegOperand(resReg));
    }
    CallInst* ASTCodeGen::createCallInst(DataType t, std::string funcName) { return new CallInst(t, funcName); }

    RetInst* ASTCodeGen::createRetInst() { return new RetInst(DataType::VOID); }
    RetInst* ASTCodeGen::createRetInst(DataType t, size_t retReg) { return new RetInst(t, getRegOperand(retReg)); }
    RetInst* ASTCodeGen::createRetInst(int val) { return new RetInst(DataType::I32, getImmeI32Operand(val)); }
    RetInst* ASTCodeGen::createRetInst(float val) { return new RetInst(DataType::F32, getImmeF32Operand(val)); }

    BrCondInst* ASTCodeGen::createBranchInst(size_t condReg, size_t trueTar, size_t falseTar)
    {
        return new BrCondInst(getRegOperand(condReg), getLabelOperand(trueTar), getLabelOperand(falseTar));
    }
    BrUncondInst* ASTCodeGen::createBranchInst(size_t tar) { return new BrUncondInst(getLabelOperand(tar)); }

    void ASTCodeGen::insertAllocaInst(DataType t, size_t ptrReg)
    {
        AllocaInst* inst   = createAllocaInst(t, ptrReg);
        Block*      target = funcEntryBlock ? funcEntryBlock : curBlock;
        ASSERT(target && "No block available for alloca insertion");
        if (target == funcEntryBlock)
            target->insertFront(inst);
        else
            target->insertFront(inst);
    }
    void ASTCodeGen::insertAllocaInst(DataType t, size_t ptrReg, const std::vector<int>& dims)
    {
        AllocaInst* inst   = createAllocaInst(t, ptrReg, dims);
        Block*      target = funcEntryBlock ? funcEntryBlock : curBlock;
        ASSERT(target && "No block available for alloca insertion");
        if (target == funcEntryBlock)
            target->insertFront(inst);
        else
            target->insertFront(inst);
    }
    AllocaInst* ASTCodeGen::createAllocaInst(DataType t, size_t ptrReg)
    {
        return new AllocaInst(t, getRegOperand(ptrReg));
    }
    AllocaInst* ASTCodeGen::createAllocaInst(DataType t, size_t ptrReg, std::vector<int> dims)
    {
        return new AllocaInst(t, getRegOperand(ptrReg), dims);
    }

    const FE::AST::VarAttr* ASTCodeGen::getVarAttr(FE::Sym::Entry* entry) const
    {
        if (!entry) return nullptr;
        if (const auto* localAttr = name2reg.getAttr(entry)) return localAttr;
        auto it = glbSymbols.find(entry);
        if (it != glbSymbols.end()) return &it->second;
        return nullptr;
    }

    std::vector<int> ASTCodeGen::normalizeArrayDims(const FE::AST::VarAttr* attr) const
    {
        std::vector<int> dims;
        if (!attr) return dims;
        dims = attr->arrayDims;
        while (!dims.empty() && dims.front() <= 0) dims.erase(dims.begin());
        return dims;
    }

    size_t ASTCodeGen::calcArrayElements(const std::vector<int>& dims) const
    {
        if (dims.empty()) return 0;
        size_t total = 1;
        for (int dim : dims)
        {
            if (dim <= 0) return 0;
            total *= static_cast<size_t>(dim);
        }
        return total;
    }

    size_t ASTCodeGen::calcSubarrayStride(const std::vector<int>& dims, size_t level) const
    {
        if (level >= dims.size()) return 1;
        size_t stride = 1;
        for (size_t i = level + 1; i < dims.size(); ++i)
        {
            if (dims[i] <= 0) return 0;
            stride *= static_cast<size_t>(dims[i]);
        }
        return stride == 0 ? 1 : stride;
    }

    size_t ASTCodeGen::getDataTypeSize(DataType dt) const
    {
        switch (dt)
        {
            case DataType::I1: return 1;
            case DataType::I32:
            case DataType::F32: return 4;
            default: return 4;
        }
    }

    std::vector<int> ASTCodeGen::linearIndexToMulti(size_t index, const std::vector<int>& dims) const
    {
        if (dims.empty()) return {};
        std::vector<int> multi(dims.size(), 0);
        std::vector<size_t> strides(dims.size(), 1);
        for (int i = static_cast<int>(dims.size()) - 2; i >= 0; --i)
            strides[i] = strides[i + 1] * static_cast<size_t>(dims[i + 1]);

        size_t remainder = index;
        for (size_t i = 0; i < dims.size(); ++i)
        {
            size_t stride = (i < strides.size()) ? strides[i] : 1;
            if (stride == 0) stride = 1;
            multi[i] = static_cast<int>(remainder / stride);
            remainder %= stride;
        }
        return multi;
    }

    FE::AST::Type* ASTCodeGen::stripPointerType(FE::AST::Type* type)
    {
        auto* current = type;
        while (current && current->getTypeGroup() == FE::AST::TypeGroup::POINTER)
        {
            auto* ptrType = dynamic_cast<FE::AST::PtrType*>(current);
            if (!ptrType || ptrType->base == current) break;
            current = ptrType->base;
        }
        return current;
    }

    DataType ASTCodeGen::deduceScalarDataType(const FE::AST::VarAttr* attr, FE::AST::Type* fallback)
    {
        auto resolveType = [&](FE::AST::Type* type) -> DataType {
            FE::AST::Type* base = stripPointerType(type);
            if (!base) return DataType::UNK;
            DataType dt = convert(base);
            if (dt == DataType::PTR) return DataType::UNK;
            return dt;
        };

        if (attr)
        {
            DataType dt = resolveType(attr->type);
            if (dt != DataType::UNK && dt != DataType::VOID) return dt;
        }
        if (fallback)
        {
            DataType dt = resolveType(fallback);
            if (dt != DataType::UNK && dt != DataType::VOID) return dt;
        }
        return DataType::UNK;
    }

    DataType ASTCodeGen::inferExprDataType(FE::AST::ExprNode& expr)
    {
        DataType cached = convert(expr.attr.val.value.type);
        if (cached != DataType::UNK && cached != DataType::VOID) return cached;

        auto ensureScalar = [](DataType dt) {
            if (dt == DataType::UNK || dt == DataType::VOID) return DataType::I32;
            return dt;
        };

        if (auto* unary = dynamic_cast<FE::AST::UnaryExpr*>(&expr))
        {
            if (unary->op == FE::AST::Operator::NOT) return DataType::I1;
            return inferExprDataType(*unary->expr);
        }

        if (auto* binary = dynamic_cast<FE::AST::BinaryExpr*>(&expr))
        {
            switch (binary->op)
            {
                case FE::AST::Operator::GT:
                case FE::AST::Operator::GE:
                case FE::AST::Operator::LT:
                case FE::AST::Operator::LE:
                case FE::AST::Operator::EQ:
                case FE::AST::Operator::NEQ:
                case FE::AST::Operator::AND:
                case FE::AST::Operator::OR: return DataType::I1;
                default:
                {
                    DataType lhsDt = inferExprDataType(*binary->lhs);
                    DataType rhsDt = inferExprDataType(*binary->rhs);
                    if (lhsDt == DataType::F32 || rhsDt == DataType::F32) return DataType::F32;
                    if (lhsDt == DataType::I32 || rhsDt == DataType::I32) return DataType::I32;
                    return DataType::I1;
                }
            }
        }

        if (auto* call = dynamic_cast<FE::AST::CallExpr*>(&expr))
        {
            auto it = funcDecls.find(call->func);
            if (it != funcDecls.end())
            {
                DataType ret = convert(it->second->retType);
                if (ret != DataType::UNK && ret != DataType::VOID) return ret;
            }
            return DataType::I32;
        }

        if (auto* literal = dynamic_cast<FE::AST::LiteralExpr*>(&expr))
        {
            return ensureScalar(convert(literal->literal.type));
        }

        if (auto* lval = dynamic_cast<FE::AST::LeftValExpr*>(&expr))
        {
            const auto* attr = getVarAttr(lval->entry);
            DataType    scalar = deduceScalarDataType(attr, expr.attr.val.value.type);
            return ensureScalar(scalar);
        }

        if (auto* comma = dynamic_cast<FE::AST::CommaExpr*>(&expr))
        {
            if (comma->exprs && !comma->exprs->empty()) return inferExprDataType(*comma->exprs->back());
        }

        return DataType::I32;
    }

    Operand* ASTCodeGen::decayArrayToScalarPtr(FE::AST::LeftValExpr& node, Operand* basePtr)
    {
        if (!basePtr) return nullptr;
        auto* attr = getVarAttr(node.entry);
        if (!attr) return basePtr;
        auto dims = normalizeArrayDims(attr);
        if (dims.empty()) return basePtr;
        size_t consumed = node.indices ? std::min(dims.size(), node.indices->size()) : 0;
        if (consumed >= dims.size()) return basePtr;
        std::vector<int> remaining(dims.begin() + consumed, dims.end());
        if (remaining.empty()) return basePtr;
        std::vector<int> zeroIdx(remaining.size(), 0);
        DataType elemType = deduceScalarDataType(attr, node.attr.val.value.type);
        if (elemType == DataType::UNK) elemType = DataType::I32;
        return getArrayElementPtr(basePtr, elemType, remaining, zeroIdx);
    }

    Operand* ASTCodeGen::getArrayElementPtr(
        Operand* basePtr, DataType elemType, const std::vector<int>& dims, const std::vector<int>& multiIdx)
    {
        std::vector<Operand*> idxOps;
        if (!dims.empty()) idxOps.push_back(getImmeI32Operand(0));
        for (int idx : multiIdx) idxOps.push_back(getImmeI32Operand(idx));
        size_t gepReg = getNewRegId();
        insert(createGEP_I32Inst(elemType, basePtr, dims, idxOps, gepReg));
        return getRegOperand(gepReg);
    }

    void ASTCodeGen::zeroInitializeMemory(Operand* ptrOp, DataType elemType, const std::vector<int>& dims)
    {
        size_t totalElems = dims.empty() ? 1 : calcArrayElements(dims);
        size_t bytes      = totalElems * getDataTypeSize(elemType);
        if (bytes == 0) return;

        CallInst::argList args;
        args.emplace_back(DataType::PTR, ptrOp);
        args.emplace_back(DataType::I8, getImmeI32Operand(0));
        args.emplace_back(DataType::I32, getImmeI32Operand(static_cast<int>(bytes)));
        args.emplace_back(DataType::I1, getImmeI32Operand(0));
        insert(createCallInst(DataType::VOID, "llvm.memset.p0.i32", args));
    }

    void ASTCodeGen::storeArrayInitializer(
        FE::AST::InitDecl* init, Operand* basePtr, DataType elemType, const std::vector<int>& dims, Module* m)
    {
        if (!init || dims.empty()) return;
        zeroInitializeMemory(basePtr, elemType, dims);

        size_t totalElems = calcArrayElements(dims);
        if (totalElems == 0) return;
        size_t cursor = 0;
        emitArrayInitializer(init, basePtr, elemType, dims, 0, totalElems, cursor, 0, m);
    }

    void ASTCodeGen::emitScalarInitializer(FE::AST::Initializer* init, Operand* basePtr, DataType elemType,
        const std::vector<int>& dims, size_t totalElems, size_t& cursor, Module* m)
    {
        if (!init || !init->init_val || cursor >= totalElems) return;
        apply(*this, *init->init_val, m);
        size_t   valReg = getMaxReg();
        DataType valDt  = convert(init->init_val->attr.val.value.type);
        if (valDt != elemType)
        {
            auto insts = createTypeConvertInst(valDt, elemType, valReg);
            for (auto* inst : insts) insert(inst);
            valReg = getMaxReg();
        }
        auto     multiIdx = linearIndexToMulti(cursor, dims);
        Operand* elemPtr  = getArrayElementPtr(basePtr, elemType, dims, multiIdx);
        insert(createStoreInst(elemType, valReg, elemPtr));
        ++cursor;
    }

    void ASTCodeGen::emitArrayInitializer(FE::AST::InitDecl* node, Operand* basePtr, DataType elemType,
        const std::vector<int>& dims, size_t level, size_t totalElems, size_t& cursor, size_t blockStart, Module* m)
    {
        if (!node) return;

        if (level >= dims.size())
        {
            if (auto* list = dynamic_cast<FE::AST::InitializerList*>(node))
            {
                if (!list->init_list) return;
                for (auto* child : *list->init_list)
                    emitArrayInitializer(child, basePtr, elemType, dims, level, totalElems, cursor, blockStart, m);
                return;
            }
            emitScalarInitializer(dynamic_cast<FE::AST::Initializer*>(node), basePtr, elemType, dims, totalElems, cursor, m);
            return;
        }

        if (auto* list = dynamic_cast<FE::AST::InitializerList*>(node))
        {
            size_t start    = blockStart;
            size_t stride   = calcSubarrayStride(dims, level);
            size_t maxCount = static_cast<size_t>(dims[level]);
            size_t processed = 0;

            if (list->init_list)
            {
                for (auto* child : *list->init_list)
                {
                    if (!child) continue;
                    if (cursor < start) cursor = start;
                    size_t filledBlocks = stride ? (cursor - start) / stride : 0;
                    if (filledBlocks > processed)
                        processed = std::min(filledBlocks, maxCount);

                    bool childIsList      = dynamic_cast<FE::AST::InitializerList*>(child) != nullptr;
                    bool countsAsSubarray = childIsList || (level + 1 >= dims.size());
                    if (countsAsSubarray && processed >= maxCount) break;

                    if (childIsList)
                    {
                        size_t childStart = start + processed * stride;
                        cursor            = std::max(cursor, childStart);
                        emitArrayInitializer(child, basePtr, elemType, dims, level + 1, totalElems, cursor, childStart, m);
                        cursor = std::max(cursor, childStart + stride);
                        ++processed;
                    }
                    else
                    {
                        cursor = std::max(cursor, start + processed * stride);
                        emitArrayInitializer(child, basePtr, elemType, dims, dims.size(), totalElems, cursor, start, m);
                        if (countsAsSubarray) ++processed;
                    }
                }
            }

            size_t blockEnd = start + stride * maxCount;
            if (cursor < blockEnd) cursor = blockEnd;
            return;
        }

        emitArrayInitializer(node, basePtr, elemType, dims, dims.size(), totalElems, cursor, blockStart, m);
    }

    Operand* ASTCodeGen::materializeLValuePtr(FE::AST::LeftValExpr& node, Module* m)
    {
        Operand* ptrOp = nullptr;
        size_t   regPtr = name2reg.getReg(node.entry);
        if (regPtr != static_cast<size_t>(-1))
            ptrOp = getRegOperand(regPtr);
        else
            ptrOp = getGlobalOperand(node.entry->getName());

        auto* attr = getVarAttr(node.entry);
        auto  dims = normalizeArrayDims(attr);

        bool attrIsPointer = attr && attr->type && attr->type->getTypeGroup() == FE::AST::TypeGroup::POINTER;
        if (!node.indices || node.indices->empty())
        {
            return ptrOp;
        }

        Operand* valuePtr = ptrOp;
        if (attrIsPointer)
        {
            size_t   loadedReg = getNewRegId();
            insert(createLoadInst(DataType::PTR, ptrOp, loadedReg));
            valuePtr = getRegOperand(loadedReg);
        }

        std::vector<Operand*> idxOps;
        bool needLeadingZero = !attrIsPointer && !dims.empty();
        if (needLeadingZero) idxOps.push_back(getImmeI32Operand(0));

        for (auto* idxExpr : *node.indices)
        {
            if (!idxExpr) continue;
            apply(*this, *idxExpr, m);
            size_t   idxReg  = getMaxReg();
            DataType idxType = convert(idxExpr->attr.val.value.type);
            if (idxType == DataType::UNK || idxType == DataType::VOID)
            {
                idxType = inferExprDataType(*idxExpr);
            }
            if (idxType != DataType::I32)
            {
                auto insts = createTypeConvertInst(idxType, DataType::I32, idxReg);
                for (auto* inst : insts) insert(inst);
                idxReg = getMaxReg();
            }
            idxOps.push_back(getRegOperand(idxReg));
        }

        size_t   gepReg   = getNewRegId();
        DataType elemType = deduceScalarDataType(attr, node.attr.val.value.type);
        if (elemType == DataType::UNK) elemType = DataType::I32;
        insert(createGEP_I32Inst(elemType, valuePtr, dims, idxOps, gepReg));
        return getRegOperand(gepReg);
    }

    std::list<Instruction*> ASTCodeGen::createTypeConvertInst(DataType from, DataType to, size_t srcReg)
    {
        if (from == to) return {};
        if (!((from == DataType::I1) || (from == DataType::I32) || (from == DataType::F32))) return {};
        if (!((to == DataType::I1) || (to == DataType::I32) || (to == DataType::F32))) return {};

        std::list<Instruction*> insts;

        switch (from)
        {
            case DataType::I1:
            {
                switch (to)
                {
                    case DataType::I32:
                    {
                        size_t    destReg = getNewRegId();
                        ZextInst* zext    = createZextInst(srcReg, destReg, 1, 32);
                        insts.push_back(zext);
                        break;
                    }
                    case DataType::F32:
                    {
                        size_t    i32Reg = getNewRegId();
                        ZextInst* zext   = createZextInst(srcReg, i32Reg, 1, 32);
                        insts.push_back(zext);
                        size_t f32Reg = getNewRegId();
                        insts.push_back(createSI2FPInst(i32Reg, f32Reg));
                        break;
                    }
                    default: ERROR("Type conversion not supported");
                }
                break;
            }
            case DataType::I32:
            {
                switch (to)
                {
                    case DataType::I1:
                    {
                        size_t    destReg = getNewRegId();
                        IcmpInst* icmp    = createIcmpInst_ImmeRight(ICmpOp::NE, srcReg, 0, destReg);
                        insts.push_back(icmp);
                        break;
                    }
                    case DataType::F32:
                    {
                        size_t destReg = getNewRegId();
                        insts.push_back(createSI2FPInst(srcReg, destReg));
                        break;
                    }
                    default: ERROR("Type conversion not supported");
                }
                break;
            }
            case DataType::F32:
            {
                switch (to)
                {
                    case DataType::I1:
                    {
                        size_t    destReg = getNewRegId();
                        FcmpInst* fcmp    = createFcmpInst_ImmeRight(FCmpOp::ONE, srcReg, 0.0f, destReg);
                        insts.push_back(fcmp);
                        break;
                    }
                    case DataType::I32:
                    {
                        size_t destReg = getNewRegId();
                        insts.push_back(createFP2SIInst(srcReg, destReg));
                        break;
                    }
                    default: ERROR("Type conversion not supported");
                }
                break;
            }
            default: ERROR("Type conversion not supported");
        }

        return insts;
    }
}  // namespace ME
