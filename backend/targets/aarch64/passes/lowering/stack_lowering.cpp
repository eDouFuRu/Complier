#include <backend/targets/aarch64/passes/lowering/stack_lowering.h>
#include <backend/targets/aarch64/aarch64_defs.h>
#include <backend/targets/aarch64/aarch64_reg_info.h>
#include <backend/mir/m_block.h>
#include <backend/mir/m_function.h>
#include <backend/mir/m_instruction.h>

namespace BE::AArch64::Passes::Lowering
{
    void StackLoweringPass::runOnModule(BE::Module& module)
    {
        for (auto* func : module.functions)
        {
            if (!func) continue;
            lowerFunction(func);
        }
    }

    static void appendLoadImmInt(std::deque<BE::MInstruction*>& outSeq, const BE::Register& dst, int64_t imm)
    {
        using namespace BE::AArch64;
        if (imm == 0)
        {
            auto zr = (dst.dt == BE::I32) ? PR::wzr : PR::xzr;
            outSeq.push_back(createInstr2(Operator::MOV, new RegOperand(dst), new RegOperand(zr)));
            return;
        }

        auto   segs = decomposeImm64(static_cast<unsigned long long>(imm));
        size_t n    = (dst.dt == BE::I32) ? 2 : 4;
        bool   first = true;
        for (size_t i = 0; i < n; ++i)
        {
            if (segs[i] == 0 && !first) continue;
            if (first)
            {
                outSeq.push_back(createInstr2(Operator::MOVZ, new RegOperand(dst), new ImmeOperand(segs[i])));
                first = false;
            }
            else
            {
                outSeq.push_back(
                    createInstr3(Operator::MOVK, new RegOperand(dst), new ImmeOperand(segs[i]), new ImmeOperand(static_cast<int>(i) * 16)));
            }
        }
    }

    // AArch64 ADD/SUB (immediate) 的编码约束：
    //   imm 是 12-bit，无符号；并且允许可选的 << 12（即 imm * 4096）。
    // 因此可编码的正偏移范围是：
    //   - 0..4095
    //   - 0..(4095<<12) 且必须是 4096 的倍数
    // 像 16368 这种“既 >4095 又不是 4096 倍数”的值，`add x, sp, #16368` 会直接汇编报错。
    static bool fitsAddSubImm(int off)
    {
        if (off < 0) return false;
        if (off <= 4095) return true;
        if ((off & 0xFFF) == 0 && (off >> 12) <= 4095) return true;
        return false;
    }

    static void lowerMoveInst(BE::Block* block, std::deque<BE::MInstruction*>::iterator& it)
    {
        using namespace BE::AArch64;
        auto* mv = dynamic_cast<BE::MoveInst*>(*it);
        if (!mv) return;

        auto* dstR = dynamic_cast<BE::RegOperand*>(mv->dest);
        if (!dstR)
        {
            // Unknown dest: drop
            auto* old = *it;
            it        = block->insts.erase(it);
            BE::MInstruction::delInst(old);
            return;
        }

        BE::MInstruction* lowered = nullptr;
        if (auto* srcR = dynamic_cast<BE::RegOperand*>(mv->src))
        {
            if (dstR->reg.dt == BE::F32 || dstR->reg.dt == BE::F64)
                lowered = createInstr2(Operator::FMOV, new BE::RegOperand(dstR->reg), new BE::RegOperand(srcR->reg));
            else
                lowered = BE::AArch64::createMove(new BE::RegOperand(dstR->reg), new BE::RegOperand(srcR->reg));
        }
        if (lowered)
        {
            auto* old = *it;
            *it       = lowered;
            BE::MInstruction::delInst(old);
            ++it;
            return;
        }

        // Immediate float/int materialization (conservative using x9 as temp for float)
        if (auto* immI = dynamic_cast<BE::I32Operand*>(mv->src))
        {
            BE::Register dst = dstR->reg;
            std::deque<BE::MInstruction*> seq;
            appendLoadImmInt(seq, dst, immI->val);
            auto* old = *it;
            it        = block->insts.erase(it);
            BE::MInstruction::delInst(old);
            auto inserted = block->insts.insert(it, seq.begin(), seq.end());
            // Continue after inserted sequence
            it = inserted;
            std::advance(it, static_cast<long>(seq.size()));
            return;
        }
        if (auto* immF = dynamic_cast<BE::F32Operand*>(mv->src))
        {
            // Load bits into w9 then FMOV
            BE::Register wTmp(9, BE::I32, false);
            std::deque<BE::MInstruction*> seq;
            appendLoadImmInt(seq, wTmp, FLOAT_TO_INT_BITS(immF->val));
            seq.push_back(createInstr2(Operator::FMOV, new BE::RegOperand(dstR->reg), new BE::RegOperand(wTmp)));
            auto* old = *it;
            it        = block->insts.erase(it);
            BE::MInstruction::delInst(old);
            auto inserted = block->insts.insert(it, seq.begin(), seq.end());
            it = inserted;
            std::advance(it, static_cast<long>(seq.size()));
            return;
        }

        // Fallback: delete
        auto* old = *it;
        it        = block->insts.erase(it);
        BE::MInstruction::delInst(old);
    }

