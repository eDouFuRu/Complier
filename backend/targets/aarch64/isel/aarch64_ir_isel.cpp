#include <backend/targets/aarch64/isel/aarch64_ir_isel.h>
#include <backend/targets/aarch64/aarch64_defs.h>
#include <backend/mir/m_function.h>
#include <backend/mir/m_block.h>
#include <backend/mir/m_module.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <transfer.h>

#include <unordered_set>

namespace BE::AArch64
{
    void IRIsel::runImpl() { apply(*this, *ir_module_); }

    using namespace BE;

    BE::DataType* IRIsel::toBEType(ME::DataType t)
    {
        switch (t)
        {
            case ME::DataType::I1:
            case ME::DataType::I8:
            case ME::DataType::I32: return BE::I32;
            case ME::DataType::I64: return BE::I64;
            case ME::DataType::PTR: return BE::PTR;
            case ME::DataType::F32: return BE::F32;
            case ME::DataType::DOUBLE: return BE::F64;
            case ME::DataType::VOID: return nullptr;
            default: return BE::I32;
        }
    }

    int IRIsel::dataTypeSize(BE::DataType* dt)
    {
        if (dt == BE::I32 || dt == BE::F32) return 4;
        if (dt == BE::I64 || dt == BE::F64 || dt == BE::PTR) return 8;
        return 4;
    }

    BE::Register IRIsel::getOrCreateVReg(size_t irRegId, BE::DataType* dt)
    {
        auto it = ctx_.vregMap.find(irRegId);
        if (it != ctx_.vregMap.end()) return it->second;
        auto v = BE::getVReg(dt);
        ctx_.vregMap.emplace(irRegId, v);
        return v;
    }

    void IRIsel::emitLoadImmInt(BE::Block* block, const BE::Register& dst, int64_t imm)
    {
        using namespace BE::AArch64;

        if (imm == 0)
        {
            auto zr = (dst.dt == BE::I32) ? PR::wzr : PR::xzr;
            block->insts.push_back(createInstr2(Operator::MOV, new RegOperand(dst), new RegOperand(zr)));
            return;
        }

        auto segs = decomposeImm64(static_cast<unsigned long long>(imm));
        size_t n  = (dst.dt == BE::I32) ? 2 : 4;

        bool first = true;
        for (size_t i = 0; i < n; ++i)
        {
            if (segs[i] == 0 && !first) continue;
            if (first)
            {
                block->insts.push_back(createInstr2(Operator::MOVZ, new RegOperand(dst), new ImmeOperand(segs[i])));
                first = false;
            }
            else
            {
                block->insts.push_back(createInstr3(Operator::MOVK,
                    new RegOperand(dst),
                    new ImmeOperand(segs[i]),
                    new ImmeOperand(static_cast<int>(i) * 16)));
            }
        }
    }

    void IRIsel::emitLoadImmF32(BE::Block* block, const BE::Register& dst, float f)
    {
        using namespace BE::AArch64;

        if (f == 0.0f)
        {
            block->insts.push_back(createInstr2(Operator::FMOV, new RegOperand(dst), new RegOperand(PR::wzr)));
            return;
        }

        int      bits = FLOAT_TO_INT_BITS(f);
        Register wTmp = BE::getVReg(BE::I32);
        auto     segs = decomposeImm64(static_cast<unsigned long long>(static_cast<uint32_t>(bits)));
        bool     first = true;
        for (size_t i = 0; i < 2; ++i)
        {
            if (segs[i] == 0 && !first) continue;
            if (first)
            {
                block->insts.push_back(createInstr2(Operator::MOVZ, new RegOperand(wTmp), new ImmeOperand(segs[i])));
                first = false;
            }
            else
            {
                block->insts.push_back(
                    createInstr3(Operator::MOVK, new RegOperand(wTmp), new ImmeOperand(segs[i]), new ImmeOperand(i * 16)));
            }
        }
        block->insts.push_back(createInstr2(Operator::FMOV, new RegOperand(dst), new RegOperand(wTmp)));
    }

    void IRIsel::emitAddImmOrReg(BE::Block* block, const BE::Register& dst, const BE::Register& base, int64_t off)
    {
        using namespace BE::AArch64;

        if (off == 0)
        {
            block->insts.push_back(createInstr2(Operator::MOV, new RegOperand(dst), new RegOperand(base)));
            return;
        }
        if (off >= 0 && fitsUnsignedImm12(static_cast<int>(off)))
        {
            block->insts.push_back(
                createInstr3(Operator::ADD, new RegOperand(dst), new RegOperand(base), new ImmeOperand(static_cast<int>(off))));
            return;
        }

        Register tmp = BE::getVReg(BE::I64);
        emitLoadImmInt(block, tmp, off);
        block->insts.push_back(createInstr3(Operator::ADD, new RegOperand(dst), new RegOperand(base), new RegOperand(tmp)));
    }

