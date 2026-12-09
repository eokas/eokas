#include "SemaModule.h"
#include "SemaBuiltins.h"

namespace eokas
{
    /*
    ============================================================================
    ==== SemaModule
    ============================================================================
    */
    SemaModule::SemaModule(SemaProgram* program, const String& name)
        : program(program), name(name)
    {
        root = this->newScope(SemaScopeKind::MODULE, nullptr);
    }

    SemaModule::~SemaModule()
    {
        // The factory pools own everything; release in dependency-safe order.
        tops.clear();
        exportedValues.clear();
        exportedTypes.clear();
        instances.clear();
        schemaInstances.clear();

        _DeleteList(stmts);
        _DeleteList(exprs);
        _DeleteList(decls);
        _DeleteList(metas);
        _DeleteList(funcs);
        _DeleteList(ownedTypes);
        _DeleteList(typeSymbols);
        _DeleteList(valueSymbols);
        _DeleteList(scopes);
    }

    /*
    ============================================================================
    ==== SemaProgram
    ============================================================================
    */
    SemaProgram::SemaProgram()
    {
        reg = new SemaTypeRegistry();
        blt = new SemaBuiltins(reg);
    }

    SemaProgram::~SemaProgram()
    {
        // Modules reference builtin / registry objects via raw pointers, so they
        // must be destroyed first.
        _DeleteMap(modules);
        _DeletePointer(blt);
        _DeletePointer(reg);
    }

    SemaModule* SemaProgram::createModule(const String& name)
    {
        auto iter = modules.find(name);
        if (iter != modules.end())
            return iter->second;

        auto* mod = new SemaModule(this, name);
        modules.insert(std::make_pair(name, mod));
        if (name == "eokas.kernel")
            blt->installKernelHeapExports(mod);
        return mod;
    }

    SemaModule* SemaProgram::getModule(const String& name) const
    {
        auto iter = modules.find(name);
        return iter != modules.end() ? iter->second : nullptr;
    }

    SemaValueSymbol* SemaProgram::lookupExportValue(const String& moduleName, const String& symbol) const
    {
        auto* mod = this->getModule(moduleName);
        if (mod == nullptr)
            return nullptr;
        auto iter = mod->exportedValues.find(symbol);
        return iter != mod->exportedValues.end() ? iter->second : nullptr;
    }

    SemaTypeSymbol* SemaProgram::lookupExportType(const String& moduleName, const String& symbol) const
    {
        auto* mod = this->getModule(moduleName);
        if (mod == nullptr)
            return nullptr;
        auto iter = mod->exportedTypes.find(symbol);
        return iter != mod->exportedTypes.end() ? iter->second : nullptr;
    }
}
