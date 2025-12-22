#ifndef __MIDDLEEND_PASS_REMOVE_UNREACHABLE_H__
#define __MIDDLEEND_PASS_REMOVE_UNREACHABLE_H__

#include <interfaces/middleend/pass.h>
#include <middleend/module/ir_function.h>

namespace ME
{
    class RemoveUnreachablePass : public FunctionPass
    {
      public:
        RemoveUnreachablePass()  = default;
        ~RemoveUnreachablePass() = default;

        void runOnFunction(Function& function) override;
    };
}  // namespace ME

#endif  // __MIDDLEEND_PASS_REMOVE_UNREACHABLE_H__
