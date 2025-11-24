#include <frontend/symbol/symbol_table.h>
#include <debug.h>

namespace FE::Sym
{
    namespace
    {
        struct Scope
        {
            std::map<Entry*, FE::AST::VarAttr> symbols;
        };

        static std::vector<Scope> g_scopes;
    }  // namespace

    void SymTable::reset_impl()
    {
        g_scopes.clear();
        g_scopes.emplace_back();
    }

    void SymTable::enterScope_impl() { g_scopes.emplace_back(); }

    void SymTable::exitScope_impl()
    {
        ASSERT(!g_scopes.empty() && "No scope to exit");
        if (!g_scopes.empty()) g_scopes.pop_back();
    }

    void SymTable::addSymbol_impl(Entry* entry, FE::AST::VarAttr& attr)
    {
        ASSERT(!g_scopes.empty() && "Symbol table not initialized");
        g_scopes.back().symbols[entry] = attr;
    }

    FE::AST::VarAttr* SymTable::getSymbol_impl(Entry* entry)
    {
        for (auto it = g_scopes.rbegin(); it != g_scopes.rend(); ++it)
        {
            auto findIt = it->symbols.find(entry);
            if (findIt != it->symbols.end()) return &findIt->second;
        }
        return nullptr;
    }

    bool SymTable::isGlobalScope_impl() { return g_scopes.size() <= 1; }

    int SymTable::getScopeDepth_impl() { return static_cast<int>(g_scopes.size()); }
}  // namespace FE::Sym
