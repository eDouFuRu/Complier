#include <middleend/pass/transform/inline.h>
#include <middleend/pass/analysis/cfg.h>
#include <algorithm>
#include <deque>
#include <iostream>

namespace ME::Transform
{

FunctionInliner::FunctionInliner(Module& module) : module(module) 
{
    initialize();
}

void FunctionInliner::initialize()
{
    funcMap.clear();
    externalFuncs.clear();
    inlineCount.clear();
    
    for (auto* decl : module.funcDecls)
    {
        if (decl) externalFuncs.insert(decl->funcName);
    }
    
    for (auto* func : module.functions)
    {
        if (func && func->funcDef)
        {
            funcMap[func->funcDef->funcName] = func;
        }
    }
}

bool FunctionInliner::run()
{
    bool changed = false;
    bool localChanged;
    int iterations = 0;
    const int MAX_ITERATIONS = 50;
    
    do {
        localChanged = false;
        iterations++;
        
        if (iterations > MAX_ITERATIONS) break;
        
        for (auto* func : module.functions)
        {
            if (!func || !func->funcDef) continue;
            
            // 查找当前函数中的所有调用点
            std::vector<std::pair<Block*, CallInst*>> callSites;
            
            for (auto& [blockId, block] : func->blocks)
            {
                for (auto* inst : block->insts)
                {
                    if (inst->opcode != Operator::CALL) continue;
                    
                    CallInst* callInst = static_cast<CallInst*>(inst);
                    
                    // 检查是否可以内联
                    Function* callee = findFunction(callInst->funcName);
                    if (!callee) continue;
                    if (!canInline(callee)) continue;
                    if (func == callee) continue;  // 不内联自身
                    
                    // 检查这个特定的调用点是否已经被处理过
                    // 使用调用点的唯一标识来避免重复
                    callSites.push_back({block, callInst});
                }
            }
            
            // 只处理第一个可内联的调用点
            for (auto& [callBlock, callInst] : callSites)
            {
                Function* callee = findFunction(callInst->funcName);
                if (!callee) continue;
                
                // 保存信息用于日志
                std::string calleeName = callInst->funcName;
                std::string callerName = func->funcDef->funcName;
                
                if (inlineCallSite(*func, callBlock, callInst, callee))
                {
                    std::cerr << "[Inline] Inlined '" << calleeName 
                              << "' into '" << callerName << "'" << std::endl;
                    
                    localChanged = true;
                    changed = true;
                    
                    // 使分析缓存失效
                    Analysis::AM.invalidate(*func);
                    
                    break;  // 每次只内联一个，然后重新扫描
                }
            }
            
            if (localChanged) break;
        }
    } while (localChanged);
    
    if (changed)
    {
        std::cerr << "[Inline] Completed after " << iterations << " iterations" << std::endl;
    }
    
    return changed;
}

Function* FunctionInliner::findFunction(const std::string& name)
{
    auto it = funcMap.find(name);
    if (it != funcMap.end()) return it->second;
    return nullptr;
}

bool FunctionInliner::canInline(Function* callee)
{
    if (!callee || !callee->funcDef) return false;
    
    const std::string& name = callee->funcDef->funcName;
    
    if (externalFuncs.count(name)) return false;
    if (callee->blocks.empty()) return false;
    if (name == "main") return false;
    if (hasRecursiveCall(callee)) return false;
    if (getInstructionCount(callee) > INLINE_THRESHOLD) return false;
    
    return true;
}

bool FunctionInliner::shouldInlineCallSite(Function* caller, Function* callee)
{
    if (!canInline(callee)) return false;
    if (caller == callee) return false;
    return true;
}

size_t FunctionInliner::getInstructionCount(Function* func)
{
    size_t count = 0;
    for (auto& [blockId, block] : func->blocks)
    {
        count += block->insts.size();
    }
    return count;
}

bool FunctionInliner::hasRecursiveCall(Function* func)
{
    if (!func || !func->funcDef) return false;
    
    const std::string& funcName = func->funcDef->funcName;
    
    for (auto& [blockId, block] : func->blocks)
    {
        for (auto* inst : block->insts)
        {
            if (inst->opcode != Operator::CALL) continue;
            
            CallInst* call = static_cast<CallInst*>(inst);
            if (call->funcName == funcName) return true;
        }
    }
    return false;
}

std::vector<std::pair<Block*, CallInst*>> FunctionInliner::findCallSites(Function& func)
{
    std::vector<std::pair<Block*, CallInst*>> callSites;
    
    for (auto& [blockId, block] : func.blocks)
    {
        for (auto* inst : block->insts)
        {
            if (inst->opcode != Operator::CALL) continue;
            
            CallInst* callInst = static_cast<CallInst*>(inst);
            callSites.push_back({block, callInst});
        }
    }
    
    return callSites;
}

size_t FunctionInliner::getEntryBlockId(Function* callee)
{
    if (callee->blocks.find(0) != callee->blocks.end())
    {
        return 0;
    }
    if (!callee->blocks.empty())
    {
        return callee->blocks.begin()->first;
    }
    return 0;
}

Operand* FunctionInliner::remapOperand(Operand* op, std::map<size_t, size_t>& regMap,
                                        std::map<size_t, size_t>& labelMap, Function& caller)
{
    if (!op) return nullptr;
    
    switch (op->getType())
    {
        case OperandType::REG:
        {
            RegOperand* regOp = static_cast<RegOperand*>(op);
            size_t oldId = regOp->regNum;
            
            if (regMap.find(oldId) == regMap.end())
            {
                regMap[oldId] = caller.getNewRegId();
            }
            return getRegOperand(regMap[oldId]);
        }
        
        case OperandType::LABEL:
        {
            LabelOperand* labelOp = static_cast<LabelOperand*>(op);
            size_t oldLabel = labelOp->lnum;
            
            if (labelMap.find(oldLabel) != labelMap.end())
            {
                return getLabelOperand(labelMap[oldLabel]);
            }
            return op;
        }
        
        case OperandType::IMMEI32:
        case OperandType::IMMEF32:
        case OperandType::GLOBAL:
        case OperandType::IMMEI64:
        case OperandType::UNKNOWN:
        default:
            return op;
    }
}

Instruction* FunctionInliner::cloneInstruction(Instruction* inst, std::map<size_t, size_t>& regMap,
                                                std::map<size_t, size_t>& labelMap, Function& caller)
{
    if (!inst) return nullptr;
    
    switch (inst->opcode)
    {
        case Operator::LOAD:
        {
            auto* src = static_cast<LoadInst*>(inst);
            return new LoadInst(
                src->dt,
                remapOperand(src->ptr, regMap, labelMap, caller),
                remapOperand(src->res, regMap, labelMap, caller),
                src->comment
            );
        }
        
        case Operator::STORE:
        {
            auto* src = static_cast<StoreInst*>(inst);
            return new StoreInst(
                src->dt,
                remapOperand(src->val, regMap, labelMap, caller),
                remapOperand(src->ptr, regMap, labelMap, caller),
                src->comment
            );
        }
        
        case Operator::ADD:
        case Operator::SUB:
        case Operator::MUL:
        case Operator::DIV:
        case Operator::MOD:
        case Operator::FADD:
        case Operator::FSUB:
        case Operator::FMUL:
        case Operator::FDIV:
        case Operator::BITXOR:
        case Operator::BITAND:
        case Operator::SHL:
        case Operator::ASHR:
        case Operator::LSHR:
        {
            auto* src = static_cast<ArithmeticInst*>(inst);
            return new ArithmeticInst(
                src->opcode,
                src->dt,
                remapOperand(src->lhs, regMap, labelMap, caller),
                remapOperand(src->rhs, regMap, labelMap, caller),
                remapOperand(src->res, regMap, labelMap, caller),
                src->comment
            );
        }
        
        case Operator::ICMP:
        {
            auto* src = static_cast<IcmpInst*>(inst);
            return new IcmpInst(
                src->dt,
                src->cond,
                remapOperand(src->lhs, regMap, labelMap, caller),
                remapOperand(src->rhs, regMap, labelMap, caller),
                remapOperand(src->res, regMap, labelMap, caller)
            );
        }
        
        case Operator::FCMP:
        {
            auto* src = static_cast<FcmpInst*>(inst);
            return new FcmpInst(
                src->dt,
                src->cond,
                remapOperand(src->lhs, regMap, labelMap, caller),
                remapOperand(src->rhs, regMap, labelMap, caller),
                remapOperand(src->res, regMap, labelMap, caller)
            );
        }
        
        case Operator::ALLOCA:
        {
            auto* src = static_cast<AllocaInst*>(inst);
            return new AllocaInst(
                src->dt,
                remapOperand(src->res, regMap, labelMap, caller),
                src->dims,
                src->comment
            );
        }
        
        case Operator::BR_COND:
        {
            auto* src = static_cast<BrCondInst*>(inst);
            return new BrCondInst(
                remapOperand(src->cond, regMap, labelMap, caller),
                remapOperand(src->trueTar, regMap, labelMap, caller),
                remapOperand(src->falseTar, regMap, labelMap, caller),
                src->comment
            );
        }
        
        case Operator::BR_UNCOND:
        {
            auto* src = static_cast<BrUncondInst*>(inst);
            return new BrUncondInst(
                remapOperand(src->target, regMap, labelMap, caller),
                src->comment
            );
        }
        
        case Operator::CALL:
        {
            auto* src = static_cast<CallInst*>(inst);
            CallInst::argList newArgs;
            for (auto& [type, op] : src->args)
            {
                newArgs.push_back({type, remapOperand(op, regMap, labelMap, caller)});
            }
            Operand* newRes = src->res ? remapOperand(src->res, regMap, labelMap, caller) : nullptr;
            return new CallInst(
                src->retType,
                src->funcName,
                newArgs,
                newRes,
                src->comment
            );
        }
        
        case Operator::GETELEMENTPTR:
        {
            auto* src = static_cast<GEPInst*>(inst);
            std::vector<Operand*> newIdxs;
            for (auto* idx : src->idxs)
            {
                newIdxs.push_back(remapOperand(idx, regMap, labelMap, caller));
            }
            return new GEPInst(
                src->dt,
                src->idxType,
                remapOperand(src->basePtr, regMap, labelMap, caller),
                remapOperand(src->res, regMap, labelMap, caller),
                src->dims,
                newIdxs
            );
        }
        
        case Operator::SITOFP:
        {
            auto* src = static_cast<SI2FPInst*>(inst);
            return new SI2FPInst(
                remapOperand(src->src, regMap, labelMap, caller),
                remapOperand(src->dest, regMap, labelMap, caller)
            );
        }
        
        case Operator::FPTOSI:
        {
            auto* src = static_cast<FP2SIInst*>(inst);
            return new FP2SIInst(
                remapOperand(src->src, regMap, labelMap, caller),
                remapOperand(src->dest, regMap, labelMap, caller)
            );
        }
        
        case Operator::ZEXT:
        {
            auto* src = static_cast<ZextInst*>(inst);
            return new ZextInst(
                src->from,
                src->to,
                remapOperand(src->src, regMap, labelMap, caller),
                remapOperand(src->dest, regMap, labelMap, caller)
            );
        }
        
        case Operator::PHI:
        {
            auto* src = static_cast<PhiInst*>(inst);
            auto* newPhi = new PhiInst(
                src->dt,
                remapOperand(src->res, regMap, labelMap, caller),
                src->comment
            );
            for (auto& [labelOp, valOp] : src->incomingVals)
            {
                newPhi->addIncoming(
                    remapOperand(valOp, regMap, labelMap, caller),
                    remapOperand(labelOp, regMap, labelMap, caller)
                );
            }
            return newPhi;
        }
        
        case Operator::RET:
        case Operator::GLOBAL_VAR:
        case Operator::FUNCDECL:
        case Operator::FUNCDEF:
        case Operator::FPEXT:
        case Operator::EMPTY:
        case Operator::OTHER:
        default:
            return nullptr;
    }
}

bool FunctionInliner::inlineCallSite(Function& caller, Block* callBlock, 
                                      CallInst* callInst, Function* callee)
{
    // 保存需要的信息
    std::string calleeName = callInst->funcName;
    Operand* returnDest = callInst->res;
    DataType returnType = callInst->retType;
    size_t callBlockId = callBlock->blockId;
    
    // 复制参数
    std::vector<std::pair<DataType, Operand*>> actualArgsCopy;
    for (auto& arg : callInst->args)
    {
        actualArgsCopy.push_back(arg);
    }
    
    std::map<size_t, size_t> regMap;
    std::map<size_t, size_t> labelMap;
    
    // Step 1: 为 callee 的所有块创建标签映射
    for (auto& [blockId, block] : callee->blocks)
    {
        size_t newBlockId = caller.getMaxLabel();
        caller.setMaxLabel(newBlockId + 1);
        labelMap[blockId] = newBlockId;
    }
    
    // Step 2: 处理参数映射
    auto& formalArgs = callee->funcDef->argRegs;
    
    for (size_t i = 0; i < formalArgs.size() && i < actualArgsCopy.size(); ++i)
    {
        Operand* formalOp = formalArgs[i].second;
        
        if (formalOp && formalOp->getType() == OperandType::REG)
        {
            size_t formalReg = static_cast<RegOperand*>(formalOp)->regNum;
            regMap[formalReg] = caller.getNewRegId();
        }
    }
    
    // Step 3: 找到 call 指令位置并分割块
    auto& insts = callBlock->insts;
    
    auto callIt = insts.begin();
    while (callIt != insts.end())
    {
        if (*callIt == static_cast<Instruction*>(callInst))
        {
            break;
        }
        ++callIt;
    }
    
    if (callIt == insts.end()) 
    {
        return false;
    }
    
    // 创建 afterBlock
    size_t afterBlockId = caller.getMaxLabel();
    caller.setMaxLabel(afterBlockId + 1);
    Block* afterBlock = new Block(afterBlockId);
    caller.blocks[afterBlockId] = afterBlock;
    
    // 保存 call 之后的指令
    std::vector<Instruction*> afterInsts;
    auto moveIt = std::next(callIt);
    while (moveIt != insts.end())
    {
        afterInsts.push_back(*moveIt);
        ++moveIt;
    }
    
    // 从原块中移除 call 及之后的指令
    while (insts.size() > 0 && insts.back() != callInst)
    {
        insts.pop_back();
    }
    if (!insts.empty() && insts.back() == callInst)
    {
        insts.pop_back();
    }
    
    // 将保存的指令添加到 afterBlock
    for (auto* inst : afterInsts)
    {
        afterBlock->insertBack(inst);
    }
    
    // Step 4: 添加参数赋值指令
    for (size_t i = 0; i < formalArgs.size() && i < actualArgsCopy.size(); ++i)
    {
        Operand* formalOp = formalArgs[i].second;
        Operand* actualOp = actualArgsCopy[i].second;
        DataType argType = formalArgs[i].first;
        
        if (formalOp && formalOp->getType() == OperandType::REG)
        {
            size_t formalReg = static_cast<RegOperand*>(formalOp)->regNum;
            size_t newReg = regMap[formalReg];
            
            Operand* destOp = getRegOperand(newReg);
            
            Instruction* assignInst = nullptr;
            if (argType == DataType::F32)
            {
                assignInst = new ArithmeticInst(
                    Operator::FADD,
                    argType,
                    actualOp,
                    getImmeF32Operand(0.0f),
                    destOp
                );
            }
            else
            {
                assignInst = new ArithmeticInst(
                    Operator::ADD,
                    DataType::I32,
                    actualOp,
                    getImmeI32Operand(0),
                    destOp
                );
            }
            callBlock->insertBack(assignInst);
        }
    }
    
    // Step 5: 复制 callee 的所有基本块
    for (auto& [oldBlockId, oldBlock] : callee->blocks)
    {
        size_t newBlockId = labelMap[oldBlockId];
        Block* newBlock = new Block(newBlockId);
        caller.blocks[newBlockId] = newBlock;
        
        RetInst* retInst = nullptr;
        
        for (auto* inst : oldBlock->insts)
        {
            if (inst->opcode == Operator::RET)
            {
                retInst = static_cast<RetInst*>(inst);
            }
            else
            {
                Instruction* newInst = cloneInstruction(inst, regMap, labelMap, caller);
                if (newInst)
                {
                    newBlock->insertBack(newInst);
                }
            }
        }
        
        if (retInst)
        {
            if (returnDest && retInst->res && returnType != DataType::VOID)
            {
                Operand* retVal = remapOperand(retInst->res, regMap, labelMap, caller);
                
                Instruction* assignInst = nullptr;
                if (returnType == DataType::F32)
                {
                    assignInst = new ArithmeticInst(
                        Operator::FADD,
                        returnType,
                        retVal,
                        getImmeF32Operand(0.0f),
                        returnDest
                    );
                }
                else
                {
                    assignInst = new ArithmeticInst(
                        Operator::ADD,
                        DataType::I32,
                        retVal,
                        getImmeI32Operand(0),
                        returnDest
                    );
                }
                newBlock->insertBack(assignInst);
            }
            
            newBlock->insertBack(new BrUncondInst(getLabelOperand(afterBlockId)));
        }
    }
    
    // Step 6: 连接 callBlock 到 callee 入口
    size_t calleeEntryId = getEntryBlockId(callee);
    size_t newEntryId = labelMap[calleeEntryId];
    callBlock->insertBack(new BrUncondInst(getLabelOperand(newEntryId)));
    
    // ★★★ Step 6.5: 更新 phi 节点 ★★★
    for (auto* inst : afterBlock->insts)
    {
        if (!inst->isTerminator()) continue;
        
        std::vector<size_t> successorIds;
        
        if (inst->opcode == Operator::BR_UNCOND)
        {
            auto* br = static_cast<BrUncondInst*>(inst);
            if (br->target && br->target->getType() == OperandType::LABEL)
            {
                successorIds.push_back(static_cast<LabelOperand*>(br->target)->lnum);
            }
        }
        else if (inst->opcode == Operator::BR_COND)
        {
            auto* br = static_cast<BrCondInst*>(inst);
            if (br->trueTar && br->trueTar->getType() == OperandType::LABEL)
            {
                successorIds.push_back(static_cast<LabelOperand*>(br->trueTar)->lnum);
            }
            if (br->falseTar && br->falseTar->getType() == OperandType::LABEL)
            {
                successorIds.push_back(static_cast<LabelOperand*>(br->falseTar)->lnum);
            }
        }
        
        for (size_t succId : successorIds)
        {
            auto it = caller.blocks.find(succId);
            if (it == caller.blocks.end()) continue;
            
            Block* succBlock = it->second;
            for (auto* succInst : succBlock->insts)
            {
                if (succInst->opcode != Operator::PHI) continue;
                
                PhiInst* phi = static_cast<PhiInst*>(succInst);
                
                std::map<Operand*, Operand*> newIncomingVals;
                for (auto& [labelOp, valOp] : phi->incomingVals)
                {
                    if (labelOp && labelOp->getType() == OperandType::LABEL)
                    {
                        LabelOperand* label = static_cast<LabelOperand*>(labelOp);
                        if (label->lnum == callBlockId)
                        {
                            newIncomingVals[getLabelOperand(afterBlockId)] = valOp;
                        }
                        else
                        {
                            newIncomingVals[labelOp] = valOp;
                        }
                    }
                    else
                    {
                        newIncomingVals[labelOp] = valOp;
                    }
                }
                phi->incomingVals = newIncomingVals;
            }
        }
    }
    
    // Step 7: 删除 callInst
    delete callInst;
    
    return true;
}

bool runFunctionInlining(Module& module)
{
    FunctionInliner inliner(module);
    return inliner.run();
}

}  // namespace ME::Transform