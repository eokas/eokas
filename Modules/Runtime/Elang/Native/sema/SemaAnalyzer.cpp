#include "SemaAnalyzer.h"
#include "SemaSatisfaction.h"
#include <map>

namespace eokas
{
    namespace
    {
        std::vector<String> genericNames(const std::vector<AstNodeGenericDef*>& defs)
        {
            std::vector<String> out;
            for (auto* gd : defs)
            {
                if (gd != nullptr)
                    out.push_back(gd->name);
            }
            return out;
        }
    }

    SemaAnalyzer::SemaAnalyzer(SemaProgram* program)
        : program(program)
    {
        registry = &program->registry();
        builtins = &program->builtins();
    }

    /*
    ============================================================================
    ==== entry / passes
    ============================================================================
    */
    SemaModule* SemaAnalyzer::analyze(AstNodeModule* node, bool merge)
    {
        if (node == nullptr)
            return nullptr;

        String name = node->name.isEmpty() ? String("<main>") : node->name;

        bool isNew = program->getModule(name) == nullptr;
        module = program->createModule(name);
        if (isNew)
            builtins->inject(module);
        else if (!merge)
        {
            module->diagnostics().error(name,
                "module '%s' has already been analyzed.", name.cstr());
            return nullptr;
        }

        this->resolveImports(node);
        this->collectDecls(node);
        this->completeTypes();
        this->analyzeGlobals();
        this->analyzeFuncs();
        this->buildToplevels(node);
        this->collectExports(node);

        return module->ok() ? module : nullptr;
    }

    void SemaAnalyzer::resolveImports(AstNodeModule* node)
    {
        for (auto& pair : node->imports)
        {
            AstNodeImport* imp = pair.second;
            if (imp == nullptr)
                continue;

            String fullName = imp->target;
            String alias = imp->name;

            SemaModule* dep = program->getModule(fullName);
            if (dep == nullptr)
                dep = program->getModule(alias);
            if (dep == nullptr)
            {
                module->diagnostics().error(alias,
                    "imported module '%s' has not been analyzed; its symbols are unavailable.",
                    fullName.cstr());
                continue;
            }

            if (!imp->alias.isEmpty())
            {
                module->importAliases[imp->alias] = fullName;
                continue;
            }

            module->defaultImportSegments.insert(alias);

            for (auto& v : dep->exportedValues)
            {
                SemaValueSymbol* existing = module->getRoot()->getValue(v.first, false);
                if (existing != nullptr)
                {
                    if (existing == v.second || existing->isBuiltin)
                        continue;
                    module->diagnostics().error(v.first,
                        "imported symbol '%s' conflicts with an existing symbol.", v.first.cstr());
                    continue;
                }
                if (!module->getRoot()->addValue(v.second))
                    module->diagnostics().error(v.first,
                        "imported symbol '%s' conflicts with an existing symbol.", v.first.cstr());
            }
            for (auto& t : dep->exportedTypes)
            {
                SemaTypeSymbol* existing = module->getRoot()->getType(t.first, false);
                if (existing != nullptr)
                {
                    if (existing == t.second || existing->isBuiltin)
                        continue;
                    module->diagnostics().error(t.first,
                        "imported symbol '%s' conflicts with an existing symbol.", t.first.cstr());
                    continue;
                }
                if (!module->getRoot()->addType(t.second))
                    module->diagnostics().error(t.first,
                        "imported symbol '%s' conflicts with an existing symbol.", t.first.cstr());
            }
        }
    }

