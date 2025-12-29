#include <middleend/pass/inline.h>

#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>

#include <algorithm>
#include <deque>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ME
{
    namespace
    {
        constexpr size_t kInlineInstThreshold = 120;
        constexpr size_t kInlineMaxCallSites  = 2000;

        static bool isReg(const Operand* op) { return op && op->getType() == OperandType::REG; }
        // 控制流图后继提取（用于“可达范围替换”与“旧后继 φ 修正”）
        static std::vector<size_t> getSuccLabelsFromTerminator(Instruction* term)
        {
            std::vector<size_t> succs;
            if (!term) return succs;
            if (term->opcode == Operator::BR_UNCOND)
            {
                auto* br = static_cast<BrUncondInst*>(term);
                auto* l  = dynamic_cast<LabelOperand*>(br->target);
                if (l) succs.push_back(l->lnum);
            }
            else if (term->opcode == Operator::BR_COND)
            {
                auto* br = static_cast<BrCondInst*>(term);
                auto* t  = dynamic_cast<LabelOperand*>(br->trueTar);
                auto* f  = dynamic_cast<LabelOperand*>(br->falseTar);
                if (t) succs.push_back(t->lnum);
                if (f) succs.push_back(f->lnum);
            }
            return succs;
        }

        static Instruction* getTerminator(ME::Block& b)
        {
            for (auto it = b.insts.rbegin(); it != b.insts.rend(); ++it)
            {
                if ((*it)->isTerminator()) return *it;
            }
            return nullptr;
        }

        static size_t countNonDebugInsts(const Function& f)
        {
            size_t cnt = 0;
            for (auto& [id, b] : f.blocks)
            {
                (void)id;
                for (auto* inst : b->insts) (void)inst, ++cnt;
            }
            return cnt;
        }
        // 在模块内查找被调函数
        static Function* lookupCallee(Module& m, const std::string& name)
        {
            for (auto* f : m.functions)
            {
                if (f && f->funcDef && f->funcDef->funcName == name) return f;
            }
            return nullptr;
        }

        static void replaceRegUsesInBlockReachable(Function& func, size_t startLabel,
            const std::unordered_map<size_t, Operand*>& replaceMap)
        {
            if (replaceMap.empty()) return;

            std::unordered_set<size_t> visited;
            std::deque<size_t>         q;
            q.push_back(startLabel);
            visited.insert(startLabel);

            auto getSuccs = [&](size_t bid) -> std::vector<size_t> {
                auto* b = func.getBlock(bid);
                if (!b) return {};
                return getSuccLabelsFromTerminator(getTerminator(*b));
            };

            auto replaceOp = [&](Operand*& op) {
                if (!isReg(op)) return;
                size_t r = op->getRegNum();
                auto   it = replaceMap.find(r);
                if (it != replaceMap.end()) op = it->second;
            };

            while (!q.empty())
            {
                size_t cur = q.front();
                q.pop_front();
                auto*  b = func.getBlock(cur);
                if (!b) continue;

                for (auto* inst : b->insts)
                {
                    if (auto* a = dynamic_cast<ArithmeticInst*>(inst))
                    {
                        replaceOp(a->lhs);
                        replaceOp(a->rhs);
                        continue;
                    }
                    switch (inst->opcode)
                    {
                        case Operator::LOAD:
                        {
                            auto* i = static_cast<LoadInst*>(inst);
                            replaceOp(i->ptr);
                            break;
                        }
                        case Operator::STORE:
                        {
                            auto* i = static_cast<StoreInst*>(inst);
                            replaceOp(i->val);
                            replaceOp(i->ptr);
                            break;
                        }
                        case Operator::ICMP:
                        {
                            auto* i = static_cast<IcmpInst*>(inst);
                            replaceOp(i->lhs);
                            replaceOp(i->rhs);
                            break;
                        }
                        case Operator::FCMP:
                        {
                            auto* i = static_cast<FcmpInst*>(inst);
                            replaceOp(i->lhs);
                            replaceOp(i->rhs);
                            break;
                        }
                        case Operator::BR_COND:
                        {
                            auto* i = static_cast<BrCondInst*>(inst);
                            replaceOp(i->cond);
                            break;
                        }
                        case Operator::CALL:
                        {
                            auto* i = static_cast<CallInst*>(inst);
                            for (auto& [t, a] : i->args)
                            {
                                (void)t;
                                replaceOp(a);
                            }
                            break;
                        }
                        case Operator::RET:
                        {
                            auto* i = static_cast<RetInst*>(inst);
                            if (i->res) replaceOp(i->res);
                            break;
                        }
                        case Operator::GETELEMENTPTR:
                        {
                            auto* i = static_cast<GEPInst*>(inst);
                            replaceOp(i->basePtr);
                            for (auto*& idx : i->idxs) replaceOp(idx);
                            break;
                        }
                        case Operator::SITOFP:
                        {
                            auto* i = static_cast<SI2FPInst*>(inst);
                            replaceOp(i->src);
                            break;
                        }
                        case Operator::FPTOSI:
                        {
                            auto* i = static_cast<FP2SIInst*>(inst);
                            replaceOp(i->src);
                            break;
                        }
                        case Operator::ZEXT:
                        {
                            auto* i = static_cast<ZextInst*>(inst);
                            replaceOp(i->src);
                            break;
                        }
                        case Operator::PHI:
                        {
                            auto* i = static_cast<PhiInst*>(inst);
                            for (auto& [lbl, val] : i->incomingVals)
                            {
                                (void)lbl;
                                Operand*& v = val;
                                replaceOp(v);
                            }
                            break;
                        }
                        default: break;
                    }
                }

                for (auto nxt : getSuccs(cur))
                {
                    if (visited.insert(nxt).second) q.push_back(nxt);
                }
            }
        }

        static void rewritePhiPredLabelInSuccessors(Function& func, const std::vector<size_t>& succLabels,
            size_t oldPred, size_t newPred)
        {
            if (oldPred == newPred) return;
            auto* oldLbl = getLabelOperand(oldPred);
            auto* newLbl = getLabelOperand(newPred);
            for (size_t sid : succLabels)
            {
                auto* sb = func.getBlock(sid);
                if (!sb) continue;
                for (auto* inst : sb->insts)
                {
                    if (inst->opcode != Operator::PHI) break;
                    auto* phi = static_cast<PhiInst*>(inst);
                    auto  it  = phi->incomingVals.find(oldLbl);
                    if (it == phi->incomingVals.end()) continue;
                    Operand* val = it->second;
                    phi->incomingVals.erase(it);
                    phi->addIncoming(val, newLbl);
                }
            }
        }

        static Operand* remapOperandWithArgs(Operand* op, const std::unordered_map<size_t, size_t>& regMap,
            const std::unordered_map<size_t, Operand*>& argMap)
        {
            if (!isReg(op)) return op;
            size_t r = op->getRegNum();
            auto   itArg = argMap.find(r);
            if (itArg != argMap.end()) return itArg->second;
            auto it = regMap.find(r);
            if (it == regMap.end()) return op;
            return getRegOperand(it->second);
        }

        static Operand* getDefRegOperand(Instruction* inst)
        {
            if (auto* a = dynamic_cast<ArithmeticInst*>(inst)) return a->res;
            switch (inst->opcode)
            {
                case Operator::LOAD: return static_cast<LoadInst*>(inst)->res;
                case Operator::ALLOCA: return static_cast<AllocaInst*>(inst)->res;
                case Operator::ICMP: return static_cast<IcmpInst*>(inst)->res;
                case Operator::FCMP: return static_cast<FcmpInst*>(inst)->res;
                case Operator::CALL: return static_cast<CallInst*>(inst)->res;
                case Operator::GETELEMENTPTR: return static_cast<GEPInst*>(inst)->res;
                case Operator::SITOFP: return static_cast<SI2FPInst*>(inst)->dest;
                case Operator::FPTOSI: return static_cast<FP2SIInst*>(inst)->dest;
                case Operator::ZEXT: return static_cast<ZextInst*>(inst)->dest;
                case Operator::PHI: return static_cast<PhiInst*>(inst)->res;
                default: return nullptr;
            }
        }

        static Instruction* cloneInst(Function& caller, Instruction* inst, const std::unordered_map<size_t, size_t>& regMap,
            const std::unordered_map<size_t, Operand*>& argMap, const std::unordered_map<size_t, size_t>& labelMap,
            std::vector<std::pair<size_t, Operand*>>& retIncoming, size_t contLabel)
        {
            (void)caller;
            if (auto* a = dynamic_cast<ArithmeticInst*>(inst))
            {
                Operand* lhs = remapOperandWithArgs(a->lhs, regMap, argMap);
                Operand* rhs = remapOperandWithArgs(a->rhs, regMap, argMap);
                Operand* res = getRegOperand(regMap.at(a->res->getRegNum()));
                return new ArithmeticInst(a->opcode, a->dt, lhs, rhs, res);
            }
            switch (inst->opcode)
            {
                case Operator::LOAD:
                {
                    auto* i = static_cast<LoadInst*>(inst);
                    Operand* ptr = remapOperandWithArgs(i->ptr, regMap, argMap);
                    Operand* res = getRegOperand(regMap.at(i->res->getRegNum()));
                    return new LoadInst(i->dt, ptr, res);
                }
                case Operator::STORE:
                {
                    auto* i = static_cast<StoreInst*>(inst);
                    Operand* val = remapOperandWithArgs(i->val, regMap, argMap);
                    Operand* ptr = remapOperandWithArgs(i->ptr, regMap, argMap);
                    return new StoreInst(i->dt, val, ptr);
                }
                case Operator::ALLOCA:
                {
                    auto* i = static_cast<AllocaInst*>(inst);
                    Operand* res = getRegOperand(regMap.at(i->res->getRegNum()));
                    return new AllocaInst(i->dt, res, i->dims);
                }
                case Operator::ICMP:
                {
                    auto* i = static_cast<IcmpInst*>(inst);
                    Operand* lhs = remapOperandWithArgs(i->lhs, regMap, argMap);
                    Operand* rhs = remapOperandWithArgs(i->rhs, regMap, argMap);
                    Operand* res = getRegOperand(regMap.at(i->res->getRegNum()));
                    return new IcmpInst(i->dt, i->cond, lhs, rhs, res);
                }
                case Operator::FCMP:
                {
                    auto* i = static_cast<FcmpInst*>(inst);
                    Operand* lhs = remapOperandWithArgs(i->lhs, regMap, argMap);
                    Operand* rhs = remapOperandWithArgs(i->rhs, regMap, argMap);
                    Operand* res = getRegOperand(regMap.at(i->res->getRegNum()));
                    return new FcmpInst(i->dt, i->cond, lhs, rhs, res);
                }
                case Operator::BR_UNCOND:
                {
                    auto* i = static_cast<BrUncondInst*>(inst);
                    auto* l = dynamic_cast<LabelOperand*>(i->target);
                    if (!l) return new BrUncondInst(i->target);
                    size_t newL = labelMap.at(l->lnum);
                    return new BrUncondInst(getLabelOperand(newL));
                }
                case Operator::BR_COND:
                {
                    auto* i = static_cast<BrCondInst*>(inst);
                    Operand* c = remapOperandWithArgs(i->cond, regMap, argMap);
                    auto*   t = dynamic_cast<LabelOperand*>(i->trueTar);
                    auto*   f = dynamic_cast<LabelOperand*>(i->falseTar);
                    size_t  nt = t ? labelMap.at(t->lnum) : std::numeric_limits<size_t>::max();
                    size_t  nf = f ? labelMap.at(f->lnum) : std::numeric_limits<size_t>::max();
                    return new BrCondInst(c, t ? getLabelOperand(nt) : i->trueTar, f ? getLabelOperand(nf) : i->falseTar);
                }
                case Operator::CALL:
                {
                    auto* i = static_cast<CallInst*>(inst);
                    CallInst::argList args;
                    args.reserve(i->args.size());
                    for (auto& [t, a] : i->args)
                    {
                        args.push_back({t, remapOperandWithArgs(a, regMap, argMap)});
                    }
                    Operand* res = nullptr;
                    if (i->res)
                    {
                        res = getRegOperand(regMap.at(i->res->getRegNum()));
                    }
                    return new CallInst(i->retType, i->funcName, args, res);
                }
                case Operator::RET:
                {
                    auto* i = static_cast<RetInst*>(inst);
                    if (i->rt != DataType::VOID && i->res)
                    {
                        Operand* v = remapOperandWithArgs(i->res, regMap, argMap);
                        retIncoming.push_back({/*由调用方回填*/ 0, v});
                    }
                    return new BrUncondInst(getLabelOperand(contLabel));
                }
                case Operator::GETELEMENTPTR:
                {
                    auto* i = static_cast<GEPInst*>(inst);
                    Operand* bp = remapOperandWithArgs(i->basePtr, regMap, argMap);
                    Operand* res = getRegOperand(regMap.at(i->res->getRegNum()));
                    std::vector<Operand*> idxs;
                    idxs.reserve(i->idxs.size());
                    for (auto* idx : i->idxs) idxs.push_back(remapOperandWithArgs(idx, regMap, argMap));
                    return new GEPInst(i->dt, i->idxType, bp, res, i->dims, idxs);
                }
                case Operator::SITOFP:
                {
                    auto* i = static_cast<SI2FPInst*>(inst);
                    Operand* src = remapOperandWithArgs(i->src, regMap, argMap);
                    Operand* dst = getRegOperand(regMap.at(i->dest->getRegNum()));
                    return new SI2FPInst(src, dst);
                }
                case Operator::FPTOSI:
                {
                    auto* i = static_cast<FP2SIInst*>(inst);
                    Operand* src = remapOperandWithArgs(i->src, regMap, argMap);
                    Operand* dst = getRegOperand(regMap.at(i->dest->getRegNum()));
                    return new FP2SIInst(src, dst);
                }
                case Operator::ZEXT:
                {
                    auto* i = static_cast<ZextInst*>(inst);
                    Operand* src = remapOperandWithArgs(i->src, regMap, argMap);
                    Operand* dst = getRegOperand(regMap.at(i->dest->getRegNum()));
                    return new ZextInst(i->from, i->to, src, dst);
                }
                case Operator::PHI:
                {
                    auto* i = static_cast<PhiInst*>(inst);
                    Operand* res = getRegOperand(regMap.at(i->res->getRegNum()));
                    auto* phi = new PhiInst(i->dt, res);
                    for (auto& [lbl, val] : i->incomingVals)
                    {
                        auto* l = dynamic_cast<LabelOperand*>(lbl);
                        if (!l) continue;
                        size_t newL = labelMap.at(l->lnum);
                        Operand* newV = remapOperandWithArgs(val, regMap, argMap);
                        phi->addIncoming(newV, getLabelOperand(newL));
                    }
                    return phi;
                }
                default: break;
            }
            return nullptr;
        }
        // 基本限制：只内联单基本块、小函数 - 
        static bool isInlinable(const Function& callee)
        {
            if (!callee.funcDef) return false;
            if (callee.funcDef->isTerminator()) return false;
            // 保守策略：本项目只内联单基本块函数。
            // 这覆盖常见“小工具函数”场景，同时避免控制流图克隆带来的边角问题。
            if (callee.blocks.size() != 1) return false;
            if (callee.funcDef->retType == DataType::VOID || callee.funcDef->retType == DataType::I32
                || callee.funcDef->retType == DataType::F32)
            {
                // 允许的返回类型
            }
            // 避免内联过大的函数
            if (countNonDebugInsts(callee) > kInlineInstThreshold) return false;
            return true;
        }

        static bool isDirectRecursion(const Function& caller, const Function& callee) {
            return caller.funcDef && callee.funcDef && caller.funcDef->funcName == callee.funcDef->funcName;
        }

        static bool calleeHasReturnValue(const Function& callee, DataType retType)
        {
            for (auto& [bid, b] : callee.blocks)
            {
                (void)bid;
                if (!b) continue;
                for (auto* inst : b->insts)
                {
                    if (!inst) continue;
                    if (inst->opcode != Operator::RET) continue;
                    auto* r = static_cast<RetInst*>(inst);
                    if (retType == DataType::VOID) return true;
                    if (r->res) return true;
                }
            }
            return false;
        }

    }  // 匿名命名空间

    void InlinePass::runOnModule(Module& module)
    {
        // 内联需要模块级视图（需要在模块中查找被调函数）。
        size_t inlinedSites = 0;
        bool   changed      = true;

        // 迭代到不再发生变化（设置硬上限，避免代码膨胀与编译时间过长）。
        for (int iter = 0; iter < 3 && changed; ++iter)
        {
            changed = false;
            for (auto* f : module.functions)
            {
                if (!f) continue;
                if (inlineInFunction(module, *f))
                {
                    changed = true;
                    ++inlinedSites;
                    if (inlinedSites > kInlineMaxCallSites) break;
                }
            }
            if (inlinedSites > kInlineMaxCallSites) break;
        }
    }

    void InlinePass::runOnFunction(Function& function) { (void)function; }

    bool InlinePass::inlineInFunction(Module& module, Function& caller)
    {
        // 先收集调用点（避免边遍历边修改导致迭代器失效）。
        struct CallSite
        {
            size_t   blockId;
            CallInst* call;
        };

        std::vector<CallSite> callsites;
        for (auto& [bid, b] : caller.blocks)
        {
            (void)bid;
            for (auto* inst : b->insts)
            {
                if (inst->opcode != Operator::CALL) continue;
                auto* call = static_cast<CallInst*>(inst);
                Function* callee = lookupCallee(module, call->funcName);
                if (!callee) continue;
                if (!isInlinable(*callee)) continue;
                if (isDirectRecursion(caller, *callee)) continue;
                callsites.push_back({b->blockId, call});
            }
        }

        if (callsites.empty()) return false;

        bool changed = false;

        // 按顺序处理调用点；注意该过程会改变控制流图。
        for (auto& cs : callsites)
        {
            auto* callBlock = caller.getBlock(cs.blockId);
            if (!callBlock) continue;

            auto itCall = std::find(callBlock->insts.begin(), callBlock->insts.end(), cs.call);
            if (itCall == callBlock->insts.end()) continue;

            auto* callInst = cs.call;
            // 可能会删除调用指令：先拷贝必要信息，避免释放后使用。
            const std::string       calleeName = callInst->funcName;
            const CallInst::argList callArgs   = callInst->args;
            Operand*                callResOp  = callInst->res;
            const size_t            callResReg = (callResOp && callResOp->getType() == OperandType::REG)
                                         ? callResOp->getRegNum()
                                         : 0;
            const DataType callRetType = callInst->retType;

            Function* callee = lookupCallee(module, calleeName);
            if (!callee) continue;
            if (!isInlinable(*callee)) continue;

            // 形参与实参数量必须一致，否则参数映射不可靠。
            if (callee->funcDef)
            {
                const auto& argRegs = callee->funcDef->argRegs;
                if (argRegs.size() != callArgs.size()) continue;
            }

            // 若调用需要返回值，则只内联“能返回该值”的被调函数。
            // 否则当被调函数永不返回（例如自环）时，可能残留对旧调用结果的引用。
            if (callResOp && !calleeHasReturnValue(*callee, callRetType)) continue;

            // 快速路径：单基本块且末尾是普通返回，直接把指令拼接到调用点之前。
            if (callee->blocks.size() == 1)
            {
                auto* onlyBlock = callee->blocks.begin()->second;
                if (onlyBlock)
                {
                    Instruction* term = nullptr;
                    for (auto it = onlyBlock->insts.rbegin(); it != onlyBlock->insts.rend(); ++it)
                    {
                        if ((*it)->isTerminator())
                        {
                            term = *it;
                            break;
                        }
                    }
                    if (term && term->opcode == Operator::RET)
                    {
                        // 构造参数映射（被调函数形参寄存器 -> 调用者实参操作数）。
                        std::unordered_map<size_t, Operand*> argMap;
                        if (callee->funcDef)
                        {
                            auto& argRegs = callee->funcDef->argRegs;
                            if (argRegs.size() == callArgs.size())
                            {
                                for (size_t i = 0; i < argRegs.size(); ++i)
                                {
                                    Operand* formal = argRegs[i].second;
                                    Operand* actual = callArgs[i].second;
                                    if (isReg(formal)) argMap[formal->getRegNum()] = actual;
                                }
                            }
                            else
                            {
                                // 签名不匹配：跳过内联。
                                continue;
                            }
                        }

                        // 为被调函数的局部定义构造寄存器重映射（避免与调用者冲突）。
                        std::unordered_map<size_t, size_t> regMap;
                        for (auto* inst : onlyBlock->insts)
                        {
                            Operand* def = getDefRegOperand(inst);
                            if (def && isReg(def))
                            {
                                size_t oldR = def->getRegNum();
                                if (argMap.find(oldR) != argMap.end()) continue;
                                if (regMap.find(oldR) == regMap.end()) regMap[oldR] = caller.getNewRegId();
                            }
                        }

                        // 将克隆的指令插入到调用点之前。
                        for (auto* inst : onlyBlock->insts)
                        {
                            if (inst->opcode == Operator::RET) break;
                            std::unordered_map<size_t, size_t> labelMap;  // 快速路径不需要标签映射
                            std::vector<std::pair<size_t, Operand*>> dummyRet;
                            Instruction* cloned = cloneInst(
                                caller, inst, regMap, argMap, labelMap, dummyRet, /*续接块标签*/ 0);
                            if (!cloned) continue;
                            itCall = callBlock->insts.insert(itCall, cloned);
                            ++itCall;
                        }

                        // 计算返回值（用于替换调用结果）。
                        Operand* retVal = nullptr;
                        auto*    retInst = static_cast<RetInst*>(term);
                        if (retInst->res) retVal = remapOperandWithArgs(retInst->res, regMap, argMap);

                        // 删除原始调用指令。
                        auto itErase = std::find(callBlock->insts.begin(), callBlock->insts.end(), cs.call);
                        if (itErase == callBlock->insts.end()) continue;
                        delete *itErase;
                        itErase = callBlock->insts.erase(itErase);

                        // 替换调用结果寄存器在可达范围内的使用。
                        if (callResOp && retVal)
                        {
                            std::unordered_map<size_t, Operand*> repl;
                            repl[callResReg] = retVal;
                            replaceRegUsesInBlockReachable(caller, callBlock->blockId, repl);
                        }

                        Analysis::AM.invalidate(caller);
                        changed = true;
                        continue;
                    }
                }
            }

            // 通用路径：以调用指令为界拆分基本块，把调用之后的指令移动到续接块。
            Block* contBlock = caller.createBlock();
            std::vector<size_t> oldSuccs;
            {
                // 从将被移动到续接块的终结指令里提取旧后继。
                // 假设终结指令位于调用之后。
                auto itNext = std::next(itCall);
                for (auto it = itNext; it != callBlock->insts.end(); ++it)
                {
                    if ((*it)->isTerminator())
                    {
                        oldSuccs = getSuccLabelsFromTerminator(*it);
                        break;
                    }
                }

                // 将区间 [调用之后, 末尾) 移动到续接块
                auto itMove = std::next(itCall);
                while (itMove != callBlock->insts.end())
                {
                    contBlock->insts.push_back(*itMove);
                    itMove = callBlock->insts.erase(itMove);
                }
            }

            // 修正旧后继块中的 φ：前驱从原块变为续接块。
            rewritePhiPredLabelInSuccessors(caller, oldSuccs, callBlock->blockId, contBlock->blockId);

            // 删除原块中的调用指令本身。
            delete *itCall;
            callBlock->insts.erase(itCall);

            // 为被调函数的每个基本块创建新的标签（用于克隆控制流图）。
            std::unordered_map<size_t, size_t> labelMap;
            for (auto& [cid, cb] : callee->blocks)
            {
                (void)cid;
                (void)cb;
                Block* nb = caller.createBlock();
                labelMap[cid] = nb->blockId;
            }

            // 被调函数的入口块标签。
            size_t calleeEntry = 0;
            if (!callee->blocks.empty()) calleeEntry = callee->blocks.begin()->first;
            size_t newEntryLabel = labelMap.at(calleeEntry);

            // 原块末尾跳转到克隆后的被调入口。
            callBlock->insertBack(new BrUncondInst(getLabelOperand(newEntryLabel)));

            // 构造参数映射：被调形参寄存器 -> 调用者实参操作数。
            std::unordered_map<size_t, Operand*> argMap;
            if (callee->funcDef)
            {
                auto& argRegs = callee->funcDef->argRegs;
                // 上面已过滤不匹配情况；这里保留一次防御式检查。
                if (argRegs.size() != callArgs.size()) continue;
                for (size_t i = 0; i < argRegs.size(); ++i)
                {
                    Operand* formal = argRegs[i].second;
                    Operand* actual = callArgs[i].second;
                    if (isReg(formal)) argMap[formal->getRegNum()] = actual;
                }
            }

            // 为被调函数的局部定义准备寄存器重映射。
            std::unordered_map<size_t, size_t> regMap;
            for (auto& [cid, cb] : callee->blocks)
            {
                (void)cid;
                for (auto* inst : cb->insts)
                {
                    Operand* def = nullptr;
                    if (auto* a = dynamic_cast<ArithmeticInst*>(inst))
                    {
                        def = a->res;
                    }
                    switch (inst->opcode)
                    {
                        case Operator::LOAD: def = static_cast<LoadInst*>(inst)->res; break;
                        case Operator::ALLOCA: def = static_cast<AllocaInst*>(inst)->res; break;
                        case Operator::ADD:
                        case Operator::SUB:
                        case Operator::MUL:
                        case Operator::DIV:
                        case Operator::MOD:
                        case Operator::FADD:
                        case Operator::FSUB:
                        case Operator::FMUL:
                        case Operator::FDIV: def = static_cast<ArithmeticInst*>(inst)->res; break;
                        case Operator::ICMP: def = static_cast<IcmpInst*>(inst)->res; break;
                        case Operator::FCMP: def = static_cast<FcmpInst*>(inst)->res; break;
                        case Operator::CALL:
                        {
                            auto* c = static_cast<CallInst*>(inst);
                            def = c->res;
                            break;
                        }
                        case Operator::GETELEMENTPTR: def = static_cast<GEPInst*>(inst)->res; break;
                        case Operator::SITOFP: def = static_cast<SI2FPInst*>(inst)->dest; break;
                        case Operator::FPTOSI: def = static_cast<FP2SIInst*>(inst)->dest; break;
                        case Operator::ZEXT: def = static_cast<ZextInst*>(inst)->dest; break;
                        case Operator::PHI: def = static_cast<PhiInst*>(inst)->res; break;
                        default: break;
                    }
                    if (def && isReg(def))
                    {
                        size_t oldR = def->getRegNum();
                        if (argMap.find(oldR) != argMap.end()) continue;
                        if (regMap.find(oldR) == regMap.end()) regMap[oldR] = caller.getNewRegId();
                    }
                }
            }

            // 克隆被调函数的基本块与指令。
            // 同时收集每个克隆返回的（前驱标签，返回值）以便后续合并。
            std::vector<std::pair<size_t, Operand*>> returnIncoming;

            for (auto& [cid, cb] : callee->blocks)
            {
                size_t newBid = labelMap.at(cid);
                auto*  nb = caller.getBlock(newBid);
                if (!nb) continue;

                for (auto* inst : cb->insts)
                {
                    if (inst->opcode == Operator::ALLOCA || inst->opcode == Operator::STORE || inst->opcode == Operator::LOAD)
                    {
                        // 理论上被调函数里的这些应已被内存提升消除；若仍存在则原样保留。
                    }

                    std::vector<std::pair<size_t, Operand*>> tmpRet;
                    Instruction* cloned = cloneInst(caller, inst, regMap, argMap, labelMap, tmpRet, contBlock->blockId);
                    if (!cloned) continue;

                    if (inst->opcode == Operator::RET)
                    {
                        // 回填返回合并列表的前驱标签：返回所在前驱就是该克隆块。
                        for (auto& [dummy, v] : tmpRet)
                        {
                            (void)dummy;
                            returnIncoming.push_back({newBid, v});
                        }
                    }

                    nb->insertBack(cloned);
                }
            }

            // 若调用需要返回值：合并各个返回值，并替换调用结果的使用。
            if (callResOp && !returnIncoming.empty())
            {
                Operand* mergedVal = nullptr;
                if (returnIncoming.size() == 1)
                {
                    mergedVal = returnIncoming[0].second;
                }
                else
                {
                    Operand* phiRes = getRegOperand(caller.getNewRegId());
                    auto* phi = new PhiInst(callRetType, phiRes);
                    std::unordered_set<size_t> seen;
                    for (auto& [pred, val] : returnIncoming)
                    {
                        if (!seen.insert(pred).second) continue;
                        phi->addIncoming(val, getLabelOperand(pred));
                    }
                    contBlock->insertFront(phi);
                    mergedVal = phiRes;
                }

                std::unordered_map<size_t, Operand*> repl;
                repl[callResReg] = mergedVal;
                replaceRegUsesInBlockReachable(caller, contBlock->blockId, repl);
            }

            // 控制流图发生变化：使分析结果失效。
            Analysis::AM.invalidate(caller);
            changed = true;
        }

        return changed;
    }

}  // 命名空间
