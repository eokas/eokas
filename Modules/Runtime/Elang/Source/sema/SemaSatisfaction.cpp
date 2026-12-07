#include "SemaSatisfaction.h"
#include "SemaExpr.h"
#include <map>

namespace eokas
{
    namespace
    {
        SemaTypeStruct* structOrigin(SemaTypeStruct* s)
        {
            if (s == nullptr)
                return nullptr;
            return s->origin != nullptr ? s->origin : s;
        }

        bool equalsSubst(SemaType* from, SemaType* to, const std::map<String, SemaType*>& binding)
        {
            if (from != nullptr && from->isGenericParam())
            {
                auto iter = binding.find(from->getName());
                if (iter != binding.end())
                    from = iter->second;
            }

            if (from == to)
                return true;
            if (from == nullptr || to == nullptr)
                return false;
            if (from->isError() || to->isError())
                return true;
            if (from->getKind() != to->getKind())
                return false;

            switch (from->getKind())
            {
                case SemaTypeKind::PRIMITIVE:
                case SemaTypeKind::ENUM:
                case SemaTypeKind::GENERIC_PARAM:
                    return SemaTypeRegistry::equals(from, to);

                case SemaTypeKind::FUNC:
                {
                    auto* fa = static_cast<SemaTypeFunc*>(from);
                    auto* fb = static_cast<SemaTypeFunc*>(to);
                    if (!equalsSubst(fa->ret, fb->ret, binding))
                        return false;
                    if (fa->params.size() != fb->params.size())
                        return false;
                    if (fa->varg != fb->varg)
                        return false;
                    if (fa->typeParams.size() != fb->typeParams.size())
                        return false;
                    for (size_t i = 0; i < fa->typeParams.size(); i++)
                    {
                        if (fa->typeParams[i] != fb->typeParams[i])
                            return false;
                    }
                    for (size_t i = 0; i < fa->params.size(); i++)
                    {
                        if (!equalsSubst(fa->params[i], fb->params[i], binding))
                            return false;
                    }
                    size_t nvar = fa->paramVariable.size() < fb->paramVariable.size()
                        ? fa->paramVariable.size()
                        : fb->paramVariable.size();
                    for (size_t i = 0; i < nvar; i++)
                    {
                        if (fa->paramVariable[i] != fb->paramVariable[i])
                            return false;
                    }
                    return true;
                }

                case SemaTypeKind::ARRAY:
                case SemaTypeKind::HEAP:
                case SemaTypeKind::REF:
                {
                    auto* ha = static_cast<SemaTypeHandle*>(from);
                    auto* hb = static_cast<SemaTypeHandle*>(to);
                    return equalsSubst(ha->element, hb->element, binding);
                }

                case SemaTypeKind::STRUCT:
                {
                    auto* sa = static_cast<SemaTypeStruct*>(from);
                    auto* sb = static_cast<SemaTypeStruct*>(to);
                    if (sa->getName() != sb->getName())
                        return false;
                    if (sa->typeArgs.size() != sb->typeArgs.size())
                        return false;
                    for (size_t i = 0; i < sa->typeArgs.size(); i++)
                    {
                        if (!equalsSubst(sa->typeArgs[i], sb->typeArgs[i], binding))
                            return false;
                    }
                    return true;
                }

                case SemaTypeKind::SCHEMA:
                {
                    auto* sa = static_cast<SemaTypeSchema*>(from);
                    auto* sb = static_cast<SemaTypeSchema*>(to);
                    if (sa->getName() != sb->getName())
                        return false;
                    if (sa->typeArgs.size() != sb->typeArgs.size())
                        return false;
                    for (size_t i = 0; i < sa->typeArgs.size(); i++)
                    {
                        if (!equalsSubst(sa->typeArgs[i], sb->typeArgs[i], binding))
                            return false;
                    }
                    return true;
                }

                default:
                    return SemaTypeRegistry::equals(from, to);
            }
        }

        bool funcSignatureEquals(SemaTypeFunc* a, SemaTypeFunc* b)
        {
            return equalsSubst(a, b, {});
        }

        bool schemaOrBaseNamed(const SemaTypeSchema* s, const String& schemaName)
        {
            if (s == nullptr)
                return false;
            if (s->getName() == schemaName)
                return true;
            for (auto* base : s->bases)
            {
                if (schemaOrBaseNamed(base, schemaName))
                    return true;
            }
            return false;
        }