    void SemaAnalyzer::collectDecls(AstNodeModule* node)
    {
        SemaScope* root = module->getRoot();

        for (AstNode* stmt : node->items)
        {
            if (stmt == nullptr)
                continue;

            switch (stmt->category)
            {
                case AstCategory::STRUCT_DEF:
                {
                    auto* sd = static_cast<AstNodeStructDef*>(stmt);
                    auto* type = module->newType<SemaTypeStruct>(sd->name);
                    type->node = sd;
                    type->typeParams = genericNames(sd->genericDefs);
                    this->addTypeSymbol(root, sd->name, type, "type");
                    typeByNode[sd] = type;
                    structsToComplete.push_back(type);
                    break;
                }
                case AstCategory::CLASS_DEF:
                {
                    auto* sd = static_cast<AstNodeClassDef*>(stmt);
                    auto* type = module->newType<SemaTypeClass>(sd->name);
                    type->node = sd;
                    type->typeParams = genericNames(sd->genericDefs);
                    this->addTypeSymbol(root, sd->name, type, "type");
                    typeByNode[sd] = type;
                    classesToComplete.push_back(type);
                    break;
                }
                case AstCategory::ENUM_DEF:
                {
                    auto* ed = static_cast<AstNodeEnumDef*>(stmt);
                    auto* type = module->newType<SemaTypeEnum>(ed->name);
                    for (auto& m : ed->members)
                        type->members.emplace_back(m.first, m.second);
                    this->addTypeSymbol(root, ed->name, type, "type");
                    typeByNode[ed] = type;
                    break;
                }
                case AstCategory::SCHEMA_DEF:
                {
                    auto* scd = static_cast<AstNodeSchemaDef*>(stmt);
                    auto* type = module->newType<SemaTypeSchema>(scd->name);
                    type->node = scd;
                    type->typeParams = genericNames(scd->genericDefs);
                    this->addTypeSymbol(root, scd->name, type, "schema");
                    typeByNode[scd] = type;
                    schemasToComplete.push_back(type);
                    break;
                }
                case AstCategory::META_DEF:
                {
                    pendingMetas.push_back(static_cast<AstNodeMetaDef*>(stmt));
                    break;
                }
                case AstCategory::PROC_DEF:
                {
                    auto* pd = static_cast<AstNodeProcDef*>(stmt);
                    auto* ft = module->newType<SemaTypeFunc>(pd->name);
                    ft->typeParams = genericNames(pd->genericDefs);
                    this->addTypeSymbol(root, pd->name, ft, "type");
                    typeByNode[pd] = ft;
                    pendingProcs.push_back(pd);
                    break;
                }
                case AstCategory::FUNC_DEF:
                {
                    auto* fd = static_cast<AstNodeFuncDef*>(stmt);
                    this->addValueSymbol(root, fd->name, false, fd);
                    pendingFuncs.emplace_back(fd, fd->name);
                    break;
                }
                case AstCategory::SYMBOL_DEF:
                {
                    auto* sdf = static_cast<AstNodeSymbolDef*>(stmt);
                    // A symbol whose value is a function definition is a named
                    // function (matches parser/coder convention).
                    if (sdf->value != nullptr && sdf->value->category == AstCategory::FUNC_DEF)
                    {
                        auto* fd = static_cast<AstNodeFuncDef*>(sdf->value);
                        this->addValueSymbol(root, sdf->name, sdf->variable, sdf);
                        pendingFuncs.emplace_back(fd, sdf->name);
                    }
                    else
                    {
                        this->addValueSymbol(root, sdf->name, sdf->variable, sdf);
                        pendingGlobals.push_back(sdf);
                    }
                    break;
                }
                default:
                    break;
            }
        }
    }

