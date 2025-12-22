#ifndef __MIDDLEEND_PASS_MEM2REG_H__
#define __MIDDLEEND_PASS_MEM2REG_H__

#include <interfaces/middleend/pass.h>
#include <middleend/module/ir_function.h>

namespace ME
{
    class Mem2RegPass : public FunctionPass
    {
      public:
        Mem2RegPass()  = default;
        ~Mem2RegPass() = default;

        void runOnFunction(Function& function) override;

      private:
        void runSimpleCases(Function& function);
        void runFull(Function& function);
    };
}  // namespace ME

#endif  // __MIDDLEEND_PASS_MEM2REG_H__
