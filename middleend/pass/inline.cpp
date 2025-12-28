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
                        retIncoming.push_back({/*filled by caller*/ 0, v});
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

        static bool isInlinable(const Function& callee)
        {
            if (!callee.funcDef) return false;
            if (callee.funcDef->isTerminator()) return false;
            // Be conservative: only inline single-block functions in this project.
            // This matches typical "small helper" inline cases and avoids CFG-clone corner cases.
            if (callee.blocks.size() != 1) return false;
            if (callee.funcDef->retType == DataType::VOID || callee.funcDef->retType == DataType::I32
                || callee.funcDef->retType == DataType::F32)
            {
                // ok
            }
            // avoid huge function
            if (countNonDebugInsts(callee) > kInlineInstThreshold) return false;
            return true;
        }

        static bool isDirectRecursion(const Function& caller, const Function& callee) {
            return caller.funcDef && callee.funcDef && caller.funcDef->funcName == callee.funcDef->funcName;
        }

    }  // namespace

    void InlinePass::runOnModule(Module& module)
    {
        // Inline needs module-level view.
        size_t inlinedSites = 0;
        bool   changed      = true;

        // Iterate until fixed point (with a hard cap).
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
        // Collect callsites first (avoid iterator invalidation).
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

        // Process callsites in order; note this can change CFG.
        for (auto& cs : callsites)
        {
            auto* callBlock = caller.getBlock(cs.blockId);
            if (!callBlock) continue;

            auto itCall = std::find(callBlock->insts.begin(), callBlock->insts.end(), cs.call);
            if (itCall == callBlock->insts.end()) continue;

            auto* callInst = cs.call;
            // Copy callsite info before we possibly delete the instruction (avoid UAF).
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

            // Fast path: inline a single-block callee with a plain `ret` by splicing instructions.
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
                        // Prepare arg mapping.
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
                                // signature mismatch: skip inlining.
                                continue;
                            }
                        }

                        // Build reg remap for callee local defs.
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

                        // Splice cloned instructions before the call.
                        for (auto* inst : onlyBlock->insts)
                        {
                            if (inst->opcode == Operator::RET) break;
                            std::unordered_map<size_t, size_t> labelMap;  // unused for this fast path
                            std::vector<std::pair<size_t, Operand*>> dummyRet;
                            Instruction* cloned = cloneInst(
                                caller, inst, regMap, argMap, labelMap, dummyRet, /*contLabel*/ 0);
                            if (!cloned) continue;
                            itCall = callBlock->insts.insert(itCall, cloned);
                            ++itCall;
                        }

                        // Compute returned value.
                        Operand* retVal = nullptr;
                        auto*    retInst = static_cast<RetInst*>(term);
                        if (retInst->res) retVal = remapOperandWithArgs(retInst->res, regMap, argMap);

                        // Remove the original call.
                        auto itErase = std::find(callBlock->insts.begin(), callBlock->insts.end(), cs.call);
                        if (itErase == callBlock->insts.end()) continue;
                        delete *itErase;
                        itErase = callBlock->insts.erase(itErase);

                        // Replace call result uses.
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

            // Split block at call: move instructions after call into continuation.
            Block* contBlock = caller.createBlock();
            std::vector<size_t> oldSuccs;
            {
                // Determine successors from the terminator that will be moved.
                // The terminator is expected to be after the call in this block.
                auto itNext = std::next(itCall);
                for (auto it = itNext; it != callBlock->insts.end(); ++it)
                {
                    if ((*it)->isTerminator())
                    {
                        oldSuccs = getSuccLabelsFromTerminator(*it);
                        break;
                    }
                }

                // Move [after call, end) to cont
                auto itMove = std::next(itCall);
                while (itMove != callBlock->insts.end())
                {
                    contBlock->insts.push_back(*itMove);
                    itMove = callBlock->insts.erase(itMove);
                }
            }

            // Fix phi incoming for old successors: predecessor changed from callBlock to contBlock.
            rewritePhiPredLabelInSuccessors(caller, oldSuccs, callBlock->blockId, contBlock->blockId);

            // Erase call itself from callBlock.
            delete *itCall;
            callBlock->insts.erase(itCall);

            // Prepare label remap for callee blocks.
            std::unordered_map<size_t, size_t> labelMap;
            for (auto& [cid, cb] : callee->blocks)
            {
                (void)cid;
                (void)cb;
                Block* nb = caller.createBlock();
                labelMap[cid] = nb->blockId;
            }

            // Callee entry label.
            size_t calleeEntry = 0;
            if (!callee->blocks.empty()) calleeEntry = callee->blocks.begin()->first;
            size_t newEntryLabel = labelMap.at(calleeEntry);

            // Branch from callBlock into callee entry.
            callBlock->insertBack(new BrUncondInst(getLabelOperand(newEntryLabel)));

            // Prepare arg mapping: callee argument registers -> caller operands.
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
            }

            // Prepare register remap for callee local defs.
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

            // Clone blocks and instructions.
            // We also collect return incoming (predLabel,value) from each cloned return.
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
                        // These should already be eliminated by mem2reg in the callee; keep them if still present.
                    }

                    std::vector<std::pair<size_t, Operand*>> tmpRet;
                    Instruction* cloned = cloneInst(caller, inst, regMap, argMap, labelMap, tmpRet, contBlock->blockId);
                    if (!cloned) continue;

                    if (inst->opcode == Operator::RET)
                    {
                        // Fill pred label for return incoming: the cloned ret lives in this cloned block.
                        for (auto& [dummy, v] : tmpRet)
                        {
                            (void)dummy;
                            returnIncoming.push_back({newBid, v});
                        }
                    }

                    nb->insertBack(cloned);
                }
            }

            // If call has a result, merge return values and replace uses.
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

            // Invalidate analyses due to CFG changes.
            Analysis::AM.invalidate(caller);
            changed = true;
        }

        return changed;
    }

}  // namespace ME