    void SemaAnalyzer::completeTypes()
    {
        for (auto* s : schemasToComplete)
            this->completeSchema(s);
        for (auto* s : schemasToComplete)
            this->completeSchemaBases(s);
        for (auto* s : schemasToComplete)
            this->finalizeSchema(s);

        // Free-function signatures before class field defaults, so a default
        // can call a function declared in the same module and still see its type.
        for (auto& pf : pendingFuncs)
        {
            AstNodeFuncDef* fd = pf.first;
            const String& name = pf.second;
            SemaFunc* func = this->analyzeFuncSignature(fd, name, module->getRoot());
            this->applyEntryFunction(func);
            funcByNode[fd] = func;

            auto* sym = module->getRoot()->getValue(name, false);
            if (sym != nullptr)
            {
                sym->type = func->type;
                sym->func = func;
            }
        }

        // Proc signatures before class methods, so a method parameter can use
        // a generic proc declared in the same module (ElementPredicate<T>).
        for (auto* pd : pendingProcs)
        {
            auto* ft = static_cast<SemaTypeFunc*>(typeByNode[pd]);
            if (ft == nullptr)
                continue;
            SemaScope* scope = module->newScope(SemaScopeKind::FUNCTION, module->getRoot());
            this->bindGenericParams(scope, ft->typeParams);
            this->bindGenericConstrains(scope, pd->genericDefs);
            for (auto* gd : pd->genericDefs)
            {
                if (gd == nullptr)
                    continue;
                std::vector<SemaType*> cs;
                SemaTypeSymbol* tsym = scope->getType(gd->name, false);
                if (tsym != nullptr && tsym->type != nullptr && tsym->type->isGenericParam())
                {
                    for (auto* s : static_cast<SemaTypeGenericParam*>(tsym->type)->constrains)
                        cs.push_back(s);
                }
                ft->typeParamConstrains.push_back(cs);
            }
            for (auto* arg : pd->params)
            {
                if (arg == nullptr)
                    continue;
                ft->params.push_back(this->resolveType(arg->type, scope));
                ft->paramVariable.push_back(arg->variable);
            }
            ft->ret = pd->ret != nullptr ? this->resolveReturnType(pd->ret, scope) : registry->typeVoid();
        }
        pendingProcs.clear();

        for (auto* s : structsToComplete)
            this->completeStruct(s);

        for (auto* s : classesToComplete)
            this->completeClass(s);

        // meta blocks
        for (auto* md : pendingMetas)
        {
            auto* meta = module->newMeta();
            meta->name = md->name;
            for (auto& f : md->fields)
            {
                SemaMeta::Field mf;
                mf.name = f.name;
                mf.type = this->resolveType(f.type, module->getRoot());
                if (mf.type != nullptr && mf.type->isRef())
                    module->diagnostics().error(mf.name,
                        "meta field '%s' cannot have type '%s'.",
                        mf.name.cstr(), SemaTypeRegistry::describe(mf.type).cstr());
                mf.value = f.value != nullptr ? this->analyzeExpr(f.value, module->getRoot()) : nullptr;
                meta->fields.push_back(mf);
            }
            metaByNode[md] = meta;
        }

    }

    void SemaAnalyzer::completeSchema(SemaTypeSchema* type)
    {
        AstNodeSchemaDef* node = type->node;
        if (node == nullptr)
            return;

        SemaScope* scope = module->newScope(SemaScopeKind::CLASS, module->getRoot());
        this->bindGenericParams(scope, type->typeParams);
        this->bindGenericConstrains(scope, node->genericDefs);

        for (auto* method : node->methods)
        {
            if (method == nullptr)
                continue;
            SemaFunc* func = this->analyzeFuncSignature(method, method->name, scope);
            SemaTypeSchema::Member sm;
            sm.name = method->name;
            sm.type = func->type;
            sm.isFunc = true;
            type->members.push_back(sm);

            for (const auto& prev : type->methods)
            {
                if (prev.name == method->name)
                {
                    module->diagnostics().error(method->name,
                        "schema '%s' already declares method '%s'.",
                        type->getName().cstr(), method->name.cstr());
                    break;
                }
            }

            SemaTypeSchema::Method mm;
            mm.name = method->name;
            mm.type = func->type;
            type->methods.push_back(mm);
        }
    }

    void SemaAnalyzer::completeSchemaBases(SemaTypeSchema* type)
    {
        AstNodeSchemaDef* node = type != nullptr ? type->node : nullptr;
        if (node == nullptr)
            return;

        SemaScope* scope = module->newScope(SemaScopeKind::CLASS, module->getRoot());
        this->bindGenericParams(scope, type->typeParams);
        this->bindGenericConstrains(scope, node->genericDefs);

        for (auto* baseType : node->bases)
        {
            SemaType* b = this->resolveType(baseType, scope);
            if (b != nullptr && b->isSchema())
            {
                auto* schema = static_cast<SemaTypeSchema*>(b);
                bool dup = false;
                for (auto* prev : type->bases)
                {
                    if (SemaTypeRegistry::equals(prev, schema))
                    {
                        dup = true;
                        break;
                    }
                }
                if (dup)
                    module->diagnostics().error(type->getName(),
                        "duplicate schema '%s' in 契约遵循子句.",
                        SemaTypeRegistry::describe(schema).cstr());
                else
                    type->bases.push_back(schema);
            }
            else if (b != nullptr && !b->isError())
                module->diagnostics().error(type->getName(),
                    "'%s' in 契约遵循子句 is not a schema.", SemaTypeRegistry::describe(b).cstr());
        }
    }