    BE::Register IRIsel::materializeStackAddress(size_t allocaPtrRegId)
    {
        using namespace BE::AArch64;
        Register addrReg = BE::getVReg(BE::I64);
        Instr*    add     = createInstr2(Operator::ADD, new RegOperand(addrReg), new RegOperand(PR::sp));
        add->fiop          = new FrameIndexOperand(static_cast<int>(allocaPtrRegId));
        add->use_fiops     = true;
        ctx_.curBlock->insts.push_back(add);
        return addrReg;
    }

    BE::Register IRIsel::getValueReg(ME::Operand* op, BE::DataType* dt)
    {
        using namespace BE::AArch64;

        if (!op) ERROR("Null operand in isel");

        if (auto* ro = dynamic_cast<ME::RegOperand*>(op))
        {
            size_t id = ro->regNum;
            if (ctx_.allocaPtrRegs.count(id)) return materializeStackAddress(id);
            return getOrCreateVReg(id, dt);
        }
        if (auto* ii = dynamic_cast<ME::ImmeI32Operand*>(op))
        {
            int v = ii->value;
            if (v == 0)
            {
                return (dt == BE::I32) ? PR::wzr : PR::xzr;
            }
            Register dst = BE::getVReg(dt);
            emitLoadImmInt(ctx_.curBlock, dst, v);
            return dst;
        }
        if (auto* ff = dynamic_cast<ME::ImmeF32Operand*>(op))
        {
            Register dst = BE::getVReg(dt);
            emitLoadImmF32(ctx_.curBlock, dst, ff->value);
            return dst;
        }
        if (auto* go = dynamic_cast<ME::GlobalOperand*>(op))
        {
            Register addr = BE::getVReg(BE::I64);
            ctx_.curBlock->insts.push_back(createInstr2(Operator::LA, new RegOperand(addr), new SymbolOperand(go->name)));
            return addr;
        }

        ERROR("Unsupported operand type in isel");
        return Register();
    }

    void IRIsel::visit(ME::Module& module)
    {
        // Import globals
        for (auto* gv : module.globalVars)
        {
            if (!gv) continue;
            auto* bgv = new BE::GlobalVariable(toBEType(gv->dt), gv->name);
            if (!gv->initList.arrayDims.empty())
            {
                for (int d : gv->initList.arrayDims) bgv->dims.push_back(d);
                for (auto& v : gv->initList.initList)
                {
                    if (gv->dt == ME::DataType::F32)
                        bgv->initVals.push_back(FLOAT_TO_INT_BITS(v.getFloat()));
                    else if (gv->dt == ME::DataType::DOUBLE)
                        bgv->initVals.push_back(static_cast<int>(v.getInt()));
                    else
                        bgv->initVals.push_back(v.getInt());
                }
            }
            else
            {
                int initVal = 0;
                if (gv->init)
                {
                    if (auto* ii = dynamic_cast<ME::ImmeI32Operand*>(gv->init)) initVal = ii->value;
                    else if (auto* ff = dynamic_cast<ME::ImmeF32Operand*>(gv->init)) initVal = FLOAT_TO_INT_BITS(ff->value);
                }
                if (initVal != 0) bgv->initVals.push_back(initVal);
            }
            m_backend_module->globals.push_back(bgv);
        }

        for (auto* f : module.functions)
        {
            if (!f) continue;
            apply(*this, *f);
        }
    }

    void IRIsel::visit(ME::Function& func)
    {
        ctx_ = Ctx{};

        auto* fd = func.funcDef;
        if (!fd) return;

        auto* mfunc = new BE::Function(fd->funcName);
        ctx_.curFunc = mfunc;
        m_backend_module->functions.push_back(mfunc);

        // Create blocks
        for (auto& [bid, b] : func.blocks)
        {
            if (!b) continue;
            mfunc->blocks.emplace(static_cast<uint32_t>(bid), new BE::Block(static_cast<uint32_t>(bid)));
        }

        // Params: map IR param regs to vregs
        int intIdx = 0;
        int fpIdx  = 0;
        for (auto& [argTy, argOp] : fd->argRegs)
        {
            auto* dt = toBEType(argTy);
            if (!dt) continue;

            auto* ro = dynamic_cast<ME::RegOperand*>(argOp);
            if (!ro) continue;

            auto v = getOrCreateVReg(ro->regNum, dt);
            mfunc->params.push_back(v);

            if (dt == BE::F32 || dt == BE::F64)
            {
                if (fpIdx >= BE::AArch64::A64_FPR_ARG_COUNT) mfunc->hasStackParam = true;
                fpIdx++;
            }
            else
            {
                if (intIdx >= BE::AArch64::A64_GPR_ARG_COUNT) mfunc->hasStackParam = true;
                intIdx++;
            }
        }

        // Visit blocks in id order
        for (auto& [bid, b] : func.blocks)
        {
            if (!b) continue;
            apply(*this, *b);
        }
    }

