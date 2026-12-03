#ifndef _EOKAS_SEMA_SCOPE_H_
#define _EOKAS_SEMA_SCOPE_H_

#include "SemaHeader.h"
#include "SemaSymbol.h"

namespace eokas
{
    /**
     * A lexical scope. Holds two separate symbol tables (values and types) and
     * forms a parent chain used for name resolution. Scopes are owned by the
     * `SemaModule` that created them; their symbol objects are likewise owned
     * by the module factory, so the scope only stores raw pointers.
     */
    class SemaScope
    {
    public:
        SemaScope(SemaScopeKind kind, SemaScope* parent)
            : kind(kind), parent(parent)
        {}

        ~SemaScope()
        {
            children.clear();
            values.clear();
            types.clear();
        }

        SemaScopeKind getKind() const { return kind; }
        SemaScope* getParent() const { return parent; }
        const std::vector<SemaScope*>& getChildren() const { return children; }

        void attachChild(SemaScope* child)
        {
            children.push_back(child);
        }

        // ---- value symbols ----
        bool addValue(SemaValueSymbol* symbol)
        {
            if (symbol == nullptr || symbol->name.isEmpty())
                return false;
            if (values.find(symbol->name) != values.end())
                return false;
            values.insert(std::make_pair(symbol->name, symbol));
            return true;
        }

        SemaValueSymbol* getValue(const String& name, bool lookup = true)
        {
            for (auto* scope = this; scope != nullptr; scope = scope->parent)
            {
                auto iter = scope->values.find(name);
                if (iter != scope->values.end())
                    return iter->second;
                if (!lookup)
                    break;
            }
            return nullptr;
        }

        // ---- type symbols ----
        bool addType(SemaTypeSymbol* symbol)
        {
            if (symbol == nullptr || symbol->name.isEmpty())
                return false;
            if (types.find(symbol->name) != types.end())
                return false;
            types.insert(std::make_pair(symbol->name, symbol));
            return true;
        }

        SemaTypeSymbol* getType(const String& name, bool lookup = true)
        {
            for (auto* scope = this; scope != nullptr; scope = scope->parent)
            {
                auto iter = scope->types.find(name);
                if (iter != scope->types.end())
                    return iter->second;
                if (!lookup)
                    break;
            }
            return nullptr;
        }

        const std::map<String, SemaValueSymbol*>& getValues() const { return values; }
        const std::map<String, SemaTypeSymbol*>& getTypes() const { return types; }

    private:
        SemaScopeKind kind;
        SemaScope* parent;
        std::vector<SemaScope*> children = {};
        std::map<String, SemaValueSymbol*> values = {};
        std::map<String, SemaTypeSymbol*> types = {};
    };
}

#endif //_EOKAS_SEMA_SCOPE_H_
