#include "SemaAnalyzer.h"
#include "SemaSatisfaction.h"
#include "SemaTypeBuiltin.h"

namespace eokas
{
    /*
    ============================================================================
    ==== type resolution
    ============================================================================
    */
    SemaType* SemaAnalyzer::resolveType(AstNodeTypeRef* node, SemaScope* scope)
    {
        if (node == nullptr)
            return registry->typeError();

        const String& name = node->name;

        if (name == "void")
        {
            module->diagnostics().errorAt(node,
                "'void' is only allowed as a function return type.");
            return registry->typeError();
        }

        if (name == "Array")
        {
            module->diagnostics().errorAt(node, "unknown type 'Array'; use Ref<T> with make Type { } or make Type[count] { }.");
            return registry->typeError();
        }
        if (name == "Heap")
        {
            module->diagnostics().errorAt(node, "unknown type 'Heap'; use Ref<T> with make Type { } or make Type[count] { }.");
            return registry->typeError();
        }
        if (name == "Slot")
        {
            module->diagnostics().errorAt(node, "unknown type 'Slot'; use Ref<T>.");
            return registry->typeError();
        }
        if (name == "Ref")
            return this->resolveHandleType(name, SemaTypeKind::REF, node, scope);

        if (auto* prim = registry->getPrimitive(name))
            return prim;

        SemaTypeSymbol* sym = scope->getType(name);
        if (sym == nullptr || sym->type == nullptr)
        {
            module->diagnostics().errorAt(node, "unknown type '%s'.", name.cstr());
            return registry->typeError();
        }

        SemaType* t = sym->type;

        if (t->isStruct())
        {
            auto* st = static_cast<SemaTypeStruct*>(t);
            if (!st->typeParams.empty())
            {
                if (node->typeArgs.empty())
                {
                    module->diagnostics().errorAt(node, "generic type '%s' requires type arguments.", name.cstr());
                    return registry->typeError();
                }
                std::vector<SemaType*> args;
                for (auto* a : node->typeArgs)
                    args.push_back(this->resolveType(a, scope));
                if (args.size() != st->typeParams.size())
                    module->diagnostics().errorAt(node, "type '%s' expects %d type arguments, got %d.",
                        name.cstr(), (int) st->typeParams.size(), (int) args.size());
                return this->instantiateStruct(st, args, scope);
            }

            if (!node->typeArgs.empty())
                module->diagnostics().errorAt(node, "type '%s' is not generic.", name.cstr());
            return t;
        }

        if (t->isClass())
        {
            auto* st = static_cast<SemaTypeClass*>(t);
            if (!st->typeParams.empty())
            {
                if (node->typeArgs.empty())
                {
                    module->diagnostics().errorAt(node, "generic type '%s' requires type arguments.", name.cstr());
                    return registry->typeError();
                }
                std::vector<SemaType*> args;
                for (auto* a : node->typeArgs)
                    args.push_back(this->resolveType(a, scope));
                if (args.size() != st->typeParams.size())
                    module->diagnostics().errorAt(node, "type '%s' expects %d type arguments, got %d.",
                        name.cstr(), (int) st->typeParams.size(), (int) args.size());
                return this->instantiateClass(st, args, scope);
            }

            if (!node->typeArgs.empty())
                module->diagnostics().errorAt(node, "type '%s' is not generic.", name.cstr());
            return t;
        }

        if (t->isSchema())
        {
            auto* sc = static_cast<SemaTypeSchema*>(t);
            if (!sc->typeParams.empty())
            {
                if (node->typeArgs.empty())
                {
                    module->diagnostics().errorAt(node, "generic type '%s' requires type arguments.", name.cstr());
                    return registry->typeError();
                }
                std::vector<SemaType*> args;
                for (auto* a : node->typeArgs)
                    args.push_back(this->resolveType(a, scope));
                if (args.size() != sc->typeParams.size())
                    module->diagnostics().errorAt(node, "type '%s' expects %d type arguments, got %d.",
                        name.cstr(), (int) sc->typeParams.size(), (int) args.size());
                return this->instantiateSchema(sc, args, scope);
            }

            if (!node->typeArgs.empty())
                module->diagnostics().errorAt(node, "type '%s' is not generic.", name.cstr());
            return t;
        }

        if (t->isFunc())
        {
            auto* ft = static_cast<SemaTypeFunc*>(t);
            if (!ft->typeParams.empty())
            {
                if (node->typeArgs.empty())
                {
                    module->diagnostics().errorAt(node, "generic type '%s' requires type arguments.", name.cstr());
                    return registry->typeError();
                }
                std::vector<SemaType*> args;
                for (auto* a : node->typeArgs)
                    args.push_back(this->resolveType(a, scope));
                if (args.size() != ft->typeParams.size())
                    module->diagnostics().errorAt(node, "type '%s' expects %d type arguments, got %d.",
                        name.cstr(), (int) ft->typeParams.size(), (int) args.size());
                return this->instantiateFuncType(ft, args, scope);
            }

            if (!node->typeArgs.empty())
                module->diagnostics().errorAt(node, "type '%s' is not generic.", name.cstr());
            return t;
        }

        return t; // enum / generic-param
    }