    void IRIsel::visit(ME::Block& block)
    {
        auto it = ctx_.curFunc->blocks.find(static_cast<uint32_t>(block.blockId));
        if (it == ctx_.curFunc->blocks.end()) return;
        ctx_.curBlock = it->second;

        for (auto* inst : block.insts)
        {
            if (!inst) continue;
            apply(*this, *inst);
        }
    }

    void IRIsel::visit(ME::AllocaInst& inst)
    {
        auto* ro = dynamic_cast<ME::RegOperand*>(inst.res);
        if (!ro) return;

        auto* elemDt = toBEType(inst.dt);
        int   elemSz = dataTypeSize(elemDt);
        int   total  = elemSz;
        for (int d : inst.dims) total *= d;

        ctx_.curFunc->frameInfo.createLocalObject(ro->regNum, total, 16);
        ctx_.allocaPtrRegs.insert(ro->regNum);
        // alloca has no runtime code
    }

    void IRIsel::visit(ME::LoadInst& inst)
    {
        using namespace BE::AArch64;

        auto* dstOp = dynamic_cast<ME::RegOperand*>(inst.res);
        if (!dstOp) return;
        auto* dt = toBEType(inst.dt);
        if (!dt) dt = BE::I32;
        Register dst = getOrCreateVReg(dstOp->regNum, dt);

        // ptr cases
        if (auto* g = dynamic_cast<ME::GlobalOperand*>(inst.ptr))
        {
            Register addr = BE::getVReg(BE::I64);
            ctx_.curBlock->insts.push_back(createInstr2(Operator::LA, new RegOperand(addr), new SymbolOperand(g->name)));
            ctx_.curBlock->insts.push_back(createInstr2(Operator::LDR, new RegOperand(dst), new MemOperand(addr, 0)));
            return;
        }
        if (auto* p = dynamic_cast<ME::RegOperand*>(inst.ptr))
        {
            if (ctx_.allocaPtrRegs.count(p->regNum))
            {
                auto* ldr = createInstr2(Operator::LDR, new RegOperand(dst), new MemOperand(PR::sp, 0));
                ldr->fiop      = new FrameIndexOperand(static_cast<int>(p->regNum));
                ldr->use_fiops = true;
                ctx_.curBlock->insts.push_back(ldr);
                return;
            }
            Register addr = getOrCreateVReg(p->regNum, BE::I64);
            ctx_.curBlock->insts.push_back(createInstr2(Operator::LDR, new RegOperand(dst), new MemOperand(addr, 0)));
            return;
        }
        ERROR("Unsupported load ptr operand");
    }

    void IRIsel::visit(ME::StoreInst& inst)
    {
        using namespace BE::AArch64;
        auto* dt = toBEType(inst.dt);
        if (!dt) dt = BE::I32;
        Register val = getValueReg(inst.val, dt);

        if (auto* g = dynamic_cast<ME::GlobalOperand*>(inst.ptr))
        {
            Register addr = BE::getVReg(BE::I64);
            ctx_.curBlock->insts.push_back(createInstr2(Operator::LA, new RegOperand(addr), new SymbolOperand(g->name)));
            ctx_.curBlock->insts.push_back(createInstr2(Operator::STR, new RegOperand(val), new MemOperand(addr, 0)));
            return;
        }
        if (auto* p = dynamic_cast<ME::RegOperand*>(inst.ptr))
        {
            if (ctx_.allocaPtrRegs.count(p->regNum))
            {
                auto* str = createInstr2(Operator::STR, new RegOperand(val), new MemOperand(PR::sp, 0));
                str->fiop      = new FrameIndexOperand(static_cast<int>(p->regNum));
                str->use_fiops = true;
                ctx_.curBlock->insts.push_back(str);
                return;
            }
            Register addr = getOrCreateVReg(p->regNum, BE::I64);
            ctx_.curBlock->insts.push_back(createInstr2(Operator::STR, new RegOperand(val), new MemOperand(addr, 0)));
            return;
        }
        ERROR("Unsupported store ptr operand");
    }

