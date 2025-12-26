#ifndef __MIDDLEEND_PASS_TRANSFORM_INLINE_H__
#define __MIDDLEEND_PASS_TRANSFORM_INLINE_H__

#include <middleend/module/ir_module.h>
#include <middleend/module/ir_function.h>
#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <set>
#include <map>
#include <vector>
#include <string>

/*
 * 函数内联优化 (Function Inlining)
 *
 * 功能：将小函数的函数体直接插入到调用点，减少函数调用开销
 *
 * 内联条件：
 * - 被调用函数不是递归函数
 * - 被调用函数指令数量不超过阈值
 * - 被调用函数不是外部函数（有函数体）
 * - 不是 main 函数
 *
 * 使用方式：
 *   ME::Transform::FunctionInliner inliner(module);
 *   bool changed = inliner.run();
 */

namespace ME::Transform
{

class FunctionInliner
{
public:
    // 内联阈值：被调用函数的最大指令数
    static constexpr size_t INLINE_THRESHOLD = 50;
    
    // 最大内联次数，防止代码膨胀
    static constexpr size_t MAX_INLINE_COUNT = 5;

public:
    explicit FunctionInliner(Module& module);
    
    // 执行内联优化，返回是否有修改
    bool run();

private:
    Module& module;
    
    // 函数名到函数指针的映射
    std::map<std::string, Function*> funcMap;
    
    // 记录每个函数被内联的次数
    std::map<std::string, size_t> inlineCount;
    
    // 外部函数名集合（只有声明没有定义）
    std::set<std::string> externalFuncs;
    
    // 初始化辅助数据结构
    void initialize();
    
    // 判断函数是否可以被内联
    bool canInline(Function* callee);
    
    // 判断调用点是否应该内联
    bool shouldInlineCallSite(Function* caller, Function* callee);
    
    // 在调用点执行内联
    bool inlineCallSite(Function& caller, Block* callBlock, CallInst* callInst, Function* callee);
    
    // 获取函数的指令数量
    size_t getInstructionCount(Function* func);
    
    // 检查是否存在递归调用
    bool hasRecursiveCall(Function* func);
    
    // 查找函数中所有的调用指令
    std::vector<std::pair<Block*, CallInst*>> findCallSites(Function& func);
    
    // 通过函数名查找函数
    Function* findFunction(const std::string& name);
    
    // 复制操作数，应用寄存器映射
    Operand* remapOperand(Operand* op, std::map<size_t, size_t>& regMap, 
                          std::map<size_t, size_t>& labelMap, Function& caller);
    
    // 复制指令，应用寄存器和标签映射
    Instruction* cloneInstruction(Instruction* inst, std::map<size_t, size_t>& regMap,
                                  std::map<size_t, size_t>& labelMap, Function& caller);
    
    // 获取 callee 的入口块 ID
    size_t getEntryBlockId(Function* callee);
};

// 便捷入口函数
bool runFunctionInlining(Module& module);

}  // namespace ME::Transform

#endif  // __MIDDLEEND_PASS_TRANSFORM_INLINE_H__