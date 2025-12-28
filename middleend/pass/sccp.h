#ifndef __MIDDLEEND_PASS_SCCP_H__
#define __MIDDLEEND_PASS_SCCP_H__

#include <interfaces/middleend/pass.h>
#include <middleend/module/ir_function.h>
#include <middleend/module/ir_module.h>

namespace ME
{
    class SCCPPass : public FunctionPass
    {
      public:
        SCCPPass()  = default;
        ~SCCPPass() = default;

        void runOnFunction(Function& function) override;
    };
}  // namespace ME

#endif  // __MIDDLEEND_PASS_SCCP_H__