    void IRIsel::visit(ME::ArithmeticInst& inst)
    {
        using namespace BE::AArch64;

        auto* dt = toBEType(inst.dt);
        if (!dt) dt = BE::I32;
        auto* dstOp = dynamic_cast<ME::RegOperand*>(inst.res);
        if (!dstOp) return;

        Register dst = getOrCreateVReg(dstOp->regNum, dt);

        // Float ops
        if (dt == BE::F32 || dt == BE::F64)
        {
            Register lhs = getValueReg(inst.lhs, dt);
            Register rhs = getValueReg(inst.rhs, dt);
            Operator op  = Operator::FADD;
            switch (inst.opcode)
            {
                case ME::Operator::FADD: op = Operator::FADD; break;
                case ME::Operator::FSUB: op = Operator::FSUB; break;
                case ME::Operator::FMUL: op = Operator::FMUL; break;
                case ME::Operator::FDIV: op = Operator::FDIV; break;
                default: ERROR("Unsupported float arithmetic opcode");
            }
            ctx_.curBlock->insts.push_back(createInstr3(op, new RegOperand(dst), new RegOperand(lhs), new RegOperand(rhs)));
            return;
        }

        // Integer ops
        Register lhs = getValueReg(inst.lhs, dt);

        auto* rhsImm = dynamic_cast<ME::ImmeI32Operand*>(inst.rhs);
        bool  rhsIsImm = rhsImm != nullptr;

        if (inst.opcode == ME::Operator::MOD)
        {
            Register rhs = getValueReg(inst.rhs, dt);
            Register q   = BE::getVReg(dt);
            Register t   = BE::getVReg(dt);
            ctx_.curBlock->insts.push_back(createInstr3(Operator::SDIV, new RegOperand(q), new RegOperand(lhs), new RegOperand(rhs)));
            ctx_.curBlock->insts.push_back(createInstr3(Operator::MUL, new RegOperand(t), new RegOperand(q), new RegOperand(rhs)));
            ctx_.curBlock->insts.push_back(createInstr3(Operator::SUB, new RegOperand(dst), new RegOperand(lhs), new RegOperand(t)));
            return;
        }

        Operator op = Operator::ADD;
        switch (inst.opcode)
        {
            case ME::Operator::ADD: op = Operator::ADD; break;
            case ME::Operator::SUB: op = Operator::SUB; break;
            case ME::Operator::MUL: op = Operator::MUL; break;
            case ME::Operator::DIV: op = Operator::SDIV; break;
            case ME::Operator::BITAND: op = Operator::AND; break;
            case ME::Operator::BITXOR: op = Operator::EOR; break;
            case ME::Operator::SHL: op = Operator::LSL; break;
            case ME::Operator::ASHR: op = Operator::ASR; break;
            case ME::Operator::LSHR: op = Operator::LSR; break;
            default: ERROR("Unsupported integer arithmetic opcode");
        }

        if ((inst.opcode == ME::Operator::SHL || inst.opcode == ME::Operator::ASHR || inst.opcode == ME::Operator::LSHR) &&
            rhsIsImm)
        {
            ctx_.curBlock->insts.push_back(
                createInstr3(op, new RegOperand(dst), new RegOperand(lhs), new ImmeOperand(rhsImm->value)));
            return;
        }

        Register rhs = getValueReg(inst.rhs, dt);
        ctx_.curBlock->insts.push_back(createInstr3(op, new RegOperand(dst), new RegOperand(lhs), new RegOperand(rhs)));
    }

    static int mapIcmpToCset(ME::ICmpOp c)
    {
        switch (c)
        {
            case ME::ICmpOp::EQ: return 0;
            case ME::ICmpOp::NE: return 1;
            case ME::ICmpOp::UGE: return 2;
            case ME::ICmpOp::ULT: return 3;
            case ME::ICmpOp::UGT: return 8;
            case ME::ICmpOp::ULE: return 9;
            case ME::ICmpOp::SGE: return 10;
            case ME::ICmpOp::SLT: return 11;
            case ME::ICmpOp::SGT: return 12;
            case ME::ICmpOp::SLE: return 13;
            default: return 0;
        }
    }

    void IRIsel::visit(ME::IcmpInst& inst)
    {
        using namespace BE::AArch64;

        auto* dstOp = dynamic_cast<ME::RegOperand*>(inst.res);
        if (!dstOp) return;
        Register dst = getOrCreateVReg(dstOp->regNum, BE::I32);

        auto* dt = toBEType(inst.dt);
        if (!dt) dt = BE::I32;
        Register lhs = getValueReg(inst.lhs, dt);

        if (auto* rhsI = dynamic_cast<ME::ImmeI32Operand*>(inst.rhs); rhsI && rhsI->value == 0)
        {
            // NOTE: GNU as rejects `cmp wzr, #0`. Use register form instead.
            auto zr = (dt == BE::I32) ? PR::wzr : PR::xzr;
            ctx_.curBlock->insts.push_back(createInstr2(Operator::CMP, new RegOperand(lhs), new RegOperand(zr)));
        }
        else
        {
            Register rhs = getValueReg(inst.rhs, dt);
            ctx_.curBlock->insts.push_back(createInstr2(Operator::CMP, new RegOperand(lhs), new RegOperand(rhs)));
        }

        ctx_.curBlock->insts.push_back(
            createInstr2(Operator::CSET, new RegOperand(dst), new ImmeOperand(mapIcmpToCset(inst.cond))));
    }