    void SemaAnalyzer::finalizeSchema(SemaTypeSchema* type)
    {
        if (type == nullptr)
            return;
        this->computeSchemaEffective(type);
    }

    void SemaAnalyzer::computeSchemaEffective(SemaTypeSchema* type)
    {
        if (type == nullptr || type->effectiveReady)
            return;
        if (type->walkState == 1)
        {
            module->diagnostics().error(type->getName(),
                "schema '%s' has a cyclic 契约遵循子句.", type->getName().cstr());
            type->effectiveReady = true;
            return;
        }

        type->walkState = 1;

        std::map<String, SemaTypeFunc*> merged;
        for (auto* base : type->bases)
        {
            if (base == nullptr)
                continue;
            this->computeSchemaEffective(base);
            for (const auto& bm : base->effective)
            {
                auto iter = merged.find(bm.name);
                if (iter == merged.end())
                    merged[bm.name] = bm.type;
                else if (!SemaTypeRegistry::equals(iter->second, bm.type))
                    module->diagnostics().error(type->getName(),
                        "schema '%s' has a diamond conflict on method '%s'.",
                        type->getName().cstr(), bm.name.cstr());
            }
        }

        for (const auto& own : type->methods)
        {
            if (merged.find(own.name) != merged.end())
                module->diagnostics().error(type->getName(),
                    "schema '%s' must not redeclare base method '%s' (refinement is forbidden).",
                    type->getName().cstr(), own.name.cstr());
        }

        for (const auto& pair : merged)
        {
            SemaTypeSchema::Method m;
            m.name = pair.first;
            m.type = pair.second;
            type->effective.push_back(m);
        }
        for (const auto& own : type->methods)
            type->effective.push_back(own);

        type->effectiveReady = true;
        type->walkState = 2;

        for (auto* base : type->bases)
        {
            if (base == nullptr)
                continue;
            if (!SemaSatisfaction::satisfies(type, base))
                module->diagnostics().error(type->getName(),
                    "schema '%s' does not satisfy base schema '%s'.",
                    SemaTypeRegistry::describe(type).cstr(),
                    SemaTypeRegistry::describe(base).cstr());
        }
    }

    void SemaAnalyzer::completeStruct(SemaTypeStruct* type)
    {
        AstNodeStructDef* node = type->node;
        if (node == nullptr)
            return;

        SemaScope* scope = module->newScope(SemaScopeKind::CLASS, module->getRoot());
        this->bindGenericParams(scope, type->typeParams);
        this->bindGenericConstrains(scope, node->genericDefs);

        for (auto& m : node->members)
        {
            SemaTypeStruct::Field field;
            field.name = m.name;
            field.type = this->resolveType(m.type, scope);
            field.isConst = m.isConst;
            field.value = m.value != nullptr ? this->analyzeExpr(m.value, scope) : nullptr;
            if (field.value != nullptr && field.type != nullptr
                && !this->couldConvertTo(field.value, field.type))
            {
                module->diagnostics().error(field.name,
                    "field '%s' expects type '%s' but got '%s'.",
                    field.name.cstr(),
                    SemaTypeRegistry::describe(field.type).cstr(),
                    SemaTypeRegistry::describe(field.value->type).cstr());
            }
            type->fields.push_back(field);
        }
    }