    SemaType* SemaAnalyzer::resolveReturnType(AstNodeTypeRef* node, SemaScope* scope)
    {
        if (node == nullptr)
            return registry->typeVoid();
        if (node->name == "void")
            return registry->typeVoid();
        return this->resolveType(node, scope);
    }

    SemaType* SemaAnalyzer::resolveHandleType(const String& name, SemaTypeKind kind, AstNodeTypeRef* node, SemaScope* scope)
    {
        if (node->typeArgs.size() != 1)
        {
            module->diagnostics().errorAt(node, "%s requires exactly one type argument.", name.cstr());
            return registry->typeError();
        }
        SemaType* elem = this->resolveType(node->typeArgs[0], scope);
        if (elem == nullptr || elem->isError())
            return registry->typeError();
        return SemaNewHandle(module, kind, elem);
    }

    SemaTypeStruct* SemaAnalyzer::instantiateStruct(SemaTypeStruct* tpl, const std::vector<SemaType*>& args, SemaScope* scope)
    {
        (void) scope;
        String key = String("struct:") + this->mangleInstance(tpl->getName(), args);
        if (auto* cached = module->findStructInstance(key))
            return cached;

        auto* inst = module->newType<SemaTypeStruct>(tpl->getName());
        inst->typeArgs = args;
        inst->node = tpl->node;
        inst->origin = tpl;
        module->cacheStructInstance(key, inst);

        if (tpl->node == nullptr)
            return inst;

        SemaScope* paramScope = module->newScope(SemaScopeKind::CLASS, module->getRoot());
        for (size_t i = 0; i < tpl->typeParams.size() && i < args.size(); i++)
            this->addTypeSymbol(paramScope, tpl->typeParams[i], args[i], "type");

        this->checkTypeArgConstrains(tpl->getName(), tpl->node->genericDefs, args, paramScope);

        for (auto& m : tpl->node->members)
        {
            SemaTypeStruct::Field field;
            field.name = m.name;
            field.type = this->resolveType(m.type, paramScope);
            field.isConst = m.isConst;
            if (m.value != nullptr)
            {
                field.value = this->analyzeExpr(m.value, paramScope);
                if (field.value != nullptr && field.type != nullptr
                    && !this->couldConvertTo(field.value, field.type))
                {
                    module->diagnostics().errorAt(tpl->node,
                        "field '%s' expects type '%s' but got '%s'.",
                        field.name.cstr(),
                        SemaTypeRegistry::describe(field.type).cstr(),
                        SemaTypeRegistry::describe(field.value->type).cstr());
                }
            }
            inst->fields.push_back(field);
        }
        return inst;
    }

    SemaTypeClass* SemaAnalyzer::instantiateClass(SemaTypeClass* tpl, const std::vector<SemaType*>& args, SemaScope* scope)
    {
        (void) scope;
        String key = this->mangleInstance(tpl->getName(), args);
        if (auto* cached = module->findInstance(key))
            return cached;

        auto* inst = module->newType<SemaTypeClass>(tpl->getName());
        inst->typeArgs = args;
        inst->node = tpl->node;
        inst->origin = tpl;
        module->cacheInstance(key, inst);

        if (tpl->node == nullptr)
            return inst;

        SemaScope* paramScope = module->newScope(SemaScopeKind::CLASS, module->getRoot());
        for (size_t i = 0; i < tpl->typeParams.size() && i < args.size(); i++)
        {
            auto* psym = this->addTypeSymbol(paramScope, tpl->typeParams[i], args[i], "type");
            (void) psym;
        }

        this->checkTypeArgConstrains(tpl->getName(), tpl->node->genericDefs, args, paramScope);

        for (auto& m : tpl->node->members)
        {
            SemaTypeClass::Field field;
            field.name = m.name;
            field.type = this->resolveType(m.type, paramScope);
            field.isConst = m.isConst;
            if (m.value != nullptr)
            {
                field.value = this->analyzeExpr(m.value, paramScope);
                if (field.value != nullptr && field.type != nullptr
                    && !this->couldConvertTo(field.value, field.type))
                {
                    module->diagnostics().errorAt(tpl->node,
                        "field '%s' expects type '%s' but got '%s'.",
                        field.name.cstr(),
                        SemaTypeRegistry::describe(field.type).cstr(),
                        SemaTypeRegistry::describe(field.value->type).cstr());
                }
            }
            inst->fields.push_back(field);
        }
        for (auto* schemaType : tpl->node->schemas)
        {
            SemaType* s = this->resolveType(schemaType, paramScope);
            if (s != nullptr && s->isSchema())
                inst->schemas.push_back(static_cast<SemaTypeSchema*>(s));
        }

        for (auto* method : tpl->node->methods)
        {
            if (method == nullptr)
                continue;
            SemaFunc* instFn = this->analyzeFuncSignature(method, method->name, paramScope);
            auto* thisSym = this->addValueSymbol(instFn->scope, "this", true, nullptr);
            thisSym->type = inst;
            this->analyzeFuncBody(instFn);
            inst->methods.push_back(instFn);
        }

        this->checkClassSatisfies(inst);
        return inst;
    }