    static int mapFcmpToCset(ME::FCmpOp c)
    {
        switch (c)
        {
            case ME::FCmpOp::OEQ: return 0;
            case ME::FCmpOp::ONE: return 1;
            case ME::FCmpOp::OGE: return 10;
            case ME::FCmpOp::OLT: return 11;
            case ME::FCmpOp::OGT: return 12;
            case ME::FCmpOp::OLE: return 13;
            default: return 0;
        }
    }

    void IRIsel::visit(ME::FcmpInst& inst)
    {
        using namespace BE::AArch64;
        auto* dstOp = dynamic_cast<ME::RegOperand*>(inst.res);
        if (!dstOp) return;
        Register dst = getOrCreateVReg(dstOp->regNum, BE::I32);

        auto* dt = toBEType(inst.dt);
        if (!dt) dt = BE::F32;
        Register lhs = getValueReg(inst.lhs, dt);
        Register rhs = getValueReg(inst.rhs, dt);
        ctx_.curBlock->insts.push_back(createInstr2(Operator::FCMP, new RegOperand(lhs), new RegOperand(rhs)));
        ctx_.curBlock->insts.push_back(
            createInstr2(Operator::CSET, new RegOperand(dst), new ImmeOperand(mapFcmpToCset(inst.cond))));
    }

    void IRIsel::visit(ME::BrUncondInst& inst)
    {
        using namespace BE::AArch64;
        auto* lb = dynamic_cast<ME::LabelOperand*>(inst.target);
        if (!lb) return;
        ctx_.curBlock->insts.push_back(createInstr1(Operator::B, new LabelOperand(static_cast<int>(lb->lnum))));
    }

    void IRIsel::visit(ME::BrCondInst& inst)
    {
        using namespace BE::AArch64;
        auto* t = dynamic_cast<ME::LabelOperand*>(inst.trueTar);
        auto* f = dynamic_cast<ME::LabelOperand*>(inst.falseTar);
        if (!t || !f) return;
        Register c = getValueReg(inst.cond, BE::I32);
        // NOTE: GNU as rejects `cmp wzr, #0`. Use register form instead.
        ctx_.curBlock->insts.push_back(createInstr2(Operator::CMP, new RegOperand(c), new RegOperand(PR::wzr)));
        ctx_.curBlock->insts.push_back(createInstr1(Operator::BNE, new LabelOperand(static_cast<int>(t->lnum))));
        ctx_.curBlock->insts.push_back(createInstr1(Operator::B, new LabelOperand(static_cast<int>(f->lnum))));
    }

