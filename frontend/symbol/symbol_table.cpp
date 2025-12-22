#include <frontend/symbol/symbol_table.h>
#include <debug.h>

namespace FE::Sym
{
    void SymTable::reset_impl()
    {
        scopes.clear();
        scopes.emplace_back(); // 清空并建立全局作用域（栈底）
    }

    void SymTable::enterScope_impl() { scopes.emplace_back(); } // 进入新块/函数时压入空作用域

    void SymTable::exitScope_impl()
    {
        ASSERT(!scopes.empty() && "Exiting scope on empty symbol table");
        if (scopes.size() > 1) scopes.pop_back(); // 退出局部作用域，保留全局作用域不弹出
    }

    void SymTable::addSymbol_impl(Entry* entry, FE::AST::VarAttr& attr)
    {
        ASSERT(!scopes.empty() && "Symbol table has no scope");
        auto& cur = scopes.back().symbols;
        auto  it  = cur.find(entry);
        if (it == cur.end()) cur.emplace(entry, attr); // 当层唯一：防止同名重复写入（重复由上层检查报错）
    }

    FE::AST::VarAttr* SymTable::getSymbol_impl(Entry* entry)
    {
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) // 逆序查找：就近的内层符号优先，实现遮蔽
        {
            auto symIt = it->symbols.find(entry);
            if (symIt != it->symbols.end()) return &symIt->second;
        }
        return nullptr;
    }

    bool SymTable::isGlobalScope_impl() { return scopes.size() <= 1; } // 仅全局作用域时为 true（初始化/常量折叠判定）

    int SymTable::getScopeDepth_impl() { return static_cast<int>(scopes.size()); } // 用于记录声明所在层级（VarAttr.depth）
}  // namespace FE::Sym