    SemaType* SemaAnalyzer::selfClassType(SemaTypeClass* type, SemaScope* scope)
    {
        if (type == nullptr)
            return registry->typeError();
        if (type->typeParams.empty())
            return type;

        std::vector<SemaType*> args;
        args.reserve(type->typeParams.size());
        for (const String& p : type->typeParams)
        {
            SemaTypeSymbol* sym = scope != nullptr ? scope->getType(p) : nullptr;
            if (sym == nullptr || sym->type == nullptr)
            {
                module->diagnostics().errorAt(type->node,
                    "missing type parameter '%s' for 'this'.", p.cstr());
                return registry->typeError();
            }
            args.push_back(sym->type);
        }
        return this->instantiateClass(type, args, scope);
    }

    SemaTypeFunc* SemaAnalyzer::instantiateFuncType(SemaTypeFunc* tpl, const std::vector<SemaType*>& args, SemaScope* scope)
    {
        (void) scope;
        std::map<String, SemaType*> binding;
        for (size_t i = 0; i < tpl->typeParams.size() && i < args.size(); i++)
            binding[tpl->typeParams[i]] = args[i];

        for (size_t i = 0; i < tpl->typeParams.size() && i < args.size(); i++)
        {
            if (i >= tpl->typeParamConstrains.size())
                continue;
            for (auto* c : tpl->typeParamConstrains[i])
            {
                if (c == nullptr)
                    continue;
                this->checkConstrain(tpl->getName(), tpl->typeParams[i], args[i], this->substituteType(c, binding));
            }
        }

        auto* inst = static_cast<SemaTypeFunc*>(this->substituteType(tpl, binding));
        inst->typeParams.clear();
        inst->typeParamConstrains.clear();
        return inst;
    }

    SemaTypeSchema* SemaAnalyzer::instantiateSchema(SemaTypeSchema* tpl, const std::vector<SemaType*>& args, SemaScope* scope)
    {
        (void) scope;
        String key = String("schema:") + this->mangleInstance(tpl->getName(), args);
        if (auto* cached = module->findSchemaInstance(key))
            return cached;

        auto* inst = module->newType<SemaTypeSchema>(tpl->getName());
        inst->typeArgs = args;
        inst->node = tpl->node;
        inst->origin = tpl;
        inst->isKernel = tpl->isKernel;
        module->cacheSchemaInstance(key, inst);

        SemaScope* paramScope = module->newScope(SemaScopeKind::CLASS, module->getRoot());
        for (size_t i = 0; i < tpl->typeParams.size() && i < args.size(); i++)
            this->addTypeSymbol(paramScope, tpl->typeParams[i], args[i], "type");

        if (tpl->node != nullptr)
            this->checkTypeArgConstrains(tpl->getName(), tpl->node->genericDefs, args, paramScope);

        std::map<String, SemaType*> binding;
        for (size_t i = 0; i < tpl->typeParams.size() && i < args.size(); i++)
            binding[tpl->typeParams[i]] = args[i];

        for (const auto& m : tpl->methods)
        {
            SemaTypeSchema::Method mm;
            mm.name = m.name;
            mm.type = m.type != nullptr
                ? static_cast<SemaTypeFunc*>(this->substituteType(m.type, binding))
                : nullptr;
            inst->methods.push_back(mm);

            SemaTypeSchema::Member sm;
            sm.name = m.name;
            sm.type = mm.type;
            sm.isFunc = true;
            inst->members.push_back(sm);
        }

        if (tpl->node != nullptr)
        {
            for (auto* baseType : tpl->node->bases)
            {
                SemaType* b = this->resolveType(baseType, paramScope);
                if (b != nullptr && b->isSchema())
                    inst->bases.push_back(static_cast<SemaTypeSchema*>(b));
            }
        }

        this->computeSchemaEffective(inst);
        return inst;
    }