    void IRIsel::visit(ME::CallInst& inst)
    {
        using namespace BE::AArch64;

        // ---------------------------------------------------------------------
        // LLVM Intrinsics 处理（Advanced 组必需）
        // ---------------------------------------------------------------------
        // 中端在优化/降低过程中，可能会生成类似 `llvm.memset.p0.i32` / `llvm.memcpy.*` 这样的“LLVM 内建函数”。
        // 在走 LLVM IR -> clang 的路径里，这些会被 clang/llc 进一步展开或替换，所以不会出现在最终链接阶段。
        // 但我们当前走的是：SysY -> AArch64 汇编（自写后端）-> aarch64-linux-gnu-gcc 链接。
        // gcc/ld 并不知道 `llvm.memset.*` 这些符号，因此会出现 Link Error：undefined reference。
        //
        // 解决办法：在后端把这些 intrinsic 映射到标准 C 库函数（memset/memcpy/memmove）。
        // 多传几个参数在 AAPCS64 下是安全的（callee 只取需要的前几个），因此我们只保证前三个参数正确即可。
        auto isPrefix = [](const std::string& s, const std::string& p) {
            return s.size() >= p.size() && s.compare(0, p.size(), p) == 0;
        };

        if (isPrefix(inst.funcName, "llvm.memset"))
        {
            // memset(void* dst, int val, size_t n)
            if (inst.args.size() >= 3)
            {
                Register dst = getValueReg(inst.args[0].second, BE::I64);
                Register val = getValueReg(inst.args[1].second, BE::I32);
                Register len = getValueReg(inst.args[2].second, BE::I64);

                ctx_.curBlock->insts.push_back(BE::AArch64::createMove(new RegOperand(Register(0, BE::I64, false)), new RegOperand(dst)));
                ctx_.curBlock->insts.push_back(BE::AArch64::createMove(new RegOperand(Register(1, BE::I32, false)), new RegOperand(val)));
                ctx_.curBlock->insts.push_back(BE::AArch64::createMove(new RegOperand(Register(2, BE::I64, false)), new RegOperand(len)));
            }
            ctx_.curBlock->insts.push_back(createInstr1(Operator::BL, new SymbolOperand("memset")));
            return;
        }

        if (isPrefix(inst.funcName, "llvm.memcpy") || isPrefix(inst.funcName, "llvm.memmove"))
        {
            // memcpy/memmove(void* dst, const void* src, size_t n)
            const char* sym = isPrefix(inst.funcName, "llvm.memmove") ? "memmove" : "memcpy";
            if (inst.args.size() >= 3)
            {
                Register dst = getValueReg(inst.args[0].second, BE::I64);
                Register src = getValueReg(inst.args[1].second, BE::I64);
                Register len = getValueReg(inst.args[2].second, BE::I64);

                ctx_.curBlock->insts.push_back(BE::AArch64::createMove(new RegOperand(Register(0, BE::I64, false)), new RegOperand(dst)));
                ctx_.curBlock->insts.push_back(BE::AArch64::createMove(new RegOperand(Register(1, BE::I64, false)), new RegOperand(src)));
                ctx_.curBlock->insts.push_back(BE::AArch64::createMove(new RegOperand(Register(2, BE::I64, false)), new RegOperand(len)));
            }
            ctx_.curBlock->insts.push_back(createInstr1(Operator::BL, new SymbolOperand(sym)));
            return;
        }

        // Reserve outgoing args area if needed
        int extraStack = 0;
        int intIdx   = 0;
        int fpIdx    = 0;

        for (auto& [argTy, argOp] : inst.args)
        {
            auto* dt = toBEType(argTy);
            if (dt == BE::F32 || dt == BE::F64)
            {
                if (fpIdx >= A64_FPR_ARG_COUNT) extraStack++;
                fpIdx++;
            }
            else
            {
                if (intIdx >= A64_GPR_ARG_COUNT) extraStack++;
                intIdx++;
            }
        }

        if (extraStack > 0) ctx_.curFunc->frameInfo.setParamAreaSize(extraStack * 8);

        // Move args
        intIdx = 0;
        fpIdx  = 0;
        int stackOff = 0;
        for (auto& [argTy, argOp] : inst.args)
        {
            auto* dt = toBEType(argTy);
            if (dt == BE::F32 || dt == BE::F64)
            {
                Register v = getValueReg(argOp, dt);
                if (fpIdx < A64_FPR_ARG_COUNT)
                {
                    Register phys(fpIdx, dt, false);
                    ctx_.curBlock->insts.push_back(
                        createInstr2(Operator::FMOV, new RegOperand(phys), new RegOperand(v)));
                }
                else
                {
                    // spill arg to outgoing area (linear layout)
                    ctx_.curBlock->insts.push_back(
                        createInstr2(Operator::STR, new RegOperand(v), new MemOperand(PR::sp, stackOff)));
                    stackOff += 8;
                }
                fpIdx++;
            }
            else
            {
                Register v = getValueReg(argOp, dt ? dt : BE::I32);
                if (intIdx < A64_GPR_ARG_COUNT)
                {
                    Register phys(intIdx, (dt == BE::I64 || dt == BE::PTR) ? BE::I64 : BE::I32, false);
                    ctx_.curBlock->insts.push_back(
                        BE::AArch64::createMove(new RegOperand(phys), new RegOperand(v)));
                }
                else
                {
                    ctx_.curBlock->insts.push_back(
                        createInstr2(Operator::STR, new RegOperand(v), new MemOperand(PR::sp, stackOff)));
                    stackOff += 8;
                }
                intIdx++;
            }
        }

        ctx_.curBlock->insts.push_back(createInstr1(Operator::BL, new SymbolOperand(inst.funcName)));

        // Move return value
        auto* retDt = toBEType(inst.retType);
        if (retDt && inst.res)
        {
            auto* ro = dynamic_cast<ME::RegOperand*>(inst.res);
            if (!ro) return;
            Register dst = getOrCreateVReg(ro->regNum, retDt);
            if (retDt == BE::F32 || retDt == BE::F64)
            {
                Register phys(0, retDt, false);
                ctx_.curBlock->insts.push_back(
                    createInstr2(Operator::FMOV, new RegOperand(dst), new RegOperand(phys)));
            }
            else
            {
                Register phys(0, (retDt == BE::I64 || retDt == BE::PTR) ? BE::I64 : BE::I32, false);
                ctx_.curBlock->insts.push_back(
                    BE::AArch64::createMove(new RegOperand(dst), new RegOperand(phys)));
            }
        }
    }

