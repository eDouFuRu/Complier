#ifndef __MIDDLEEND_PASS_INLINE_H__
#define __MIDDLEEND_PASS_INLINE_H__

#include <interfaces/middleend/pass.h>
#include <middleend/module/ir_module.h>
#include <middleend/module/ir_function.h>

namespace ME
{
    class InlinePass : public ModulePass
    {
      public:
        InlinePass()  = default;
        ~InlinePass() = default;

        void runOnModule(Module& module) override;
        void runOnFunction(Function& function) override;

      private:
        bool inlineInFunction(Module& module, Function& caller);
    };
}  // namespace ME

#endif  // __MIDDLEEND_PASS_INLINE_H__
