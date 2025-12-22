#ifndef __FRONTEND_SYMBOL_ISYMBOL_TABLE_H__
#define __FRONTEND_SYMBOL_ISYMBOL_TABLE_H__

#include <frontend/ast/ast_defs.h>
#include <frontend/symbol/symbol_entry.h>

namespace FE::Sym
{
    template <typename Derived>
    class iSymTable
    {
      public:
        iSymTable()          = default;
        virtual ~iSymTable() = default;

      public:
        void reset() { static_cast<Derived*>(this)->reset_impl(); } // 语义检查前重置作用域栈，创建全局层

        void addSymbol(Entry* entry, AST::VarAttr& attr) { static_cast<Derived*>(this)->addSymbol_impl(entry, attr); }
        AST::VarAttr* getSymbol(Entry* entry) { return static_cast<Derived*>(this)->getSymbol_impl(entry); } // 查最近作用域符号，支持遮蔽

        void enterScope() { static_cast<Derived*>(this)->enterScope_impl(); } // 进入新语义块时调用（如复合语句/函数）
        void exitScope() { static_cast<Derived*>(this)->exitScope_impl(); }   // 退出块时调用，清理当前层符号

        bool isGlobalScope() { return static_cast<Derived*>(this)->isGlobalScope_impl(); } // 仅保留全局层时为真
        int  getScopeDepth() { return static_cast<Derived*>(this)->getScopeDepth_impl(); } // 声明深度信息，写入 VarAttr
    };
}  // namespace FE::Sym

#endif  // __FRONTEND_SYMBOL_ISYMBOL_TABLE_H__