    SemaType* SemaAnalyzer::substituteType(SemaType* t, const std::map<String, SemaType*>& binding)
    {
        if (t == nullptr)
            return nullptr;

        switch (t->getKind())
        {
            case SemaTypeKind::GENERIC_PARAM:
            {
                auto iter = binding.find(t->getName());
                return iter != binding.end() ? iter->second : t;
            }
            case SemaTypeKind::REF:
            {
                auto* h = static_cast<SemaTypeHandle*>(t);
                SemaType* elem = this->substituteType(h->element, binding);
                if (elem == h->element)
                    return t;
                return SemaNewHandle(module, t->getKind(), elem);
            }
            case SemaTypeKind::FUNC:
            {
                auto* f = static_cast<SemaTypeFunc*>(t);
                auto* nf = module->newType<SemaTypeFunc>("func");
                nf->ret = this->substituteType(f->ret, binding);
                for (auto* p : f->params)
                    nf->params.push_back(this->substituteType(p, binding));
                nf->paramVariable = f->paramVariable;
                nf->varg = f->varg;
                nf->typeParams = f->typeParams;
                for (const auto& cs : f->typeParamConstrains)
                {
                    std::vector<SemaType*> subst;
                    for (auto* c : cs)
                        subst.push_back(this->substituteType(c, binding));
                    nf->typeParamConstrains.push_back(subst);
                }
                return nf;
            }
            case SemaTypeKind::STRUCT:
            {
                auto* st = static_cast<SemaTypeStruct*>(t);
                if (st->typeArgs.empty())
                    return t;

                std::vector<SemaType*> args;
                bool changed = false;
                for (auto* a : st->typeArgs)
                {
                    SemaType* sa = this->substituteType(a, binding);
                    if (sa != a)
                        changed = true;
                    args.push_back(sa);
                }
                if (!changed)
                    return t;

                auto* tsym = module->getRoot()->getType(st->getName());
                if (tsym == nullptr || tsym->type == nullptr || !tsym->type->isStruct())
                    return t;
                return this->instantiateStruct(static_cast<SemaTypeStruct*>(tsym->type), args, module->getRoot());
            }
            case SemaTypeKind::CLASS:
            {
                auto* st = static_cast<SemaTypeClass*>(t);
                if (st->typeArgs.empty())
                    return t;

                std::vector<SemaType*> args;
                bool changed = false;
                for (auto* a : st->typeArgs)
                {
                    SemaType* sa = this->substituteType(a, binding);
                    if (sa != a)
                        changed = true;
                    args.push_back(sa);
                }
                if (!changed)
                    return t;

                auto* tsym = module->getRoot()->getType(st->getName());
                if (tsym == nullptr || tsym->type == nullptr || !tsym->type->isClass())
                    return t;
                return this->instantiateClass(static_cast<SemaTypeClass*>(tsym->type), args, module->getRoot());
            }
            case SemaTypeKind::SCHEMA:
            {
                auto* sc = static_cast<SemaTypeSchema*>(t);
                if (sc->typeArgs.empty() && sc->typeParams.empty())
                    return t;

                std::vector<SemaType*> args;
                bool changed = false;
                std::vector<SemaType*> src = sc->typeArgs.empty() ? std::vector<SemaType*>{} : sc->typeArgs;
                if (src.empty())
                    return t;
                for (auto* a : src)
                {
                    SemaType* sa = this->substituteType(a, binding);
                    if (sa != a)
                        changed = true;
                    args.push_back(sa);
                }
                if (!changed)
                    return t;

                auto* tsym = module->getRoot()->getType(sc->getName());
                if (tsym == nullptr || tsym->type == nullptr || !tsym->type->isSchema())
                    return t;
                return this->instantiateSchema(static_cast<SemaTypeSchema*>(tsym->type), args, module->getRoot());
            }
            default:
                return t;
        }
    }

