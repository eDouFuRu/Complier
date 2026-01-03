#ifndef __BACKEND_TARGETS_AARCH64_AARCH64_REG_INFO_H__
#define __BACKEND_TARGETS_AARCH64_AARCH64_REG_INFO_H__

#include <backend/target/target_reg_info.h>
#include <backend/targets/aarch64/aarch64_defs.h>
#include <vector>

namespace BE::Targeting::AArch64
{
    class RegInfo : public TargetRegInfo
    {
      public:
        RegInfo()
        {
            // AAPCS64: x0-x7 / v0-v7 for args
            for (int i = 0; i < BE::AArch64::A64_GPR_ARG_COUNT; ++i) intArgRegs_.push_back(i);
            for (int i = 0; i < BE::AArch64::A64_FPR_ARG_COUNT; ++i) floatArgRegs_.push_back(i);

            // Callee-saved: x19-x28, x29(fp), x30(lr); v8-v15
            for (int i = 19; i <= 28; ++i) calleeSavedIntRegs_.push_back(i);
            calleeSavedIntRegs_.push_back(29);
            calleeSavedIntRegs_.push_back(30);

            for (int i = 8; i <= 15; ++i) calleeSavedFloatRegs_.push_back(i);

            // Reserved: sp, xzr, fp(x29), lr(x30)
            reservedRegs_.push_back(BE::AArch64::A64_REGISTER_ID_SP);
            reservedRegs_.push_back(BE::AArch64::A64_REGISTER_ID_XZR);
            reservedRegs_.push_back(29);
            reservedRegs_.push_back(30);

            // Allocatable integer regs: x0-x28 excluding reserved above.
            for (int i = 0; i <= 28; ++i) intRegs_.push_back(i);

            // Allocatable float regs: v0-v31 (encoded as 0-31); exclude none by default.
            for (int i = 0; i <= 31; ++i) floatRegs_.push_back(i);
        }

        int spRegId() const override { return BE::AArch64::A64_REGISTER_ID_SP; }
        int raRegId() const override { return 30; }
        int zeroRegId() const override { return BE::AArch64::A64_REGISTER_ID_XZR; }

        const std::vector<int>& intArgRegs() const override { return intArgRegs_; }
        const std::vector<int>& floatArgRegs() const override { return floatArgRegs_; }

        const std::vector<int>& calleeSavedIntRegs() const override { return calleeSavedIntRegs_; }
        const std::vector<int>& calleeSavedFloatRegs() const override { return calleeSavedFloatRegs_; }

        const std::vector<int>& reservedRegs() const override { return reservedRegs_; }

        const std::vector<int>& intRegs() const override { return intRegs_; }
        const std::vector<int>& floatRegs() const override { return floatRegs_; }

      private:
        std::vector<int> intArgRegs_;
        std::vector<int> floatArgRegs_;
        std::vector<int> calleeSavedIntRegs_;
        std::vector<int> calleeSavedFloatRegs_;
        std::vector<int> reservedRegs_;
        std::vector<int> intRegs_;
        std::vector<int> floatRegs_;
    };
}  // namespace BE::Targeting::AArch64

#endif  // __BACKEND_TARGETS_AARCH64_AARCH64_REG_INFO_H__
