#include <backend/ra/linear_scan.h>
#include <backend/mir/m_function.h>
#include <backend/mir/m_instruction.h>
#include <backend/mir/m_block.h>
#include <backend/mir/m_defs.h>
#include <backend/target/target_reg_info.h>
#include <backend/target/target_instr_adapter.h>
#include <backend/common/cfg.h>
#include <backend/common/cfg_builder.h>
#include <utils/dynamic_bitset.h>
#include <debug.h>

#include <map>
#include <set>
#include <unordered_map>
#include <deque>
#include <algorithm>

namespace BE::RA
{
    /*
     * 线性扫描寄存器分配（Linear Scan）教学版说明
     *
     * 目标：将每个虚拟寄存器（vreg）的活跃区间映射到目标机的物理寄存器或栈槽（溢出）。
     *
     * 核心步骤（整数/浮点分开执行，流程相同）：
     * 1) 指令线性化与编号：为函数内所有指令分配全局顺序号，记录每个基本块的 [start, end) 区间，
     *    同时收集调用点（callPoints），用于偏好分配被调用者保存寄存器（callee-saved）。
     * 2) 构建 USE/DEF：枚举每条指令的使用与定义寄存器，聚合到基本块级的 USE/DEF 集合。
     * 3) 活跃性分析：在 CFG 上迭代 IN/OUT，满足 IN = USE ∪ (OUT − DEF) 直至收敛。
     * 4) 活跃区间构建：按基本块从后向前，根据 IN/OUT 与指令次序，累积每个 vreg 的若干 [start, end) 段并合并。
     * 5) 标记跨调用：若区间与任意调用点重叠（交叉），标记 crossesCall=true，以便后续优先使用被调用者保存寄存器。
     * 6) 线性扫描分配：将区间按起点排序，维护活动集合 active；到达新区间时先移除已过期区间，然后
     *    尝试选择空闲物理寄存器；若无空闲则选择一个区间溢出（常见启发：溢出“结束点更远”的区间）。
     * 7) 重写 MIR：对未分配物理寄存器的 use/def，在指令前/后插入 reload/spill，并用临时物理寄存器替换操作数。
     *
     * 提示：
     * - 通过 TargetInstrAdapter 提供的接口完成目标无关的指令读写。
     * - TargetRegInfo 提供了可分配寄存器集合、被调用者保存寄存器、保留寄存器等信息。
     */
    namespace
    {
        struct Segment
        {
            int start;
            int end;
            Segment(int s = 0, int e = 0) : start(s), end(e) {}
        };
        struct Interval
        {
            BE::Register         vreg;
            std::vector<Segment> segs;
            bool                 crossesCall = false;

            void addSegment(int s, int e)
            {
                if (s >= e) return;
                segs.emplace_back(s, e);
            }
            void merge()
            {
                if (segs.empty()) return;
                std::sort(segs.begin(), segs.end(), [](const Segment& a, const Segment& b) {
                    if (a.start != b.start) return a.start < b.start;
                    return a.end < b.end;
                });
                std::vector<Segment> merged;
                merged.push_back(segs[0]);
                for (size_t i = 1; i < segs.size(); ++i)
                {
                    auto& back = merged.back();
                    if (segs[i].start <= back.end)
                        back.end = std::max(back.end, segs[i].end);
                    else
                        merged.push_back(segs[i]);
                }
                segs.swap(merged);
            }
        };

        struct IntervalOrder
        {
            bool operator()(const Interval* a, const Interval* b) const
            {
                if (a == b) return false;
                int as = a && !a->segs.empty() ? a->segs.front().start : 0;
                int bs = b && !b->segs.empty() ? b->segs.front().start : 0;
                if (as != bs) return as < bs;
                int ae = a && !a->segs.empty() ? a->segs.front().end : 0;
                int be = b && !b->segs.empty() ? b->segs.front().end : 0;
                if (ae != be) return ae < be;
                return a->vreg.rId < b->vreg.rId;
            }
        };
    }  // namespace

    void LinearScanRA::allocateFunction(BE::Function& func, const BE::Targeting::TargetRegInfo& regInfo)
    {
        ASSERT(BE::Targeting::g_adapter && "TargetInstrAdapter is not set");

        // ============================================================================
        // 教学版最小可用实现：spill-all
        // ============================================================================
        // 为每个 vreg 分配一个 spill slot；每条指令的 use 在前面 reload 到固定 scratch 物理寄存器，
        // def 在后面 spill 回栈槽。

        std::map<BE::Register, int> spillSlotOf;

        auto getSlot = [&](const BE::Register& vreg) -> int {
            auto it = spillSlotOf.find(vreg);
            if (it != spillSlotOf.end()) return it->second;
            int sz = vreg.dt ? vreg.dt->getDataWidth() : 8;
            int fi = func.frameInfo.createSpillSlot(sz, 8);
            spillSlotOf.emplace(vreg, fi);
            return fi;
        };

        auto pickScratch = [&](bool isFloat, int idx, BE::DataType* dt) -> BE::Register {
            static const int gprs[] = {9, 10, 11, 12, 13};
            static const int fprs[] = {9, 10, 11, 12, 13};
            int              rid = isFloat ? fprs[idx % 5] : gprs[idx % 5];
            BE::DataType*    rdt = dt;
            if (!rdt) rdt = isFloat ? BE::F32 : BE::I64;
            return BE::Register(rid, rdt, false);
        };

        for (auto& [bid, block] : func.blocks)
        {
            if (!block) continue;

            std::deque<BE::MInstruction*> newInsts;
            for (auto* inst : block->insts)
            {
                if (!inst)
                {
                    continue;
                }

                std::vector<BE::Register> uses, defs;
                BE::Targeting::g_adapter->enumUses(inst, uses);
                BE::Targeting::g_adapter->enumDefs(inst, defs);

                // Map each vreg appearing in this instruction to a scratch phys reg
                std::map<BE::Register, BE::Register> scratchMap;
                int                                  intScratch = 0;
                int                                  fpScratch  = 0;

                auto getScratchFor = [&](const BE::Register& v) -> BE::Register {
                    auto it = scratchMap.find(v);
                    if (it != scratchMap.end()) return it->second;
                    bool isFloat = (v.dt == BE::F32 || v.dt == BE::F64);
                    int  idx     = isFloat ? fpScratch++ : intScratch++;
                    auto phys    = pickScratch(isFloat, idx, v.dt);
                    scratchMap.emplace(v, phys);
                    return phys;
                };

                // reload uses
                for (auto& u : uses)
                {
                    if (!u.isVreg) continue;
                    auto phys = getScratchFor(u);
                    int  fi   = getSlot(u);
                    newInsts.push_back(new BE::FILoadInst(phys, fi));
                    BE::Targeting::g_adapter->replaceUse(inst, u, phys);
                }

                // defs
                for (auto& d : defs)
                {
                    if (!d.isVreg) continue;
                    auto phys = getScratchFor(d);
                    BE::Targeting::g_adapter->replaceDef(inst, d, phys);
                }

                newInsts.push_back(inst);

                // spill defs
                for (auto& d : defs)
                {
                    if (!d.isVreg) continue;
                    auto phys = getScratchFor(d);
                    int  fi   = getSlot(d);
                    newInsts.push_back(new BE::FIStoreInst(phys, fi));
                }
            }

            block->insts.swap(newInsts);
        }
    }
}  // namespace BE::RA