    bool SemaAnalyzer::inferGenericBinding(SemaType* paramType, SemaType* argType, std::map<String, SemaType*>& binding)
    {
        if (paramType == nullptr || argType == nullptr)
            return false;
        if (paramType->isGenericParam())
        {
            auto it = binding.find(paramType->getName());
            if (it == binding.end())
            {
                binding[paramType->getName()] = argType;
                return true;
            }
            return SemaTypeRegistry::equals(it->second, argType);
        }
        if (paramType->getKind() != argType->getKind())
            return SemaTypeRegistry::couldCastTo(argType, paramType);
        if (paramType->isRef())
        {
            auto* ph = static_cast<SemaTypeHandle*>(paramType);
            auto* ah = static_cast<SemaTypeHandle*>(argType);
            return this->inferGenericBinding(ph->element, ah->element, binding);
        }
        if (paramType->isFunc())
        {
            auto* pf = static_cast<SemaTypeFunc*>(paramType);
            auto* af = static_cast<SemaTypeFunc*>(argType);
            if (pf->params.size() != af->params.size())
                return false;
            if (!this->inferGenericBinding(pf->ret, af->ret, binding))
                return false;
            for (size_t i = 0; i < pf->params.size(); i++)
            {
                if (!this->inferGenericBinding(pf->params[i], af->params[i], binding))
                    return false;
            }
            return true;
        }
        if (paramType->isStruct() && argType->isStruct())
        {
            auto* ps = static_cast<SemaTypeStruct*>(paramType);
            auto* as = static_cast<SemaTypeStruct*>(argType);
            if (ps->getName() == as->getName() && !as->typeArgs.empty())
            {
                bool ok = true;
                if (!ps->typeArgs.empty() && ps->typeArgs.size() == as->typeArgs.size())
                {
                    for (size_t i = 0; i < ps->typeArgs.size(); i++)
                    {
                        if (ps->typeArgs[i]->isGenericParam())
                        {
                            auto it = binding.find(ps->typeArgs[i]->getName());
                            if (it == binding.end())
                                binding[ps->typeArgs[i]->getName()] = as->typeArgs[i];
                            else if (!SemaTypeRegistry::equals(it->second, as->typeArgs[i]))
                                ok = false;
                        }
                        else if (!SemaTypeRegistry::equals(ps->typeArgs[i], as->typeArgs[i]))
                            ok = false;
                    }
                    if (ok)
                        return true;
                }
                else if (!ps->typeParams.empty() && ps->typeArgs.empty()
                    && as->typeArgs.size() == ps->typeParams.size())
                {
                    for (size_t i = 0; i < ps->typeParams.size(); i++)
                    {
                        auto it = binding.find(ps->typeParams[i]);
                        if (it == binding.end())
                            binding[ps->typeParams[i]] = as->typeArgs[i];
                        else if (!SemaTypeRegistry::equals(it->second, as->typeArgs[i]))
                            ok = false;
                    }
                    if (ok)
                        return true;
                }
            }
        }
        if (paramType->isClass() && argType->isClass())
        {
            auto* ps = static_cast<SemaTypeClass*>(paramType);
            auto* as = static_cast<SemaTypeClass*>(argType);
            if (ps->getName() == as->getName() && !as->typeArgs.empty())
            {
                bool ok = true;
                if (!ps->typeArgs.empty() && ps->typeArgs.size() == as->typeArgs.size())
                {
                    for (size_t i = 0; i < ps->typeArgs.size(); i++)
                    {
                        if (ps->typeArgs[i]->isGenericParam())
                        {
                            auto it = binding.find(ps->typeArgs[i]->getName());
                            if (it == binding.end())
                                binding[ps->typeArgs[i]->getName()] = as->typeArgs[i];
                            else if (!SemaTypeRegistry::equals(it->second, as->typeArgs[i]))
                                ok = false;
                        }
                        else if (!SemaTypeRegistry::equals(ps->typeArgs[i], as->typeArgs[i]))
                            ok = false;
                    }
                    if (ok)
                        return true;
                }
                else if (!ps->typeParams.empty() && ps->typeArgs.empty()
                    && as->typeArgs.size() == ps->typeParams.size())
                {
                    for (size_t i = 0; i < ps->typeParams.size(); i++)
                    {
                        auto it = binding.find(ps->typeParams[i]);
                        if (it == binding.end())
                            binding[ps->typeParams[i]] = as->typeArgs[i];
                        else if (!SemaTypeRegistry::equals(it->second, as->typeArgs[i]))
                            ok = false;
                    }
                    if (ok)
                        return true;
                }
            }
        }
        if (paramType->isSchema() && argType->isSchema())
        {
            auto* ps = static_cast<SemaTypeSchema*>(paramType);
            auto* as = static_cast<SemaTypeSchema*>(argType);
            if (ps->getName() == as->getName() && !as->typeArgs.empty())
            {
                bool ok = true;
                if (!ps->typeArgs.empty() && ps->typeArgs.size() == as->typeArgs.size())
                {
                    for (size_t i = 0; i < ps->typeArgs.size(); i++)
                    {
                        if (ps->typeArgs[i]->isGenericParam())
                        {
                            auto it = binding.find(ps->typeArgs[i]->getName());
                            if (it == binding.end())
                                binding[ps->typeArgs[i]->getName()] = as->typeArgs[i];
                            else if (!SemaTypeRegistry::equals(it->second, as->typeArgs[i]))
                                ok = false;
                        }
                        else if (!SemaTypeRegistry::equals(ps->typeArgs[i], as->typeArgs[i]))
                            ok = false;
                    }
                    if (ok)
                        return true;
                }
                else if (!ps->typeParams.empty() && ps->typeArgs.empty()
                    && as->typeArgs.size() == ps->typeParams.size())
                {
                    for (size_t i = 0; i < ps->typeParams.size(); i++)
                    {
                        auto it = binding.find(ps->typeParams[i]);
                        if (it == binding.end())
                            binding[ps->typeParams[i]] = as->typeArgs[i];
                        else if (!SemaTypeRegistry::equals(it->second, as->typeArgs[i]))
                            ok = false;
                    }
                    if (ok)
                        return true;
                }
            }
        }
        return SemaTypeRegistry::equals(paramType, argType);
    }

    bool SemaAnalyzer::hasDefaultValue(SemaType* t)
    {
        if (t == nullptr || t->isError())
            return false;
        if (t->isStruct())
        {
            auto* st = static_cast<SemaTypeStruct*>(t);
            if (st->fields.empty() && st->node != nullptr && st->origin == nullptr)
            {
                if (st->node->members.empty())
                    return true;
                for (const auto& m : st->node->members)
                {
                    if (m.value == nullptr)
                        return false;
                }
                return true;
            }
            for (const auto& f : st->fields)
            {
                if (f.value == nullptr)
                    return false;
            }
            return !st->fields.empty() || (st->node != nullptr && st->node->members.empty());
        }
        if (t->isClass())
        {
            auto* st = static_cast<SemaTypeClass*>(t);
            // Function signatures are resolved before completeClass, so a
            // same-module struct can still have empty fields here. Fall back
            // to AST default expressions in that window (List<FileInfo>).
            if (st->fields.empty() && st->node != nullptr && st->origin == nullptr)
            {
                if (st->node->members.empty())
                    return true;
                for (const auto& m : st->node->members)
                {
                    if (m.value == nullptr)
                        return false;
                }
                return true;
            }
            for (const auto& f : st->fields)
            {
                if (f.value == nullptr)
                    return false;
            }
            return !st->fields.empty() || (st->node != nullptr && st->node->members.empty());
        }
        return t->hasDefaultValue();
    }

