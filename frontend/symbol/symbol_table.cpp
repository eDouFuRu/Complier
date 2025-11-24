#include <frontend/symbol/symbol_table.h>
#include <debug.h>

namespace FE::Sym
{
    void SymTable::reset_impl()
    {
        scopes.clear();
        scopes.emplace_back();
    }

    void SymTable::enterScope_impl() { scopes.emplace_back(); }

    void SymTable::exitScope_impl()
    {
        ASSERT(!scopes.empty() && "Exiting scope on empty symbol table");
        if (scopes.size() > 1) scopes.pop_back();
    }

    void SymTable::addSymbol_impl(Entry* entry, FE::AST::VarAttr& attr)
    {
        ASSERT(!scopes.empty() && "Symbol table has no scope");
        auto& cur = scopes.back().symbols;
        auto  it  = cur.find(entry);
        if (it == cur.end()) cur.emplace(entry, attr);
    }

    FE::AST::VarAttr* SymTable::getSymbol_impl(Entry* entry)
    {
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it)
        {
            auto symIt = it->symbols.find(entry);
            if (symIt != it->symbols.end()) return &symIt->second;
        }
        return nullptr;
    }

    bool SymTable::isGlobalScope_impl() { return scopes.size() <= 1; }

    int SymTable::getScopeDepth_impl() { return static_cast<int>(scopes.size()); }
}  // namespace FE::Sym
