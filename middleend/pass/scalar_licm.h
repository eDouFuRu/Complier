#ifndef __MIDDLEEND_PASS_SCALAR_LICM_H__
#define __MIDDLEEND_PASS_SCALAR_LICM_H__

#include <interfaces/middleend/pass.h>
#include <middleend/module/ir_function.h>

namespace ME
{
    class ScalarLICMPass : public FunctionPass
    {
      public:
        ScalarLICMPass()  = default;
        ~ScalarLICMPass() = default;

        void runOnFunction(Function& function) override;
    };
}  // namespace ME

#endif  // __MIDDLEEND_PASS_SCALAR_LICM_H__