    /*
    ============================================================================
    ==== functions
    ============================================================================
    */
    SemaFunc* SemaAnalyzer::analyzeFuncSignature(AstNodeFuncDef* node, const String& name, SemaScope* parentScope)
    {
        auto* func = module->newFunc();
        func->name = name;
        func->node = node;

        SemaScope* scope = module->newScope(SemaScopeKind::FUNCTION, parentScope);
        func->scope = scope;

        for (auto* gd : node->genericDefs)
        {
            if (gd == nullptr)
                continue;
            if (parentScope != nullptr && parentScope->getType(gd->name) != nullptr)
            {
                module->diagnostics().errorAt(gd,
                    "type '%s' is already defined.", gd->name.cstr());
            }
            func->typeParams.push_back(gd->name);
        }
        this->bindGenericParams(scope, func->typeParams);
        this->bindGenericConstrains(scope, node->genericDefs);

        auto* ft = module->newType<SemaTypeFunc>("func");
        ft->typeParams = func->typeParams;
        for (auto* gd : node->genericDefs)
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

        for (auto* arg : node->funcArgs)
        {
            if (arg == nullptr)
                continue;
            SemaFunc::Param p;
            p.name = arg->name;
            p.type = this->resolveType(arg->type, scope);
            p.variable = arg->variable;
            func->params.push_back(p);
            ft->params.push_back(p.type);
            ft->paramVariable.push_back(arg->variable);

            auto* vsym = this->addValueSymbol(scope, arg->name, arg->variable, arg);
            vsym->type = p.type;
            vsym->isParameter = true;
        }

        func->ret = node->funcRet != nullptr ? this->resolveReturnType(node->funcRet, scope) : registry->typeVoid();
        ft->ret = func->ret;
        func->type = ft;

        return func;
    }

    void SemaAnalyzer::analyzeFuncBody(SemaFunc* func)
    {
        if (func == nullptr || func->node == nullptr)
            return;

        SemaFunc* savedFunc = activeFunc;
        activeFunc = func;
        SemaType* savedRet = currentReturnType;
        currentReturnType = func->ret;

        for (AstNodeStmt* stmt : func->node->funcBody)
        {
            SemaStmt* s = this->analyzeStmt(stmt, func->scope);
            if (s != nullptr)
                func->body.push_back(s);
        }

        currentReturnType = savedRet;
        activeFunc = savedFunc;
    }

    /*
    ============================================================================
    ==== helpers
    ============================================================================
    */
    SemaExpr* SemaAnalyzer::errorExpr()
    {
        auto* e = module->newExpr<SemaExprError>();
        e->type = registry->typeError();
        return e;
    }

    bool SemaAnalyzer::expectBool(SemaExpr* expr, const String& context)
    {
        if (expr == nullptr || expr->type == nullptr)
            return false;
        if (expr->type->isError())
            return true;
        if (expr->type->isBool())
            return true;
        module->diagnostics().error(expr->sourceMap, "condition must be of type 'Bool', got '%s'.",
            SemaTypeRegistry::describe(expr->type).cstr());
        return false;
    }

    bool SemaAnalyzer::isSchemaType(SemaType* t) const
    {
        return t != nullptr && t->isSchema();
    }

    void SemaAnalyzer::checkTypeArgConstrains(const String& context,
        const std::vector<AstNodeGenericDef*>& defs,
        const std::vector<SemaType*>& args,
        SemaScope* scope)
    {
        for (size_t i = 0; i < defs.size() && i < args.size(); i++)
        {
            AstNodeGenericDef* gd = defs[i];
            if (gd == nullptr || gd->constrains.empty())
                continue;
            for (auto* cref : gd->constrains)
            {
                SemaType* c = this->resolveType(cref, scope);
                this->checkConstrain(context, gd->name, args[i], c);
            }
        }
    }

    void SemaAnalyzer::checkConstrain(const String& context, const String& paramName, SemaType* arg, SemaType* schema)
    {
        if (arg == nullptr || arg->isError())
            return;
        if (schema == nullptr || schema->isError())
            return;
        if (!schema->isSchema())
        {
            module->diagnostics().error(SourceMap{}, "Constrains on '%s' must be a schema, got '%s'.",
                paramName.cstr(), SemaTypeRegistry::describe(schema).cstr());
            return;
        }
        // Analyzing a generic definition instantiates `Holder<T>` / `this` with the
        // open parameter itself. Satisfies is checked when the definition is closed.
        if (arg->isGenericParam())
            return;
        if (!SemaSatisfaction::satisfies(arg, static_cast<SemaTypeSchema*>(schema)))
        {
            module->diagnostics().error(SourceMap{},
                "type '%s' does not satisfy schema '%s' (Constrains on '%s').",
                SemaTypeRegistry::describe(arg).cstr(),
                SemaTypeRegistry::describe(schema).cstr(),
                paramName.cstr());
        }
    }