    void IRIsel::visit(ME::RetInst& inst)
    {
        using namespace BE::AArch64;

        auto* rt = toBEType(inst.rt);
        if (rt && inst.res)
        {
            Register v = getValueReg(inst.res, rt);
            if (rt == BE::F32 || rt == BE::F64)
            {
                Register phys(0, rt, false);
                ctx_.curBlock->insts.push_back(
                    createInstr2(Operator::FMOV, new RegOperand(phys), new RegOperand(v)));
            }
            else
            {
                Register phys(0, (rt == BE::I64 || rt == BE::PTR) ? BE::I64 : BE::I32, false);
                ctx_.curBlock->insts.push_back(
                    BE::AArch64::createMove(new RegOperand(phys), new RegOperand(v)));
            }
        }
        ctx_.curBlock->insts.push_back(createInstr0(Operator::RET));
    }

    void IRIsel::visit(ME::GEPInst& inst)
    {
        using namespace BE::AArch64;
        auto* dstOp = dynamic_cast<ME::RegOperand*>(inst.res);
        if (!dstOp) return;

        Register dst = getOrCreateVReg(dstOp->regNum, BE::I64);

        Register base;
        if (auto* g = dynamic_cast<ME::GlobalOperand*>(inst.basePtr))
        {
            base = BE::getVReg(BE::I64);
            ctx_.curBlock->insts.push_back(createInstr2(Operator::LA, new RegOperand(base), new SymbolOperand(g->name)));
        }
        else if (auto* ro = dynamic_cast<ME::RegOperand*>(inst.basePtr))
        {
            if (ctx_.allocaPtrRegs.count(ro->regNum))
                base = materializeStackAddress(ro->regNum);
            else
                base = getOrCreateVReg(ro->regNum, BE::I64);
        }
        else { ERROR("Unsupported GEP base pointer"); }

        // -----------------------------------------------------------------
        // 计算 GEP 的线性偏移（以“元素个数”为单位），再乘以 elemSize 转成字节。
        //
        // 重要：inst.dims 表示 basePtr 指向的“数组类型”的维度信息，打印形式类似：
        //   getelementptr [d0 x [d1 x ... dt]], ptr base, idxType idx0, idxType idx1, ...
        //
        // 在 LLVM 风格的 GEP 里，常见有两种索引形态：
        //   1) idxs.size() == dims.size() + 1
        //      - 例如局部数组 a[10][20]： idxs = {0, i, j}
        //      - 例如形参 int a[][20]：   dims = {20}, idxs = {i, j}
        //      这时第 0 个索引的步长应为 prod(dims)（整个数组对象的元素数），
        //      后续索引步长依次为 prod(dims[k..])。
        //
        //   2) idxs.size() == dims.size()
        //      - 某些情形下不带“leading 0”，此时步长从 prod(dims[1..]) 开始。
        //
        // 之前的实现把 stride 仅按 dims 计算为 {prod(dims[1..]), prod(dims[2..]), ...}
        // 并直接与 idxs 的下标对齐，这会在 dims.size()==1 且 idxs.size()==2（形参二维数组）
        // 时把 i 的步长错误当成 1，导致大量数组用例 WA/RE。
        // -----------------------------------------------------------------
        int elemSize = dataTypeSize(toBEType(inst.dt));

        Register idxAcc = BE::getVReg(BE::I64);
        emitLoadImmInt(ctx_.curBlock, idxAcc, 0);

        auto prodFrom = [&](size_t start) -> int64_t {
            int64_t p = 1;
            for (size_t k = start; k < inst.dims.size(); ++k) p *= static_cast<int64_t>(inst.dims[k]);
            return p;
        };

        const size_t nDims  = inst.dims.size();
        const size_t nIdxs  = inst.idxs.size();

        for (size_t i = 0; i < nIdxs; ++i)
        {
            Register idxv = getValueReg(inst.idxs[i], BE::I64);

            int64_t mulElems = 1;
            if (nDims == 0)
            {
                mulElems = 1;
            }
            else if (nIdxs == nDims + 1)
            {
                // 形态 1：包含 leading index
                if (i == 0)
                    mulElems = prodFrom(0);
                else if (i <= nDims)
                    mulElems = prodFrom(i);
                else
                    mulElems = 1;
            }
            else
            {
                // 形态 2：不包含 leading index（尽量按维度对齐）
                if (i < nDims)
                    mulElems = prodFrom(i + 1);
                else
                    mulElems = 1;
            }

            if (mulElems != 1)
            {
                Register mulReg = BE::getVReg(BE::I64);
                emitLoadImmInt(ctx_.curBlock, mulReg, mulElems);
                Register mul = BE::getVReg(BE::I64);
                ctx_.curBlock->insts.push_back(
                    createInstr3(Operator::MUL, new RegOperand(mul), new RegOperand(idxv), new RegOperand(mulReg)));
                ctx_.curBlock->insts.push_back(
                    createInstr3(Operator::ADD, new RegOperand(idxAcc), new RegOperand(idxAcc), new RegOperand(mul)));
            }
            else
            {
                ctx_.curBlock->insts.push_back(
                    createInstr3(Operator::ADD, new RegOperand(idxAcc), new RegOperand(idxAcc), new RegOperand(idxv)));
            }
        }

        Register byteOff = idxAcc;
        if (elemSize != 1)
        {
            Register es = BE::getVReg(BE::I64);
            emitLoadImmInt(ctx_.curBlock, es, elemSize);
            Register mul = BE::getVReg(BE::I64);
            ctx_.curBlock->insts.push_back(createInstr3(Operator::MUL, new RegOperand(mul), new RegOperand(idxAcc), new RegOperand(es)));
            byteOff = mul;
        }

        ctx_.curBlock->insts.push_back(createInstr3(Operator::ADD, new RegOperand(dst), new RegOperand(base), new RegOperand(byteOff)));
    }