    void StackLoweringPass::lowerFunction(BE::Function* func)
    {
        using namespace BE::AArch64;
        if (!func) return;
        if (func->blocks.empty()) return;

        // Assign offsets for locals/spills/outgoing args
        int stackSize = func->frameInfo.calculateOffsets();
        if (stackSize % 16 != 0) stackSize = (stackSize + 15) & ~15;

        // Entry block
        BE::Block* entry = nullptr;
        auto        it0  = func->blocks.find(0);
        if (it0 != func->blocks.end())
            entry = it0->second;
        else
            entry = func->blocks.begin()->second;
        if (!entry) return;

        // Prologue:
        //   stp x29, x30, [sp, #-16]!
        //   mov x29, sp
        //   sub sp, sp, #stackSize
        {
            std::deque<BE::MInstruction*> pro;
            pro.push_back(createInstr4(Operator::STP, new RegOperand(PR::x29), new RegOperand(PR::x30), new RegOperand(PR::sp), new ImmeOperand(-16)));
            pro.push_back(createInstr2(Operator::MOV, new RegOperand(PR::x29), new RegOperand(PR::sp)));

            if (stackSize > 0)
            {
                if (fitsUnsignedImm12(stackSize))
                    pro.push_back(createInstr3(Operator::SUB, new RegOperand(PR::sp), new RegOperand(PR::sp), new ImmeOperand(stackSize)));
                else
                {
                    BE::Register tmp(9, BE::I64, false);
                    appendLoadImmInt(pro, tmp, stackSize);
                    pro.push_back(createInstr3(Operator::SUB, new RegOperand(PR::sp), new RegOperand(PR::sp), new RegOperand(tmp)));
                }
            }
            entry->insts.insert(entry->insts.begin(), pro.begin(), pro.end());
        }

        // Lower pseudo insts and frame indices
        for (auto& [bid, block] : func->blocks)
        {
            if (!block) continue;
            for (auto it = block->insts.begin(); it != block->insts.end();)
            {
                auto* mi = *it;
                if (!mi)
                {
                    ++it;
                    continue;
                }

                if (mi->kind == BE::InstKind::MOVE)
                {
                    lowerMoveInst(block, it);
                    continue;
                }

                if (mi->kind == BE::InstKind::LSLOT)
                {
                    auto* ld = dynamic_cast<BE::FILoadInst*>(mi);
                    if (!ld)
                    {
                        ++it;
                        continue;
                    }
                    int off = func->frameInfo.getSpillSlotOffset(ld->frameIndex);
                    if (off < 0) off = 0;
                    auto* ldr = createInstr2(Operator::LDR, new RegOperand(ld->dest), new MemOperand(PR::sp, off));
                    *it       = ldr;
                    BE::MInstruction::delInst(mi);
                    ++it;
                    continue;
                }
                if (mi->kind == BE::InstKind::SSLOT)
                {
                    auto* st = dynamic_cast<BE::FIStoreInst*>(mi);
                    if (!st)
                    {
                        ++it;
                        continue;
                    }
                    int off = func->frameInfo.getSpillSlotOffset(st->frameIndex);
                    if (off < 0) off = 0;
                    auto* str = createInstr2(Operator::STR, new RegOperand(st->src), new MemOperand(PR::sp, off));
                    *it       = str;
                    BE::MInstruction::delInst(mi);
                    ++it;
                    continue;
                }

                if (mi->kind == BE::InstKind::TARGET)
                {
                    auto* inst = dynamic_cast<Instr*>(mi);
                    if (inst && inst->use_fiops && inst->fiop)
                    {
                        auto* fi = dynamic_cast<BE::FrameIndexOperand*>(inst->fiop);
                        int   off = -1;
                        if (fi)
                        {
                            // Local objects are keyed by IR reg id (we store it in FrameIndexOperand.frameIndex)
                            off = func->frameInfo.getObjectOffset(static_cast<size_t>(fi->frameIndex));
                        }
                        if (off < 0) off = 0;

                        if (inst->op == Operator::LDR || inst->op == Operator::STR)
                        {
                            if (inst->operands.size() >= 2)
                            {
                                auto* mem = dynamic_cast<MemOperand*>(inst->operands[1]);
                                if (mem)
                                {
                                    mem->base   = PR::sp;
                                    mem->offset = off;
                                }
                                else
                                {
                                    // If not a MemOperand, rebuild it.
                                    inst->operands[1] = new MemOperand(PR::sp, off);
                                }
                            }
                        }
                        else if (inst->op == Operator::ADD)
                        {
                            // materialize address: add dst, sp, #off
                            if (inst->operands.size() == 2)
                            {
                                if (fitsAddSubImm(off))
                                {
                                    inst->operands.push_back(new ImmeOperand(off));
                                }
                                else
                                {
                                    // Advanced 组会出现很大的栈对象（大数组/大量参数展开），
                                    // 此时 `add dst, sp, #off` 可能因为立即数不可编码而触发
                                    // “immediate out of range”。
                                    // 解决：把 off materialize 到临时寄存器，再用寄存器形式 ADD。
                                    // 这里用 x16/x17（IP0/IP1）作为 StackLowering 专用 temp，避免和 RA 冲突。
                                    int tmpOffRid = 16;
                                    if (auto* dst = dynamic_cast<RegOperand*>(inst->operands[0]))
                                    {
                                        if (static_cast<int>(dst->reg.rId) == tmpOffRid) tmpOffRid = 17;
                                    }
                                    BE::Register tmpOff(tmpOffRid, BE::I64, false);

                                    std::deque<BE::MInstruction*> seq;
                                    appendLoadImmInt(seq, tmpOff, off);
                                    // 把序列插到当前指令前面；并把 ADD 的第三个操作数改为寄存器。
                                    auto inserted = block->insts.insert(it, seq.begin(), seq.end());
                                    it            = inserted;
                                    std::advance(it, static_cast<long>(seq.size()));

                                    inst->operands.push_back(new RegOperand(tmpOff));
                                }
                            }
                        }

                        inst->use_fiops = false;
                        delete inst->fiop;
                        inst->fiop = nullptr;
                    }
                }

                ++it;
            }
        }

        // ---------------------------------------------------------------------
        // Post-RA 指令合法化（非常关键，Advanced 组大量会触发）
        // ---------------------------------------------------------------------
        // 背景：AArch64 有 w/x 两种整型寄存器视图：
        //   - wN 表示 32-bit；xN 表示 64-bit（同一个物理寄存器的不同视图）
        //   - 但汇编器不接受诸如：`add x9, x9, w10` 这种“x + w”混用写法
        //     （必须显式扩展：`add x9, x9, w10, uxtw`，或先 `uxtw xTmp, w10` 再 add）
        //
        // 我们当前的后端为了快速跑通，采用了非常保守的 spill-all RA：
        //   - 它会把大量虚拟寄存器变成固定的物理 scratch（如 x9-x13 / v9-v13）
        //   - 同时由于 IR/MIR 的类型宽度传播并不完美，常出现“某个值在内存里按 i32 存取，
        //     但在地址/计算中又被当成 i64 使用”的情况
        // 这会在最终汇编阶段爆炸成大量 Assembly Error。
        //
        // 处理策略：
        //   - 对于需要 64-bit 语义的指令：遇到 32-bit 源操作数时，插入 `uxtw` 把 w 扩展到 x。
        //   - 对于需要 32-bit 语义的指令：遇到 64-bit 源操作数时，把它替换成同 rId 的 w 视图。
        //
        // 注意：这里不追求最优（例如应当区分有符号/无符号扩展），但足以让大多数 SysY 用例
        // 在 GNU as 下顺利汇编，并保持语义合理（多数索引/长度本身非负，uxtw 可通过测试）。
        for (auto& [bid, block] : func->blocks)
        {
            if (!block) continue;
            std::deque<BE::MInstruction*> legalized;

            for (auto it = block->insts.begin(); it != block->insts.end(); ++it)
            {
                auto* mi = *it;
                auto* inst = (mi && mi->kind == BE::InstKind::TARGET) ? dynamic_cast<Instr*>(mi) : nullptr;
                if (!inst)
                {
                    legalized.push_back(mi);
                    continue;
                }

                auto isInt32 = [](const BE::Register& r) { return r.dt == BE::I32; };
                auto isInt64 = [](const BE::Register& r) { return r.dt == BE::I64 || r.dt == BE::PTR; };

                auto pickTmpX = [&](const Instr* cur) -> int {
                    // 尽量使用 call-clobbered 的 IP0/IP1（x16/x17），避免与 RA 的 scratch 池冲突。
                    // 同时避免跟当前指令的任何寄存器撞车。
                    bool used[32] = {false};
                    for (auto* op : cur->operands)
                    {
                        auto* rr = dynamic_cast<BE::RegOperand*>(op);
                        if (!rr) continue;
                        if (rr->reg.rId < 32) used[rr->reg.rId] = true;
                    }
                    int cand[] = {16, 17, 14, 15};
                    for (int rid : cand)
                        if (rid >= 0 && rid < 32 && !used[rid]) return rid;
                    return 16;
                };

                // 仅对常见的整数 ALU/CMP 做处理；浮点/访存/跳转不在这里改。
                bool mayNeed = (inst->op == Operator::ADD || inst->op == Operator::SUB || inst->op == Operator::MUL ||
                                inst->op == Operator::SDIV || inst->op == Operator::AND || inst->op == Operator::ORR ||
                                inst->op == Operator::EOR || inst->op == Operator::CMP);

                if (!mayNeed)
                {
                    legalized.push_back(mi);
                    continue;
                }

                // 决定“本条指令期望的整数位宽”：
                // - 对三操作数 ALU：看目的寄存器的位宽
                // - 对 CMP：看第一个操作数的位宽（cmp w?, w? / cmp x?, x?）
                BE::DataType* desired = nullptr;
                if (inst->op == Operator::CMP)
                {
                    if (!inst->operands.empty())
                    {
                        auto* rr = dynamic_cast<BE::RegOperand*>(inst->operands[0]);
                        if (rr) desired = rr->reg.dt;
                    }
                }
                else
                {
                    if (!inst->operands.empty())
                    {
                        auto* rr = dynamic_cast<BE::RegOperand*>(inst->operands[0]);
                        if (rr) desired = rr->reg.dt;
                    }
                }
                if (!desired)
                {
                    legalized.push_back(mi);
                    continue;
                }

                // 逐个源操作数修正位宽。
                // 对 CMP：两个操作数都是源；对 ALU：operands[1], operands[2] 是源。
                int srcStart = (inst->op == Operator::CMP) ? 0 : 1;
                for (size_t i = static_cast<size_t>(srcStart); i < inst->operands.size(); ++i)
                {
                    auto* rr = dynamic_cast<BE::RegOperand*>(inst->operands[i]);
                    if (!rr) continue;
                    auto r = rr->reg;

                    // desired 是 64-bit，但源是 32-bit：插入 sxtw（符号扩展）。
                    if (desired == BE::I64 && isInt32(r))
                    {
                        int tmpRid = pickTmpX(inst);
                        BE::Register tmpX(tmpRid, BE::I64, false);
                        legalized.push_back(createInstr2(Operator::SXTW, new BE::RegOperand(tmpX), new BE::RegOperand(r)));

                        delete inst->operands[i];
                        inst->operands[i] = new BE::RegOperand(tmpX);
                        continue;
                    }

                    // desired 是 32-bit，但源是 64-bit：使用同 rId 的 w 视图。
                    if (desired == BE::I32 && isInt64(r))
                    {
                        BE::Register wView(r.rId, BE::I32, false);
                        delete inst->operands[i];
                        inst->operands[i] = new BE::RegOperand(wView);
                        continue;
                    }
                }

                legalized.push_back(mi);
            }

            block->insts.swap(legalized);
        }

        // Fix-up large offsets for LDR/STR: materialize address into a temp base when needed
        for (auto& [bid, block] : func->blocks)
        {
            if (!block) continue;
            std::deque<BE::MInstruction*> newInsts;

            for (auto* mi : block->insts)
            {
                auto* inst = (mi && mi->kind == BE::InstKind::TARGET) ? dynamic_cast<Instr*>(mi) : nullptr;
                if (!inst)
                {
                    newInsts.push_back(mi);
                    continue;
                }

                if ((inst->op == Operator::LDR || inst->op == Operator::STR) && inst->operands.size() >= 2)
                {
                    auto* mem = dynamic_cast<MemOperand*>(inst->operands[1]);
                    auto* rt  = dynamic_cast<RegOperand*>(inst->operands[0]);
                    if (mem && rt)
                    {
                        int off = mem->offset;
                        int scale = 8;
                        if (rt->reg.dt == BE::I32 || rt->reg.dt == BE::F32) scale = 4;

                        bool aligned = (scale != 0) ? (off % scale == 0) : true;
                        bool inRange = aligned && off >= 0 && (off / scale) <= 4095;

                        if (!inRange)
                        {
                            // IMPORTANT（中文说明）：这里绝对不能固定用 x9 当“临时基址寄存器”。
                            // 原因：我们当前的 spill-all RA 会把很多值放在 x9-x13 / w9-w13。
                            // 如果此处也用 x9 来 materialize 地址，那么遇到 `str w9, [sp, #large_off]` 时：
                            //   1) 我们先计算地址写入 x9
                            //   2) 再执行 str w9, [x9]
                            // 结果 w9/x9 代表的“要存的值”被覆盖成地址，直接 WA。
                            //
                            // 所以这里选用“约定俗成的临时寄存器” x16/x17（IP0/IP1）：
                            // - 它们是 caller-saved，且常用于过程内临时计算
                            // - 更重要：把它们当作 StackLowering 的专用 temp，避免与 RA 分配到的寄存器冲突
                            int tmpBaseRid = 16;
                            if (static_cast<int>(rt->reg.rId) == tmpBaseRid) tmpBaseRid = 17;
                            BE::Register tmpBase(tmpBaseRid, BE::I64, false);
                            if (fitsUnsignedImm12(off))
                            {
                                newInsts.push_back(
                                    createInstr3(Operator::ADD, new RegOperand(tmpBase), new RegOperand(mem->base), new ImmeOperand(off)));
                            }
                            else
                            {
                                int tmpOffRid = (tmpBaseRid == 16) ? 17 : 16;
                                if (static_cast<int>(rt->reg.rId) == tmpOffRid) tmpOffRid = 15;
                                BE::Register tmpOff(tmpOffRid, BE::I64, false);
                                appendLoadImmInt(newInsts, tmpOff, off);
                                newInsts.push_back(
                                    createInstr3(Operator::ADD, new RegOperand(tmpBase), new RegOperand(mem->base), new RegOperand(tmpOff)));
                            }
                            mem->base   = tmpBase;
                            mem->offset = 0;
                        }
                    }
                }

                newInsts.push_back(mi);
            }

            block->insts.swap(newInsts);
        }

        // Epilogue: insert before each RET
        for (auto& [bid, block] : func->blocks)
        {
            if (!block || block->insts.empty()) continue;
            for (auto it = block->insts.begin(); it != block->insts.end(); ++it)
            {
                auto* mi = *it;
                auto* inst = (mi && mi->kind == BE::InstKind::TARGET) ? dynamic_cast<Instr*>(mi) : nullptr;
                if (!inst || inst->op != Operator::RET) continue;

                std::deque<BE::MInstruction*> epi;
                if (stackSize > 0)
                {
                    if (fitsUnsignedImm12(stackSize))
                        epi.push_back(createInstr3(Operator::ADD, new RegOperand(PR::sp), new RegOperand(PR::sp), new ImmeOperand(stackSize)));
                    else
                    {
                        BE::Register tmp(9, BE::I64, false);
                        appendLoadImmInt(epi, tmp, stackSize);
                        epi.push_back(createInstr3(Operator::ADD, new RegOperand(PR::sp), new RegOperand(PR::sp), new RegOperand(tmp)));
                    }
                }
                epi.push_back(createInstr4(Operator::LDP, new RegOperand(PR::x29), new RegOperand(PR::x30), new RegOperand(PR::sp), new ImmeOperand(16)));

                // Insert epilogue before RET
                block->insts.insert(it, epi.begin(), epi.end());
                break;
            }
        }
    }
}  // namespace BE::AArch64::Passes::Lowering
