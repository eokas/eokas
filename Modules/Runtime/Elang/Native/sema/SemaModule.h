#ifndef _EOKAS_SEMA_MODULE_H_
#define _EOKAS_SEMA_MODULE_H_

#include "SemaHeader.h"
#include "SemaType.h"
#include "SemaSymbol.h"
#include "SemaScope.h"
#include "SemaExpr.h"
#include "SemaStmt.h"
#include "SemaDiagnostics.h"

#include <set>

namespace eokas
{
    // Compile-time metadata block (`meta`); emitted by backends as a plain
    // aggregate of fields.
    struct SemaMeta
    {
        struct Field
        {
            String name = "";
            SemaType* type = nullptr;
            SemaExpr* value = nullptr;
        };

        String name = "";
        std::vector<Field> fields = {};
    };

    // An ordered top-level declaration of a module. Backends iterate `toplevels`
    // in source order to preserve declaration ordering.
    struct SemaDecl
    {
        SemaDeclKind kind;
        SemaType* type = nullptr;              // CLASS / ENUM / SCHEMA
        SemaFunc* func = nullptr;              // FUNC
        SemaStmtSymbolDef* symbol = nullptr; // SYMBOL (global)
        SemaMeta* meta = nullptr;              // META
    };

    /**
     * The semantic model of a single module - the unit of work for the whole
     * sema layer. A module is self contained: it owns its scope tree, all typed
     * nodes, its diagnostics and its generic instantiation cache, and it manages
     * the memory of every object it creates.
     */
    class SemaModule
    {
    public:
        SemaModule(SemaProgram* program, const String& name);
        ~SemaModule();

        SemaProgram* getProgram() const { return program; }
        const String& getName() const { return name; }

        SemaScope* getRoot() const { return root; }
        SemaDiagnostics& diagnostics() { return diags; }
        const SemaDiagnostics& diagnostics() const { return diags; }

        bool ok() const { return !diags.hasErrors(); }

        // ordered top-level declarations
        std::vector<SemaDecl*>& toplevels() { return tops; }
        const std::vector<SemaDecl*>& toplevels() const { return tops; }

        // ---- object factory (centralized ownership) ----
        SemaScope* newScope(SemaScopeKind kind, SemaScope* parent)
        {
            auto* s = new SemaScope(kind, parent);
            scopes.push_back(s);
            if (parent != nullptr)
                parent->attachChild(s);
            return s;
        }

        SemaValueSymbol* newValueSymbol()
        {
            auto* s = new SemaValueSymbol();
            valueSymbols.push_back(s);
            return s;
        }

        SemaTypeSymbol* newTypeSymbol()
        {
            auto* s = new SemaTypeSymbol();
            typeSymbols.push_back(s);
            return s;
        }

        SemaFunc* newFunc()
        {
            auto* f = new SemaFunc();
            funcs.push_back(f);
            return f;
        }

        SemaMeta* newMeta()
        {
            auto* m = new SemaMeta();
            metas.push_back(m);
            return m;
        }

        SemaDecl* newDecl(SemaDeclKind kind)
        {
            auto* d = new SemaDecl();
            d->kind = kind;
            decls.push_back(d);
            return d;
        }

        template<typename T, typename... Args>
        T* newType(Args&&... args)
        {
            T* t = new T(std::forward<Args>(args)...);
            ownedTypes.push_back(t);
            return t;
        }

        template<typename T, typename... Args>
        T* newExpr(Args&&... args)
        {
            T* e = new T(std::forward<Args>(args)...);
            exprs.push_back(e);
            return e;
        }

        template<typename T, typename... Args>
        T* newStmt(Args&&... args)
        {
            T* s = new T(std::forward<Args>(args)...);
            stmts.push_back(s);
            return s;
        }

        // generic instantiation cache (keyed by a mangled signature)
        SemaTypeClass* findInstance(const String& key) const
        {
            auto iter = instances.find(key);
            return iter != instances.end() ? iter->second : nullptr;
        }

        void cacheInstance(const String& key, SemaTypeClass* inst)
        {
            instances.insert(std::make_pair(key, inst));
        }

        SemaTypeStruct* findStructInstance(const String& key) const
        {
            auto iter = structInstances.find(key);
            return iter != structInstances.end() ? iter->second : nullptr;
        }

        void cacheStructInstance(const String& key, SemaTypeStruct* inst)
        {
            structInstances.insert(std::make_pair(key, inst));
        }

        SemaTypeSchema* findSchemaInstance(const String& key) const
        {
            auto iter = schemaInstances.find(key);
            return iter != schemaInstances.end() ? iter->second : nullptr;
        }

        void cacheSchemaInstance(const String& key, SemaTypeSchema* inst)
        {
            schemaInstances.insert(std::make_pair(key, inst));
        }

        // module exports (value + type names visible to importers)
        std::map<String, SemaValueSymbol*> exportedValues = {};
        std::map<String, SemaTypeSymbol*> exportedTypes = {};

        // import qualification state (persists across fragment merges)
        std::map<String, String> importAliases = {};
        std::set<String> defaultImportSegments = {};

        // True when this logical module was bound from a C++ package header.
        bool isC = false;

    private:
        SemaProgram* program;
        String name;
        SemaScope* root;
        SemaDiagnostics diags = {};

        std::vector<SemaDecl*> tops = {};

        // ownership pools
        std::vector<SemaScope*> scopes = {};
        std::vector<SemaValueSymbol*> valueSymbols = {};
        std::vector<SemaTypeSymbol*> typeSymbols = {};
        std::vector<SemaFunc*> funcs = {};
        std::vector<SemaMeta*> metas = {};
        std::vector<SemaDecl*> decls = {};
        std::vector<SemaType*> ownedTypes = {};
        std::vector<SemaExpr*> exprs = {};
        std::vector<SemaStmt*> stmts = {};

        std::map<String, SemaTypeClass*> instances = {};
        std::map<String, SemaTypeStruct*> structInstances = {};
        std::map<String, SemaTypeSchema*> schemaInstances = {};
    };

    /**
     * Cross-module coordinator. Holds the shared primitive registry and kernel
     * builtins (visible to every module) and the registry of analyzed modules.
     * It performs no analysis itself; it only supports import resolution and
     * builtin lookup.
     */
    class SemaProgram
    {
    public:
        SemaProgram();
        ~SemaProgram();

        SemaTypeRegistry& registry() { return *reg; }
        class SemaBuiltins& builtins() { return *blt; }

        SemaModule* createModule(const String& name);
        SemaModule* getModule(const String& name) const;
        const std::map<String, SemaModule*>& allModules() const { return modules; }

        // When non-empty, `main` in this logical module is the process entry.
        String entryModulePath = "";

        // Looks up an exported value symbol in a previously analyzed module.
        SemaValueSymbol* lookupExportValue(const String& moduleName, const String& symbol) const;
        SemaTypeSymbol* lookupExportType(const String& moduleName, const String& symbol) const;

    private:
        SemaTypeRegistry* reg;
        class SemaBuiltins* blt;
        std::map<String, SemaModule*> modules = {};
    };
}

#endif //_EOKAS_SEMA_MODULE_H_