    bool SemaAnalyzer::isIntLiteral(SemaExpr* expr)
    {
        return expr != nullptr && expr->kind == SemaExprKind::LITERAL_INT;
    }

    bool SemaAnalyzer::isFloatLiteral(SemaExpr* expr)
    {
        return expr != nullptr && expr->kind == SemaExprKind::LITERAL_FLOAT;
    }

    bool SemaAnalyzer::couldCastTo(SemaExpr* from, SemaType* to)
    {
        if (to == nullptr || from == nullptr || from->type == nullptr)
            return false;
        if (to->isError() || from->type->isError())
            return true;
        if (isIntLiteral(from) && to->isInteger())
            return true;
        if (isFloatLiteral(from) && to->isFloat())
            return true;
        return SemaTypeRegistry::couldCastTo(from->type, to);
    }

    bool SemaAnalyzer::satisfiesToStar(SemaType* from, SemaType* to) const
    {
        if (from == nullptr || to == nullptr || builtins == nullptr)
            return false;
        if (from->isGenericParam() || to->isGenericParam())
            return false;
        const String& dest = to->getName();
        bool target = dest == "I8" || dest == "I16" || dest == "I32" || dest == "I64"
            || dest == "U8" || dest == "U16" || dest == "U32" || dest == "U64"
            || dest == "F32" || dest == "F64" || dest == "Bool" || dest == "String";
        if (!target)
            return false;
        SemaTypeSchema* schema = builtins->getSchema(String("To") + dest);
        if (schema == nullptr)
            return false;
        return SemaSatisfaction::satisfies(from, schema);
    }

    bool SemaAnalyzer::isPlaceExpr(SemaExpr* expr)
    {
        if (expr == nullptr)
            return false;
        if (expr->kind == SemaExprKind::SYMBOL_REF)
            return true;
        if (expr->kind == SemaExprKind::OBJECT_REF)
        {
            auto* ref = static_cast<SemaExprObjectRef*>(expr);
            if (ref->obj == nullptr || ref->obj->type == nullptr)
                return false;
            if (ref->obj->type->isEnum() || ref->obj->type->isSchema())
                return false;
            return isPlaceExpr(ref->obj);
        }
        return false;
    }

    static const SemaTypeStruct::Field* structFieldForKey(SemaExpr* obj, const String& key)
    {
        if (obj == nullptr || obj->type == nullptr || !obj->type->isStruct())
            return nullptr;
        return static_cast<SemaTypeStruct*>(obj->type)->getField(key);
    }

    static const SemaTypeClass::Field* classFieldForKey(SemaExpr* obj, const String& key)
    {
        if (obj == nullptr || obj->type == nullptr || !obj->type->isClass())
            return nullptr;
        return static_cast<SemaTypeClass*>(obj->type)->getField(key);
    }

    bool SemaAnalyzer::isMutablePlace(SemaExpr* expr) const
    {
        if (expr == nullptr)
            return false;
        if (expr->kind == SemaExprKind::SYMBOL_REF)
        {
            auto* ref = static_cast<SemaExprSymbolRef*>(expr);
            return ref->symbol != nullptr && ref->symbol->mutability;
        }
        if (expr->kind == SemaExprKind::OBJECT_REF)
        {
            auto* ref = static_cast<SemaExprObjectRef*>(expr);
            if (ref->obj == nullptr || ref->obj->type == nullptr)
                return false;
            if (ref->obj->type->isSchema() || ref->obj->type->isEnum())
                return false;
            const SemaTypeStruct::Field* sfield = structFieldForKey(ref->obj, ref->key);
            if (sfield != nullptr)
            {
                if (sfield->isConst)
                    return false;
                return this->isMutablePlace(ref->obj);
            }
            const SemaTypeClass::Field* mid = classFieldForKey(ref->obj, ref->key);
            if (mid == nullptr || mid->isConst)
                return false;
            return this->isMutablePlace(ref->obj);
        }
        return false;
    }

    void SemaAnalyzer::checkFieldWrite(SemaExpr* left, SemaScope* scope)
    {
        (void)scope;
        if (left == nullptr || left->kind != SemaExprKind::OBJECT_REF)
            return;
        auto* ref = static_cast<SemaExprObjectRef*>(left);
        const SemaTypeStruct::Field* starget = structFieldForKey(ref->obj, ref->key);
        const SemaTypeClass::Field* target = classFieldForKey(ref->obj, ref->key);
        if (starget == nullptr && target == nullptr)
            return;
        const bool fieldIsConst = starget != nullptr ? starget->isConst : target->isConst;
        if (fieldIsConst)
        {
            module->diagnostics().error(ref->sourceMap,
                "cannot assign to immutable 'val' field '%s'.", ref->key.cstr());
            return;
        }
        if (!this->isMutablePlace(left))
        {
            module->diagnostics().error(ref->sourceMap,
                "cannot assign to field '%s' on an immutable expression.", ref->key.cstr());
        }
    }