    void IRIsel::visit(ME::SI2FPInst& inst)
    {
        using namespace BE::AArch64;
        auto* dstOp = dynamic_cast<ME::RegOperand*>(inst.dest);
        if (!dstOp) return;
        Register dst = getOrCreateVReg(dstOp->regNum, BE::F32);
        Register src = getValueReg(inst.src, BE::I32);
        ctx_.curBlock->insts.push_back(createInstr2(Operator::SCVTF, new RegOperand(dst), new RegOperand(src)));
    }

    void IRIsel::visit(ME::FP2SIInst& inst)
    {
        using namespace BE::AArch64;
        auto* dstOp = dynamic_cast<ME::RegOperand*>(inst.dest);
        if (!dstOp) return;
        Register dst = getOrCreateVReg(dstOp->regNum, BE::I32);
        Register src = getValueReg(inst.src, BE::F32);
        ctx_.curBlock->insts.push_back(createInstr2(Operator::FCVTZS, new RegOperand(dst), new RegOperand(src)));
    }

    void IRIsel::visit(ME::ZextInst& inst)
    {
        using namespace BE::AArch64;
        auto* dstOp = dynamic_cast<ME::RegOperand*>(inst.dest);
        if (!dstOp) return;
        auto* toDt = toBEType(inst.to);
        if (!toDt) toDt = BE::I32;
        Register dst = getOrCreateVReg(dstOp->regNum, toDt);
        Register src = getValueReg(inst.src, BE::I32);
        ctx_.curBlock->insts.push_back(BE::AArch64::createMove(new RegOperand(dst), new RegOperand(src)));
    }

    void IRIsel::visit(ME::PhiInst& inst)
    {
        auto* dstOp = dynamic_cast<ME::RegOperand*>(inst.res);
        if (!dstOp) return;
        auto* dt = toBEType(inst.dt);
        if (!dt) dt = BE::I32;

        Register dst = getOrCreateVReg(dstOp->regNum, dt);
        auto* phi = new BE::PhiInst(dst);
        for (auto& [labelOp, valOp] : inst.incomingVals)
        {
            auto* lb = dynamic_cast<ME::LabelOperand*>(labelOp);
            if (!lb) continue;

            Operand* src = nullptr;
            if (auto* vro = dynamic_cast<ME::RegOperand*>(valOp))
            {
                if (ctx_.allocaPtrRegs.count(vro->regNum))
                {
                    // address as value
                    auto addr = materializeStackAddress(vro->regNum);
                    src = new RegOperand(addr);
                }
                else
                {
                    src = new RegOperand(getOrCreateVReg(vro->regNum, dt));
                }
            }
            else if (auto* ii = dynamic_cast<ME::ImmeI32Operand*>(valOp))
            {
                // Keep as integer immediate; phi elimination will materialize if needed
                src = new I32Operand(ii->value);
            }
            else if (auto* ff = dynamic_cast<ME::ImmeF32Operand*>(valOp))
            {
                src = new F32Operand(ff->value);
            }
            else
            {
                ERROR("Unsupported phi incoming operand");
            }

            phi->incomingVals.emplace(static_cast<uint32_t>(lb->lnum), src);
        }
        ctx_.curBlock->insts.push_back(phi);
    }

    void IRIsel::visit(ME::GlbVarDeclInst& inst)
    {
        ERROR("Global variable declarations should not appear in IR during instruction selection.");
    }
    void IRIsel::visit(ME::FuncDeclInst& inst)
    {
        ERROR("Function declarations should not appear in IR during instruction selection.");
    }
    void IRIsel::visit(ME::FuncDefInst& inst)
    {
        ERROR("Function definitions should not appear in IR during instruction selection.");
    }
}  // namespace BE::AArch64