        bool structListsSchema(const SemaTypeStruct* st, const String& schemaName)
        {
            if (st == nullptr)
                return false;
            for (auto* s : st->schemas)
            {
                if (schemaOrBaseNamed(s, schemaName))
                    return true;
            }
            return false;
        }

        bool schemaSatisfies(SemaTypeSchema* child, SemaTypeSchema* base)
        {
            if (child == nullptr || base == nullptr)
                return false;
            for (const auto& bm : base->effective)
            {
                const SemaTypeSchema::Method* cm = SemaSatisfaction::findEffective(child, bm.name);
                if (cm == nullptr || cm->type == nullptr || bm.type == nullptr)
                    return false;
                if (!funcSignatureEquals(cm->type, bm.type))
                    return false;
            }
            return true;
        }

        bool isKernelOperatorSchema(SemaTypeSchema* schema)
        {
            if (schema == nullptr)
                return false;
            if (schema->isKernel)
                return true;
            return schema->origin != nullptr && schema->origin->isKernel;
        }

        bool structSatisfies(SemaTypeStruct* st, SemaTypeSchema* schema)
        {
            if (st == nullptr || schema == nullptr)
                return false;

            // Kernel operator schemas: Satisfies is the colon-clause listing
            // (spec: builtin Satisfies unspecified). Do not require method-set
            // matching against the uninstantiated Add<T> template.
            if (isKernelOperatorSchema(schema) || schema->node == nullptr)
                return structListsSchema(st, schema->getName());

            SemaTypeStruct* tpl = structOrigin(st);
            std::map<String, SemaType*> binding;
            if (tpl != nullptr && !st->typeArgs.empty() && tpl->typeParams.size() == st->typeArgs.size())
            {
                for (size_t i = 0; i < tpl->typeParams.size(); i++)
                    binding[tpl->typeParams[i]] = st->typeArgs[i];
            }

            auto findMethod = [&](const String& name) -> SemaFunc*
            {
                SemaTypeStruct* owner = tpl != nullptr ? tpl : st;
                for (auto* m : owner->methods)
                {
                    if (m != nullptr && m->name == name)
                        return m;
                }
                for (auto* m : st->methods)
                {
                    if (m != nullptr && m->name == name)
                        return m;
                }
                return nullptr;
            };

            for (const auto& em : schema->effective)
            {
                SemaFunc* method = findMethod(em.name);
                if (method == nullptr || method->type == nullptr)
                    return false;
                if (em.type == nullptr)
                    return false;
                if (!equalsSubst(method->type, em.type, binding))
                    return false;
            }
            return true;
        }

        bool builtinSatisfies(SemaType* type, SemaTypeSchema* schema)
        {
            if (type == nullptr || schema == nullptr)
                return false;
            // User schemas: payload is a struct; primitives never Satisfies them.
            if (!isKernelOperatorSchema(schema))
                return false;

            const String& name = schema->getName();
            if (name == "Add" || name == "Sub" || name == "Mul" || name == "Div" || name == "Neg")
                return type->isNumeric();
            if (name == "Mod" || name == "BitOp")
                return type->isInteger();
            if (name == "Equals")
                return type->isNumeric() || type->isBool() || type->isString();
            if (name == "Compare")
                return type->isNumeric() || type->isString();
            if (name == "Predicate")
                return type->isBool();
            if (name == "IndexOp" || name == "Enumerable")
                return type->isArray();
            return false;
        }
    }

    const SemaTypeSchema::Method* SemaSatisfaction::findEffective(SemaTypeSchema* s, const String& name)
    {
        if (s == nullptr)
            return nullptr;
        for (const auto& m : s->effective)
        {
            if (m.name == name)
                return &m;
        }
        return nullptr;
    }

    bool SemaSatisfaction::satisfies(SemaType* type, SemaTypeSchema* schema)
    {
        if (type == nullptr || schema == nullptr)
            return false;
        if (type->isSchema())
            return schemaSatisfies(static_cast<SemaTypeSchema*>(type), schema);
        if (type->isStruct())
            return structSatisfies(static_cast<SemaTypeStruct*>(type), schema);
        return builtinSatisfies(type, schema);
    }
}