    bool SemaAnalyzer::couldConvertTo(SemaExpr* from, SemaType* to)
    {
        if (this->couldCastTo(from, to))
            return true;
        if (from == nullptr || to == nullptr || from->type == nullptr)
            return false;
        if (to->isRef() && this->isPlaceExpr(from))
        {
            auto* handle = static_cast<SemaTypeHandle*>(to);
            if (handle->element != nullptr && SemaTypeRegistry::equals(from->type, handle->element))
                return true;
        }
        // Stricter than To*: int literals still do not become floats,
        // float literals still do not become integers.
        if (isIntLiteral(from) && to->isFloat())
            return false;
        if (isFloatLiteral(from) && to->isInteger())
            return false;
        return this->satisfiesToStar(from->type, to);
    }

    bool SemaAnalyzer::operandsMutuallyCastable(SemaExpr* left, SemaExpr* right)
    {
        if (left == nullptr || right == nullptr || left->type == nullptr || right->type == nullptr)
            return false;
        if (left->type->isError() || right->type->isError())
            return true;
        return SemaTypeRegistry::mutuallyCastable(left->type, right->type)
            || this->couldCastTo(left, right->type)
            || this->couldCastTo(right, left->type);
    }

    String SemaAnalyzer::mangleInstance(const String& base, const std::vector<SemaType*>& args)
    {
        String key = base;
        key += "<";
        for (size_t i = 0; i < args.size(); i++)
        {
            if (i > 0) key += ",";
            key += SemaTypeRegistry::describe(args[i]);
        }
        key += ">";
        return key;
    }

    void SemaAnalyzer::bindGenericParams(SemaScope* scope, const std::vector<String>& names)
    {
        for (auto& tp : names)
            this->addTypeSymbol(scope, tp, module->newType<SemaTypeGenericParam>(tp), "type");
    }

    std::vector<SemaType*> SemaAnalyzer::resolveConstrainList(AstNodeGenericDef* gd, SemaScope* scope)
    {
        std::vector<SemaType*> out;
        if (gd == nullptr)
            return out;
        for (auto* cref : gd->constrains)
        {
            SemaType* c = this->resolveType(cref, scope);
            if (c == nullptr)
                continue;
            bool dup = false;
            for (auto* prev : out)
            {
                if (SemaTypeRegistry::equals(prev, c))
                {
                    dup = true;
                    break;
                }
            }
            if (dup)
            {
                module->diagnostics().errorAt(gd,
                    "duplicate Constrains schema '%s' on '%s'.",
                    SemaTypeRegistry::describe(c).cstr(), gd->name.cstr());
                continue;
            }
            out.push_back(c);
        }
        return out;
    }

    void SemaAnalyzer::bindGenericConstrains(SemaScope* scope, const std::vector<AstNodeGenericDef*>& defs)
    {
        for (auto* gd : defs)
        {
            if (gd == nullptr)
                continue;
            SemaTypeSymbol* tsym = scope != nullptr ? scope->getType(gd->name, false) : nullptr;
            if (tsym == nullptr || tsym->type == nullptr || !tsym->type->isGenericParam())
                continue;
            auto* gp = static_cast<SemaTypeGenericParam*>(tsym->type);
            gp->constrains.clear();
            for (auto* c : this->resolveConstrainList(gd, scope))
            {
                if (c != nullptr && c->isSchema())
                    gp->constrains.push_back(static_cast<SemaTypeSchema*>(c));
                else if (c != nullptr && !c->isError())
                {
                    module->diagnostics().errorAt(gd,
                        "Constrains on '%s' must be a schema, got '%s'.",
                        gd->name.cstr(), SemaTypeRegistry::describe(c).cstr());
                }
            }
        }
    }

    SemaTypeSymbol* SemaAnalyzer::addTypeSymbol(SemaScope* scope, const String& name, SemaType* type, const char* noun)
    {
        auto* sym = module->newTypeSymbol();
        sym->name = name;
        sym->type = type;
        if (!scope->addType(sym))
            module->diagnostics().error(SourceMap{}, "%s '%s' is already defined.", noun, name.cstr());
        return sym;
    }

    SemaValueSymbol* SemaAnalyzer::addValueSymbol(SemaScope* scope, const String& name, bool mutability, AstNode* decl)
    {
        auto* sym = module->newValueSymbol();
        sym->name = name;
        sym->mutability = mutability;
        sym->decl = decl;
        sym->scope = scope;
        if (!scope->addValue(sym))
            module->diagnostics().errorAt(decl, "symbol '%s' is already defined.", name.cstr());
        return sym;
    }

    SemaDecl* SemaAnalyzer::pushToplevel(SemaDeclKind kind)
    {
        auto* d = module->newDecl(kind);
        module->toplevels().push_back(d);
        return d;
    }

    SemaTypeOpsContext SemaAnalyzer::opsContext() const
    {
        SemaTypeOpsContext ctx;
        ctx.module = module;
        ctx.registry = registry;
        ctx.builtins = builtins;
        return ctx;
    }
}
