#include "SemaAnalyzer.h"
#include "SemaSatisfaction.h"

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
            return registry->typeVoid();

        const String& name = node->name;

        if (name == "void")
            return registry->typeVoid();

        if (name == "Array")
            return this->resolveHandleType(name, SemaTypeKind::ARRAY, node, scope);
        if (name == "Heap")
            return this->resolveHandleType(name, SemaTypeKind::HEAP, node, scope);
        if (name == "Ref")
            return this->resolveHandleType(name, SemaTypeKind::REF, node, scope);

        if (auto* prim = registry->getPrimitive(name))
            return prim;

        SemaTypeSymbol* sym = scope->getType(name);
        if (sym == nullptr || sym->type == nullptr)
        {
            module->diagnostics().error(name, "unknown type '%s'.", name.cstr());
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
                    module->diagnostics().error(name, "generic type '%s' requires type arguments.", name.cstr());
                    return registry->typeError();
                }
                std::vector<SemaType*> args;
                for (auto* a : node->typeArgs)
                    args.push_back(this->resolveType(a, scope));
                if (args.size() != st->typeParams.size())
                    module->diagnostics().error(name, "type '%s' expects %d type arguments, got %d.",
                        name.cstr(), (int) st->typeParams.size(), (int) args.size());
                return this->instantiateStruct(st, args, scope);
            }

            if (!node->typeArgs.empty())
                module->diagnostics().error(name, "type '%s' is not generic.", name.cstr());
            return t;
        }

        if (t->isSchema())
        {
            auto* sc = static_cast<SemaTypeSchema*>(t);
            if (!sc->typeParams.empty())
            {
                if (node->typeArgs.empty())
                {
                    module->diagnostics().error(name, "generic type '%s' requires type arguments.", name.cstr());
                    return registry->typeError();
                }
                std::vector<SemaType*> args;
                for (auto* a : node->typeArgs)
                    args.push_back(this->resolveType(a, scope));
                if (args.size() != sc->typeParams.size())
                    module->diagnostics().error(name, "type '%s' expects %d type arguments, got %d.",
                        name.cstr(), (int) sc->typeParams.size(), (int) args.size());
                return this->instantiateSchema(sc, args, scope);
            }

            if (!node->typeArgs.empty())
                module->diagnostics().error(name, "type '%s' is not generic.", name.cstr());
            return t;
        }

        if (t->isFunc())
        {
            auto* ft = static_cast<SemaTypeFunc*>(t);
            if (!ft->typeParams.empty())
            {
                if (node->typeArgs.empty())
                {
                    module->diagnostics().error(name, "generic type '%s' requires type arguments.", name.cstr());
                    return registry->typeError();
                }
                std::vector<SemaType*> args;
                for (auto* a : node->typeArgs)
                    args.push_back(this->resolveType(a, scope));
                if (args.size() != ft->typeParams.size())
                    module->diagnostics().error(name, "type '%s' expects %d type arguments, got %d.",
                        name.cstr(), (int) ft->typeParams.size(), (int) args.size());
                return this->instantiateFuncType(ft, args, scope);
            }

            if (!node->typeArgs.empty())
                module->diagnostics().error(name, "type '%s' is not generic.", name.cstr());
            return t;
        }

        return t; // enum / generic-param
    }

    SemaType* SemaAnalyzer::resolveHandleType(const String& name, SemaTypeKind kind, AstNodeTypeRef* node, SemaScope* scope)
    {
        if (node->typeArgs.size() != 1)
        {
            module->diagnostics().error(name, "%s requires exactly one type argument.", name.cstr());
            return registry->typeError();
        }
        SemaType* elem = this->resolveType(node->typeArgs[0], scope);
        if (elem != nullptr && elem->isVoid())
        {
            module->diagnostics().error(name, "%s element type cannot be 'void'.", name.cstr());
            return registry->typeError();
        }
        return module->newType<SemaTypeHandle>(kind, name, elem);
    }

    SemaTypeStruct* SemaAnalyzer::instantiateStruct(SemaTypeStruct* tpl, const std::vector<SemaType*>& args, SemaScope* scope)
    {
        (void) scope;
        String key = this->mangleInstance(tpl->getName(), args);
        if (auto* cached = module->findInstance(key))
            return cached;

        auto* inst = module->newType<SemaTypeStruct>(tpl->getName());
        inst->typeArgs = args;
        inst->node = tpl->node;
        inst->origin = tpl;
        inst->methods = tpl->methods;
        module->cacheInstance(key, inst);

        if (tpl->node == nullptr)
            return inst;

        SemaScope* paramScope = module->newScope(SemaScopeKind::STRUCT, module->getRoot());
        for (size_t i = 0; i < tpl->typeParams.size() && i < args.size(); i++)
        {
            auto* psym = this->addTypeSymbol(paramScope, tpl->typeParams[i], args[i], "type");
            (void) psym;
        }

        this->checkTypeArgConstrains(tpl->getName(), tpl->node->genericDefs, args, paramScope);

        for (auto& m : tpl->node->members)
        {
            SemaTypeStruct::Field field;
            field.name = m.name;
            field.type = this->resolveType(m.type, paramScope);
            field.isConst = m.isConst;
            inst->fields.push_back(field);
        }
        for (auto* schemaType : tpl->node->schemas)
        {
            SemaType* s = this->resolveType(schemaType, paramScope);
            if (s != nullptr && s->isSchema())
                inst->schemas.push_back(static_cast<SemaTypeSchema*>(s));
        }

        this->checkStructSatisfies(inst);
        return inst;
    }

    SemaTypeFunc* SemaAnalyzer::instantiateFuncType(SemaTypeFunc* tpl, const std::vector<SemaType*>& args, SemaScope* scope)
    {
        (void) scope;
        std::map<String, SemaType*> binding;
        for (size_t i = 0; i < tpl->typeParams.size() && i < args.size(); i++)
            binding[tpl->typeParams[i]] = args[i];

        for (size_t i = 0; i < tpl->typeParams.size() && i < args.size(); i++)
        {
            SemaType* c = i < tpl->typeParamConstrains.size() ? tpl->typeParamConstrains[i] : nullptr;
            if (c == nullptr)
                continue;
            this->checkConstrain(tpl->getName(), tpl->typeParams[i], args[i], this->substituteType(c, binding));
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

        SemaScope* paramScope = module->newScope(SemaScopeKind::STRUCT, module->getRoot());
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
            case SemaTypeKind::ARRAY:
            case SemaTypeKind::HEAP:
            case SemaTypeKind::REF:
            {
                auto* h = static_cast<SemaTypeHandle*>(t);
                SemaType* elem = this->substituteType(h->element, binding);
                if (elem == h->element)
                    return t;
                return module->newType<SemaTypeHandle>(t->getKind(), t->getName(), elem);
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
                for (auto* c : f->typeParamConstrains)
                    nf->typeParamConstrains.push_back(this->substituteType(c, binding));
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
        if (paramType->isArray() || paramType->isHeap() || paramType->isRef())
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
        return SemaTypeRegistry::equals(paramType, argType);
    }

    bool SemaAnalyzer::hasDefaultValue(SemaType* t)
    {
        if (t == nullptr || t->isError() || t->isVoid())
            return false;
        if (t->isPrimitive())
            return true;
        if (t->isArray())
            return true;
        if (t->isHeap())
            return false;
        if (t->isRef())
            return true;
        if (t->isSchema() || t->isEnum() || t->isFunc() || t->isGenericParam())
            return false;
        if (t->isStruct())
        {
            auto* st = static_cast<SemaTypeStruct*>(t);
            if (st->fields.empty() && st->node != nullptr && st->origin == nullptr)
                return false;
            for (const auto& f : st->fields)
            {
                if (f.value == nullptr)
                    return false;
            }
            return !st->fields.empty() || (st->node != nullptr && st->node->members.empty());
        }
        return false;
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
            func->typeParams.push_back(gd->name);
        }
        this->bindGenericParams(scope, func->typeParams);

        auto* ft = module->newType<SemaTypeFunc>("func");
        ft->typeParams = func->typeParams;
        for (auto* gd : node->genericDefs)
        {
            if (gd == nullptr)
                continue;
            SemaType* c = nullptr;
            if (!gd->constrains.empty())
                c = this->resolveType(gd->constrains[0], scope);
            ft->typeParamConstrains.push_back(c);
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
        }

        func->ret = node->funcRet != nullptr ? this->resolveType(node->funcRet, scope) : registry->typeVoid();
        ft->ret = func->ret;
        func->type = ft;

        return func;
    }

    void SemaAnalyzer::analyzeFuncBody(SemaFunc* func)
    {
        if (func == nullptr || func->node == nullptr)
            return;

        SemaType* savedRet = currentReturnType;
        currentReturnType = func->ret;

        for (AstNodeStmt* stmt : func->node->funcBody)
        {
            SemaStmt* s = this->analyzeStmt(stmt, func->scope);
            if (s != nullptr)
                func->body.push_back(s);
        }

        currentReturnType = savedRet;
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
        module->diagnostics().error(context, "condition must be of type 'Bool', got '%s'.",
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
            SemaType* c = this->resolveType(gd->constrains[0], scope);
            this->checkConstrain(context, gd->name, args[i], c);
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
            module->diagnostics().error(context,
                "Constrains on '%s' must be a schema, got '%s'.",
                paramName.cstr(), SemaTypeRegistry::describe(schema).cstr());
            return;
        }
        if (!arg->isStruct())
        {
            module->diagnostics().error(context,
                "type argument for '%s' must be a closed struct that satisfies '%s', got '%s'.",
                paramName.cstr(), SemaTypeRegistry::describe(schema).cstr(),
                SemaTypeRegistry::describe(arg).cstr());
            return;
        }
        if (!SemaSatisfaction::satisfies(arg, static_cast<SemaTypeSchema*>(schema)))
        {
            module->diagnostics().error(context,
                "struct '%s' does not satisfy schema '%s' (Constrains on '%s').",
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

    SemaTypeSymbol* SemaAnalyzer::addTypeSymbol(SemaScope* scope, const String& name, SemaType* type, const char* noun)
    {
        auto* sym = module->newTypeSymbol();
        sym->name = name;
        sym->type = type;
        if (!scope->addType(sym))
            module->diagnostics().error(name, "%s '%s' is already defined.", noun, name.cstr());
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
            module->diagnostics().error(name, "symbol '%s' is already defined.", name.cstr());
        return sym;
    }

    SemaDecl* SemaAnalyzer::pushToplevel(SemaDeclKind kind)
    {
        auto* d = module->newDecl(kind);
        module->toplevels().push_back(d);
        return d;
    }

    SemaTypeFunc* SemaAnalyzer::makeFuncType(SemaType* ret, const std::vector<SemaType*>& params)
    {
        auto* ft = module->newType<SemaTypeFunc>("func");
        ft->ret = ret != nullptr ? ret : registry->typeVoid();
        ft->params = params;
        return ft;
    }

    SemaType* SemaAnalyzer::builtinMemberType(SemaTypeHandle* handle, const String& key)
    {
        SemaType* elem = handle->element;
        if (handle->isArray())
        {
            if (key == "count")
                return this->makeFuncType(registry->typeI32(), {});
            if (key == "push")
                return this->makeFuncType(registry->typeVoid(), {elem});
            if (key == "pop")
                return this->makeFuncType(elem, {});
            if (key == "insert")
                return this->makeFuncType(registry->typeVoid(), {registry->typeI32(), elem});
            if (key == "remove")
                return this->makeFuncType(registry->typeVoid(), {registry->typeI32()});
            if (key == "clear")
                return this->makeFuncType(registry->typeVoid(), {});
            return nullptr;
        }
        if (handle->isHeap())
        {
            SemaType* refT = module->newType<SemaTypeHandle>(SemaTypeKind::REF, "Ref", elem);
            if (key == "count")
                return this->makeFuncType(registry->typeU64(), {});
            if (key == "at")
                return this->makeFuncType(refT, {registry->typeU64()});
            if (key == "get")
                return this->makeFuncType(elem, {registry->typeU64()});
            if (key == "push")
                return this->makeFuncType(registry->typeVoid(), {elem});
            if (key == "pop")
                return this->makeFuncType(elem, {});
            if (key == "insert")
                return this->makeFuncType(registry->typeVoid(), {registry->typeU64(), elem});
            if (key == "remove")
                return this->makeFuncType(registry->typeBool(), {registry->typeU64()});
            if (key == "removeAll")
            {
                auto* pred = this->makeFuncType(registry->typeBool(), {elem});
                pred->paramVariable.push_back(false);
                return this->makeFuncType(registry->typeVoid(), {pred});
            }
            return nullptr;
        }
        if (handle->isRef())
        {
            if (key == "get")
                return this->makeFuncType(elem, {});
            if (key == "set")
                return this->makeFuncType(registry->typeVoid(), {elem});
            if (key == "valid")
                return this->makeFuncType(registry->typeBool(), {});
            if (key == "reset")
                return this->makeFuncType(registry->typeVoid(), {});
            return nullptr;
        }
        return nullptr;
    }

    SemaType* SemaAnalyzer::stringMemberType(const String& key)
    {
        if (key == "count")
            return this->makeFuncType(registry->typeI32(), {});
        if (key == "at")
            return this->makeFuncType(registry->typeU8(), {registry->typeI32()});
        if (key == "concat")
            return this->makeFuncType(registry->typeString(), {registry->typeString()});
        if (key == "slice")
            return this->makeFuncType(registry->typeString(), {registry->typeI32(), registry->typeI32()});
        if (key == "replace")
            return this->makeFuncType(registry->typeString(), {registry->typeString(), registry->typeString()});
        if (key == "startsWith")
            return this->makeFuncType(registry->typeBool(), {registry->typeString()});
        return nullptr;
    }

    SemaType* SemaAnalyzer::primitiveMemberType(SemaType* type, const String& key)
    {
        if (type != nullptr && type->isInteger())
        {
            if (key == "toF64")
                return this->makeFuncType(registry->typeF64(), {});
            if (key == "toString")
                return this->makeFuncType(registry->typeString(), {});
            if (key == "format")
                return this->makeFuncType(registry->typeString(), {registry->typeI32()});
            if (key == "toI8")
                return this->makeFuncType(registry->typeI8(), {});
            if (key == "toI16")
                return this->makeFuncType(registry->typeI16(), {});
            if (key == "toI32")
                return this->makeFuncType(registry->typeI32(), {});
            if (key == "toI64")
                return this->makeFuncType(registry->typeI64(), {});
            if (key == "toU8")
                return this->makeFuncType(registry->typeU8(), {});
            if (key == "toU16")
                return this->makeFuncType(registry->typeU16(), {});
            if (key == "toU32")
                return this->makeFuncType(registry->typeU32(), {});
            if (key == "toU64")
                return this->makeFuncType(registry->typeU64(), {});
            if (key == "toChar")
                return this->makeFuncType(registry->typeString(), {});
            if (key == "bitsToF32")
                return this->makeFuncType(registry->typeF32(), {});
            if (key == "bitsToF64")
                return this->makeFuncType(registry->typeF64(), {});
            return nullptr;
        }
        if (type != nullptr && type->isFloat())
        {
            if (key == "toBits")
            {
                auto* p = static_cast<SemaTypePrimitive*>(type);
                if (p->prim == SemaPrimitiveKind::PRIM_F32)
                    return this->makeFuncType(registry->typeU32(), {});
                return this->makeFuncType(registry->typeU64(), {});
            }
            return nullptr;
        }
        return nullptr;
    }
}