    void SemaAnalyzer::completeClass(SemaTypeClass* type)
    {
        AstNodeClassDef* node = type->node;
        if (node == nullptr)
            return;

        SemaScope* scope = module->newScope(SemaScopeKind::CLASS, module->getRoot());
        this->bindGenericParams(scope, type->typeParams);
        this->bindGenericConstrains(scope, node->genericDefs);

        // 契约遵循子句
        for (auto* schemaType : node->schemas)
        {
            SemaType* s = this->resolveType(schemaType, scope);
            if (s != nullptr && s->isSchema())
            {
                auto* schema = static_cast<SemaTypeSchema*>(s);
                bool dup = false;
                for (auto* prev : type->schemas)
                {
                    if (SemaTypeRegistry::equals(prev, schema))
                    {
                        dup = true;
                        break;
                    }
                }
                if (dup)
                    module->diagnostics().error(type->getName(),
                        "duplicate schema '%s' in 契约遵循子句.",
                        SemaTypeRegistry::describe(schema).cstr());
                else
                    type->schemas.push_back(schema);
            }
            else if (s != nullptr && !s->isError())
                module->diagnostics().error(type->getName(),
                    "'%s' in 契约遵循子句 is not a schema.", SemaTypeRegistry::describe(s).cstr());
        }

        // fields (schema is a legal value type)
        for (auto& m : node->members)
        {
            SemaTypeClass::Field field;
            field.name = m.name;
            field.type = this->resolveType(m.type, scope);
            field.isConst = m.isConst;
            field.value = m.value != nullptr ? this->analyzeExpr(m.value, scope) : nullptr;
            if (field.value != nullptr && field.type != nullptr
                && !this->couldConvertTo(field.value, field.type))
            {
                module->diagnostics().error(field.name,
                    "field '%s' expects type '%s' but got '%s'.",
                    field.name.cstr(),
                    SemaTypeRegistry::describe(field.type).cstr(),
                    SemaTypeRegistry::describe(field.value->type).cstr());
            }
            type->fields.push_back(field);
        }

        // methods: resolve signatures now; defer bodies until after all
        // top-level function signatures have been resolved (a method body may
        // call a free function declared later).
        for (auto* method : node->methods)
        {
            if (method == nullptr)
                continue;
            SemaFunc* func = this->analyzeFuncSignature(method, method->name, scope);
            auto* thisSym = this->addValueSymbol(func->scope, "this", true, nullptr);
            thisSym->type = this->selfClassType(type, scope);
            type->methods.push_back(func);
            pendingMethods.push_back(func);
        }

        this->checkClassSatisfies(type);
    }

    void SemaAnalyzer::checkClassSatisfies(SemaTypeClass* type)
    {
        if (type == nullptr)
            return;
        for (auto* schema : type->schemas)
        {
            if (schema == nullptr)
                continue;
            if (!SemaSatisfaction::satisfies(type, schema))
            {
                module->diagnostics().error(type->getName(),
                    "class '%s' does not satisfy schema '%s' (missing method or signature is not identical; refinement is forbidden).",
                    SemaTypeRegistry::describe(type).cstr(),
                    SemaTypeRegistry::describe(schema).cstr());
            }
        }
    }

    void SemaAnalyzer::analyzeGlobals()
    {
        for (auto* sdf : pendingGlobals)
        {
            auto* stmt = static_cast<SemaStmtSymbolDef*>(this->analyzeSymbolDef(sdf, module->getRoot()));
            globalByNode[sdf] = stmt;

            auto* sym = module->getRoot()->getValue(sdf->name, false);
            if (sym != nullptr)
                sym->type = stmt->type;
        }
    }

    void SemaAnalyzer::analyzeFuncs()
    {
        for (auto* method : pendingMethods)
        {
            if (method != nullptr)
                this->analyzeFuncBody(method);
        }
        for (auto& pf : pendingFuncs)
        {
            SemaFunc* func = funcByNode[pf.first];
            if (func != nullptr && !func->isIntrinsic)
                this->analyzeFuncBody(func);
        }
    }

    void SemaAnalyzer::buildToplevels(AstNodeModule* node)
    {
        for (AstNode* stmt : node->items)
        {
            if (stmt == nullptr)
                continue;

            switch (stmt->category)
            {
                case AstCategory::STRUCT_DEF:
                {
                    auto* d = this->pushToplevel(SemaDeclKind::STRUCT);
                    d->type = typeByNode[stmt];
                    break;
                }
                case AstCategory::CLASS_DEF:
                {
                    auto* d = this->pushToplevel(SemaDeclKind::CLASS);
                    d->type = typeByNode[stmt];
                    break;
                }
                case AstCategory::ENUM_DEF:
                {
                    auto* d = this->pushToplevel(SemaDeclKind::ENUM);
                    d->type = typeByNode[stmt];
                    break;
                }
                case AstCategory::SCHEMA_DEF:
                {
                    auto* d = this->pushToplevel(SemaDeclKind::SCHEMA);
                    d->type = typeByNode[stmt];
                    break;
                }
                case AstCategory::META_DEF:
                {
                    auto* d = this->pushToplevel(SemaDeclKind::META);
                    d->meta = metaByNode[stmt];
                    break;
                }
                case AstCategory::PROC_DEF:
                    break;
                case AstCategory::FUNC_DEF:
                {
                    auto* fd = static_cast<AstNodeFuncDef*>(stmt);
                    auto* d = this->pushToplevel(SemaDeclKind::FUNC);
                    d->func = funcByNode[fd];
                    break;
                }
                case AstCategory::SYMBOL_DEF:
                {
                    auto* sdf = static_cast<AstNodeSymbolDef*>(stmt);
                    if (sdf->value != nullptr && sdf->value->category == AstCategory::FUNC_DEF)
                    {
                        auto* d = this->pushToplevel(SemaDeclKind::FUNC);
                        d->func = funcByNode[sdf->value];
                    }
                    else
                    {
                        auto* d = this->pushToplevel(SemaDeclKind::SYMBOL);
                        d->symbol = globalByNode[sdf];
                    }
                    break;
                }
                default:
                    break;
            }
        }
    }

    void SemaAnalyzer::collectExports(AstNodeModule* node)
    {
        for (auto& pair : node->exports)
        {
            AstNodeExport* exp = pair.second;
            if (exp == nullptr)
                continue;

            if (exp->moduleReexport)
            {
                SemaModule* dep = program->getModule(exp->modulePath);
                if (dep == nullptr)
                {
                    module->diagnostics().error(exp->modulePath,
                        "cannot re-export module '%s': module not found.",
                        exp->modulePath.cstr());
                    continue;
                }

                for (auto& v : dep->exportedValues)
                {
                    if (module->exportedValues.find(v.first) != module->exportedValues.end())
                        module->diagnostics().error(v.first,
                            "export '%s' conflicts with an existing export.", v.first.cstr());
                    else
                        module->exportedValues[v.first] = v.second;
                }
                for (auto& t : dep->exportedTypes)
                {
                    if (module->exportedTypes.find(t.first) != module->exportedTypes.end())
                        module->diagnostics().error(t.first,
                            "export '%s' conflicts with an existing export.", t.first.cstr());
                    else
                        module->exportedTypes[t.first] = t.second;
                }
                continue;
            }

            const String& name = pair.first;
            auto* v = module->getRoot()->getValue(name, false);
            if (v != nullptr)
            {
                v->exported = true;
                module->exportedValues[name] = v;
            }
            auto* t = module->getRoot()->getType(name, false);
            if (t != nullptr)
            {
                t->exported = true;
                module->exportedTypes[name] = t;
            }
            if (v == nullptr && t == nullptr)
                module->diagnostics().error(name, "exported name '%s' is not defined in this module.", name.cstr());
        }
    }

    bool SemaAnalyzer::matchesEntrySignature(SemaFunc* func) const
    {
        if (func == nullptr)
            return false;
        if (func->name != "main")
            return false;
        if (!func->typeParams.empty())
            return false;
        if (func->params.size() != 1)
            return false;

        const SemaFunc::Param& param = func->params[0];
        if (param.name != "args" || param.variable || param.type == nullptr || !param.type->isRef())
            return false;

        auto* handle = static_cast<SemaTypeHandle*>(param.type);
        if (handle->element == nullptr || !handle->element->isString())
            return false;

        return func->ret != nullptr && SemaTypeRegistry::equals(func->ret, registry->typeI32());
    }

    void SemaAnalyzer::applyEntryFunction(SemaFunc* func)
    {
        if (func == nullptr || module == nullptr || program == nullptr)
            return;
        if (program->entryModulePath.isEmpty())
            return;
        if (module->getName() != program->entryModulePath)
            return;
        if (func->name != "main")
            return;

        if (this->matchesEntrySignature(func))
        {
            func->isMain = true;
            return;
        }

        module->diagnostics().error(func->name,
            "entry function must be 'func main(val args: Ref<String>) -> I32'.");
    }
}
