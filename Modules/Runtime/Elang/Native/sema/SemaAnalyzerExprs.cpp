#include "SemaAnalyzer.h"
#include "SemaSatisfaction.h"
#include "SemaTypeBuiltin.h"

namespace eokas
{
    /*
    ============================================================================
    ==== expression dispatch
    ============================================================================
    */
    SemaExpr* SemaAnalyzer::analyzeExpr(AstNodeExpr* node, SemaScope* scope)
    {
        if (node == nullptr)
            return this->errorExpr();

        switch (node->category)
        {
            case AstCategory::EXPR_TRINARY:
                return this->analyzeTrinary(static_cast<AstNodeExprTrinary*>(node), scope);
            case AstCategory::EXPR_BINARY:
                return this->analyzeBinary(static_cast<AstNodeExprBinary*>(node), scope);
            case AstCategory::EXPR_UNARY:
                return this->analyzeUnary(static_cast<AstNodeExprUnary*>(node), scope);
            case AstCategory::LITERAL_INT:
            {
                auto* lit = module->newExpr<SemaExprLiteralInt>();
        attachSourceMap(lit, node);
                lit->value = static_cast<AstNodeLiteralInt*>(node)->value;
                lit->type = registry->typeI32();
                return lit;
            }
            case AstCategory::LITERAL_FLOAT:
            {
                auto* lit = module->newExpr<SemaExprLiteralFloat>();
        attachSourceMap(lit, node);
                auto* n = static_cast<AstNodeLiteralFloat*>(node);
                lit->value = n->value;
                lit->type = n->isF32 ? registry->typeF32() : registry->typeF64();
                return lit;
            }
            case AstCategory::LITERAL_BOOL:
            {
                auto* lit = module->newExpr<SemaExprLiteralBool>();
        attachSourceMap(lit, node);
                lit->value = static_cast<AstNodeLiteralBool*>(node)->value;
                lit->type = registry->typeBool();
                return lit;
            }
            case AstCategory::LITERAL_CHAR:
            {
                auto* lit = module->newExpr<SemaExprLiteralChar>();
        attachSourceMap(lit, node);
                lit->value = static_cast<AstNodeLiteralChar*>(node)->value;
                lit->type = registry->typeChar();
                return lit;
            }
            case AstCategory::LITERAL_STRING:
            {
                auto* lit = module->newExpr<SemaExprLiteralString>();
        attachSourceMap(lit, node);
                lit->value = static_cast<AstNodeLiteralString*>(node)->value;
                lit->type = registry->typeString();
                return lit;
            }
            case AstCategory::SYMBOL_REF:
                return this->analyzeSymbolRef(static_cast<AstNodeSymbolRef*>(node), scope);
            case AstCategory::FUNC_REF:
                return this->analyzeFuncRef(static_cast<AstNodeFuncRef*>(node), scope);
            case AstCategory::FUNC_DEF:
                return this->analyzeFuncDef(static_cast<AstNodeFuncDef*>(node), scope);
            case AstCategory::ARRAY_VALUE:
                return this->analyzeArrayValue(static_cast<AstNodeArrayValue*>(node), scope);
            case AstCategory::ARRAY_REF:
                return this->analyzeArrayRef(static_cast<AstNodeArrayRef*>(node), scope);
            case AstCategory::OBJECT_VALUE:
                return this->analyzeObjectValue(static_cast<AstNodeObjectValue*>(node), scope);
            case AstCategory::OBJECT_REF:
                return this->analyzeObjectRef(static_cast<AstNodeObjectRef*>(node), scope);
            case AstCategory::MAKE_EXPR:
                return this->analyzeMakeExpr(static_cast<AstNodeMakeExpr*>(node), scope);
            default:
                module->diagnostics().errorAt(node, "unsupported expression (category=%d).", (int) node->category);
                return this->errorExpr();
        }
    }

    SemaExpr* SemaAnalyzer::analyzeTrinary(AstNodeExprTrinary* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprTrinary>();
        attachSourceMap(out, node);
        out->cond = this->analyzeExpr(node->cond, scope);
        out->branchTrue = this->analyzeExpr(node->branchTrue, scope);
        out->branchFalse = this->analyzeExpr(node->branchFalse, scope);
        this->expectBool(out->cond, "?:");

        if (SemaTypeRegistry::equals(out->branchTrue->type, out->branchFalse->type))
            out->type = out->branchTrue->type;
        else if (out->branchTrue->type->isError() || out->branchFalse->type->isError())
            out->type = registry->typeError();
        else
        {
            module->diagnostics().errorAt(node, "ternary branches have mismatched types '%s' and '%s'.",
                SemaTypeRegistry::describe(out->branchTrue->type).cstr(),
                SemaTypeRegistry::describe(out->branchFalse->type).cstr());
            out->type = registry->typeError();
        }
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeBinary(AstNodeExprBinary* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprBinary>();
        attachSourceMap(out, node);
        out->op = node->op;
        out->left = this->analyzeExpr(node->left, scope);
        out->right = this->analyzeExpr(node->right, scope);
        out->type = this->checkBinaryOp(node, out);
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeUnary(AstNodeExprUnary* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprUnary>();
        attachSourceMap(out, node);
        out->op = node->op;
        out->operand = this->analyzeExpr(node->right, scope);
        out->type = this->checkUnaryOp(node, out);
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeSymbolRef(AstNodeSymbolRef* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprSymbolRef>();
        attachSourceMap(out, node);
        out->name = node->name;

        SemaValueSymbol* sym = scope->getValue(node->name);
        if (sym == nullptr)
        {
            module->diagnostics().errorAt(node, "use of undeclared identifier '%s'.", node->name.cstr());
            out->type = registry->typeError();
        }
        else
        {
            out->symbol = sym;
            out->type = sym->type != nullptr ? sym->type : registry->typeError();
        }
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeFuncRef(AstNodeFuncRef* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprFuncRef>();
        attachSourceMap(out, node);
        out->callee = this->analyzeExpr(node->func, scope);
        for (auto* t : node->typeArgs)
            out->typeArgs.push_back(this->resolveType(t, scope));
        for (auto* a : node->funcArgs)
            out->args.push_back(this->analyzeExpr(a, scope));

        SemaType* calleeType = out->callee->type;
        if (calleeType == nullptr || !calleeType->isFunc())
        {
            if (calleeType == nullptr || !calleeType->isError())
                module->diagnostics().errorAt(node, "called expression is not a function.");
            out->type = registry->typeError();
            return out;
        }

        auto* ft = static_cast<SemaTypeFunc*>(calleeType);

        if (ft->typeParams.empty())
        {
            if (!out->typeArgs.empty())
            {
                module->diagnostics().errorAt(node,
                    "non-generic function does not take type arguments.");
                out->type = registry->typeError();
                return out;
            }
        }
        else if (!out->typeArgs.empty() && out->typeArgs.size() != ft->typeParams.size())
        {
            module->diagnostics().errorAt(node,
                "expected %d type arguments, got %d.",
                (int) ft->typeParams.size(), (int) out->typeArgs.size());
            out->type = registry->typeError();
            return out;
        }

        std::map<String, SemaType*> binding;
        if (!ft->typeParams.empty())
        {
            if (!out->typeArgs.empty())
            {
                for (size_t i = 0; i < ft->typeParams.size(); i++)
                    binding[ft->typeParams[i]] = out->typeArgs[i];
            }
            else
            {
                for (size_t i = 0; i < ft->params.size() && i < out->args.size(); i++)
                {
                    if (out->args[i] != nullptr)
                        this->inferGenericBinding(ft->params[i], out->args[i]->type, binding);
                }
            }

            for (const auto& tp : ft->typeParams)
            {
                if (binding.find(tp) == binding.end())
                {
                    module->diagnostics().errorAt(node,
                        "cannot infer type argument for '%s'.", tp.cstr());
                    out->type = registry->typeError();
                    return out;
                }
            }

            for (size_t i = 0; i < ft->typeParams.size(); i++)
            {
                auto it = binding.find(ft->typeParams[i]);
                if (it == binding.end())
                    continue;
                if (i >= ft->typeParamConstrains.size())
                    continue;
                for (auto* constrain : ft->typeParamConstrains[i])
                {
                    if (constrain == nullptr)
                        continue;
                    SemaType* subst = this->substituteType(constrain, binding);
                    this->checkConstrain("call", ft->typeParams[i], it->second, subst);
                }
            }
        }

        if (!binding.empty() && node->typeArgs.empty())
        {
            for (const auto& tp : ft->typeParams)
            {
                auto it = binding.find(tp);
                if (it != binding.end())
                    out->typeArgs.push_back(it->second);
            }
        }

        if (!ft->varg && out->args.size() != ft->params.size())
            module->diagnostics().errorAt(node, "expected %d arguments, got %d.",
                (int) ft->params.size(), (int) out->args.size());

        bool compareCall = false;
        SemaType* compareRecv = nullptr;
        if (out->callee != nullptr && out->callee->kind == SemaExprKind::OBJECT_REF)
        {
            auto* oref = static_cast<SemaExprObjectRef*>(out->callee);
            if ((oref->key == "equals" || oref->key == "compare") && oref->obj != nullptr)
            {
                compareCall = true;
                compareRecv = oref->obj->type;
            }
        }

        for (size_t i = 0; i < ft->params.size() && i < out->args.size(); i++)
        {
            SemaType* expected = binding.empty() ? ft->params[i] : this->substituteType(ft->params[i], binding);
            out->resolvedParams.push_back(expected);
            bool argOk = false;
            if (compareCall && i == 0 && compareRecv != nullptr && out->args[i] != nullptr)
            {
                argOk = SemaTypeRegistry::equals(out->args[i]->type, compareRecv)
                    || (this->isIntLiteral(out->args[i]) && compareRecv->isInteger())
                    || (this->isFloatLiteral(out->args[i]) && compareRecv->isFloat());
            }
            else
            {
                argOk = expected == nullptr || expected->isGenericParam()
                    || this->couldConvertTo(out->args[i], expected);
            }
            if (!argOk)
                module->diagnostics().errorAt(node, "argument %d has type '%s' but '%s' was expected.",
                    (int) i + 1,
                    SemaTypeRegistry::describe(out->args[i]->type).cstr(),
                    SemaTypeRegistry::describe(expected).cstr());
        }

        out->type = binding.empty() ? ft->ret : this->substituteType(ft->ret, binding);
        if (out->type == nullptr)
            out->type = registry->typeError();
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeFuncDef(AstNodeFuncDef* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprFuncDef>();
        attachSourceMap(out, node);
        SemaFunc* func = this->analyzeFuncSignature(node, node->name, scope);
        this->analyzeFuncBody(func);
        out->func = func;
        out->type = func->type;
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeArrayRef(AstNodeArrayRef* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprArrayRef>();
        attachSourceMap(out, node);
        out->obj = this->analyzeExpr(node->obj, scope);
        out->key = this->analyzeExpr(node->key, scope);
        module->diagnostics().errorAt(node, "subscript operator is not supported; use Ref.at for sequences.");
        out->type = registry->typeError();
        (void)node;
        (void)scope;
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeArrayValue(AstNodeArrayValue* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprArrayValue>();
        attachSourceMap(out, node);
        if (node->type != nullptr)
            this->resolveType(node->type, scope);
        module->diagnostics().errorAt(node, "array value syntax is removed; use make Type { } or make Type[count] { } with Ref<T>.");
        out->type = registry->typeError();

        for (auto* e : node->elements)
            out->elements.push_back(this->analyzeExpr(e, scope));
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeObjectValue(AstNodeObjectValue* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprObjectValue>();
        attachSourceMap(out, node);

        SemaType* type = node->type != nullptr ? this->resolveType(node->type, scope) : nullptr;
        if (type != nullptr && type->isSchema())
        {
            module->diagnostics().errorAt(node,
                "cannot construct schema '%s' as a class value; assign a satisfying class instead.",
                SemaTypeRegistry::describe(type).cstr());
            out->type = type;
            return out;
        }

        if (type == nullptr || (!type->isStruct() && !type->isClass()))
        {
            if (type == nullptr)
                module->diagnostics().errorAt(node, "object literal requires a struct or class type.");
            else if (!type->isError())
                module->diagnostics().errorAt(node, "type '%s' is not a struct or class.",
                    SemaTypeRegistry::describe(type).cstr());
            out->type = type != nullptr ? type : registry->typeError();
            return out;
        }

        out->type = type;
        const String typeKind = type->isStruct() ? "struct" : "class";

        auto checkMembers = [&](auto* st)
        {
            for (auto& f : st->fields)
            {
                auto iter = node->members.find(f.name);
                if (iter == node->members.end())
                    continue;
                SemaExpr* value = this->analyzeExpr(iter->second, scope);
                if (f.type != nullptr && !this->couldConvertTo(value, f.type))
                    module->diagnostics().errorAt(node, "field '%s' expects type '%s' but got '%s'.",
                        f.name.cstr(),
                        SemaTypeRegistry::describe(f.type).cstr(),
                        SemaTypeRegistry::describe(value->type).cstr());
                out->members.emplace_back(f.name, value);
            }
            for (auto& m : node->members)
            {
                if (st->getField(m.first) == nullptr)
                    module->diagnostics().errorAt(node, "%s '%s' has no field '%s'.",
                        typeKind.cstr(), st->getName().cstr(), m.first.cstr());
            }
        };

        if (type->isStruct())
            checkMembers(static_cast<SemaTypeStruct*>(type));
        else
            checkMembers(static_cast<SemaTypeClass*>(type));

        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeObjectRef(AstNodeObjectRef* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprObjectRef>();
        attachSourceMap(out, node);
        out->key = node->key;

        if (node->obj != nullptr && node->obj->category == AstCategory::SYMBOL_REF)
        {
            auto* sref = static_cast<AstNodeSymbolRef*>(node->obj);

            auto aliasIt = module->importAliases.find(sref->name);
            if (aliasIt != module->importAliases.end())
            {
                SemaModule* dep = program->getModule(aliasIt->second);
                if (dep == nullptr)
                {
                    module->diagnostics().errorAt(node,
                        "import alias '%s' refers to module '%s' which is not available.",
                        sref->name.cstr(), aliasIt->second.cstr());
                    out->type = registry->typeError();
                    return out;
                }

                auto vIt = dep->exportedValues.find(node->key);
                if (vIt != dep->exportedValues.end())
                {
                    out->obj = module->newExpr<SemaExprSymbolRef>();
                    auto* symRef = static_cast<SemaExprSymbolRef*>(out->obj);
                    symRef->name = node->key;
                    symRef->symbol = vIt->second;
                    symRef->type = vIt->second->type != nullptr ? vIt->second->type : registry->typeError();
                    out->type = symRef->type;
                    return out;
                }

                auto tIt = dep->exportedTypes.find(node->key);
                if (tIt != dep->exportedTypes.end())
                {
                    out->obj = module->newExpr<SemaExprSymbolRef>();
                    auto* symRef = static_cast<SemaExprSymbolRef*>(out->obj);
                    symRef->name = node->key;
                    symRef->type = tIt->second->type;
                    out->type = tIt->second->type;
                    return out;
                }

                module->diagnostics().errorAt(node,
                    "module '%s' has no exported symbol '%s'.",
                    aliasIt->second.cstr(), node->key.cstr());
                out->type = registry->typeError();
                return out;
            }

            if (module->defaultImportSegments.find(sref->name) != module->defaultImportSegments.end())
            {
                module->diagnostics().errorAt(node,
                    "default import must not use '%s.' qualifier; use unprefixed access or import Alias = ...",
                    sref->name.cstr());
                out->type = registry->typeError();
                return out;
            }

            if (scope->getValue(sref->name) == nullptr)
            {
                SemaTypeSymbol* tsym = scope->getType(sref->name);
                if (tsym != nullptr && tsym->type != nullptr && tsym->type->isEnum())
                {
                    auto* en = static_cast<SemaTypeEnum*>(tsym->type);
                    if (!en->hasMember(node->key))
                        module->diagnostics().errorAt(node, "enum '%s' has no member '%s'.",
                            sref->name.cstr(), node->key.cstr());
                    auto* objRef = module->newExpr<SemaExprSymbolRef>();
                    objRef->name = sref->name;
                    objRef->type = en;
                    out->obj = objRef;
                    out->type = en;
                    return out;
                }
            }
        }

        out->obj = this->analyzeExpr(node->obj, scope);
        SemaType* objType = out->obj->type;

        if (objType->isSchema())
        {
            auto* sc = static_cast<SemaTypeSchema*>(objType);
            const SemaTypeSchema::Method* method = SemaSatisfaction::findEffective(sc, node->key);
            if (method != nullptr && method->type != nullptr)
                out->type = method->type;
            else
            {
                module->diagnostics().errorAt(node,
                    "schema '%s' has no method '%s' (fields are not visible through a schema type).",
                    SemaTypeRegistry::describe(sc).cstr(), node->key.cstr());
                out->type = registry->typeError();
            }
        }
        else if (objType->isStruct())
        {
            auto* st = static_cast<SemaTypeStruct*>(objType);
            const auto* field = st->getField(node->key);
            if (field != nullptr)
                out->type = field->type;
            else
            {
                module->diagnostics().errorAt(node, "struct '%s' has no field '%s'.",
                    st->getName().cstr(), node->key.cstr());
                out->type = registry->typeError();
            }
        }
        else if (objType->isClass())
        {
            auto* st = static_cast<SemaTypeClass*>(objType);
            const auto* field = st->getField(node->key);
            if (field != nullptr)
            {
                out->type = field->type;
            }
            else
            {
                SemaFunc* method = nullptr;
                for (auto* m : st->methods)
                {
                    if (m != nullptr && m->name == node->key)
                    {
                        method = m;
                        break;
                    }
                }
                if (method != nullptr)
                    out->type = method->type;
                else
                {
                    module->diagnostics().errorAt(node, "class '%s' has no member '%s'.",
                        st->getName().cstr(), node->key.cstr());
                    out->type = registry->typeError();
                }
            }
        }
        else if (objType->isGenericParam())
        {
            auto* gp = static_cast<SemaTypeGenericParam*>(objType);
            if (!gp->constrains.empty())
            {
                const SemaTypeSchema::Method* method = nullptr;
                bool conflict = false;
                for (auto* schema : gp->constrains)
                {
                    const SemaTypeSchema::Method* found =
                        SemaSatisfaction::findEffective(schema, node->key);
                    if (found == nullptr)
                        continue;
                    if (method != nullptr && method->type != found->type
                        && !SemaTypeRegistry::equals(method->type, found->type))
                    {
                        module->diagnostics().errorAt(node,
                            "constrained type parameter has conflicting method '%s'.",
                            node->key.cstr());
                        out->type = registry->typeError();
                        conflict = true;
                        break;
                    }
                    method = found;
                }
                if (!conflict)
                {
                    if (method != nullptr && method->type != nullptr)
                        out->type = method->type;
                    else
                    {
                        module->diagnostics().errorAt(node,
                            "constrained type parameter has no method '%s'.",
                            node->key.cstr());
                        out->type = registry->typeError();
                    }
                }
            }
            else
            {
                module->diagnostics().errorAt(node,
                    "type '%s' has no member '%s'.",
                    SemaTypeRegistry::describe(objType).cstr(), node->key.cstr());
                out->type = registry->typeError();
            }
        }
        else
        {
            SemaTypeOpsContext ctx = this->opsContext();
            SemaType* api = objType->lookupMember(node->key, ctx);
            if (api != nullptr)
                out->type = api;
            else if (!objType->isError())
            {
                module->diagnostics().errorAt(node, "type '%s' has no member '%s'.",
                    SemaTypeRegistry::describe(objType).cstr(), node->key.cstr());
                out->type = registry->typeError();
            }
            else
            {
                out->type = registry->typeError();
            }
        }
        return out;
    }

    /*
    ============================================================================
    ==== operator typing
    ============================================================================
    */
    SemaType* SemaAnalyzer::checkBinaryOp(AstNodeExprBinary* ast, SemaExprBinary* out)
    {
        SemaExpr* l = out->left;
        SemaExpr* r = out->right;
        AstBinaryOper op = out->op;

        if (l->type == nullptr || r->type == nullptr || l->type->isError() || r->type->isError())
            return registry->typeError();

        if (l->type->isClass())
        {
            auto* st = static_cast<SemaTypeClass*>(l->type);
            String schema = SemaBuiltins::binaryOpSchema(op);
            SemaTypeSchema* sc = schema.isEmpty() ? nullptr : builtins->getSchema(schema);
            if (sc != nullptr && SemaSatisfaction::satisfies(l->type, sc))
            {
                out->dispatch = SemaOperDispatch::SCHEMA_METHOD;
                out->schemaMethod = SemaBuiltins::binaryOpMethod(op);
                switch (op)
                {
                    case AstBinaryOper::EQ:
                    case AstBinaryOper::NE:
                    case AstBinaryOper::LT:
                    case AstBinaryOper::GT:
                    case AstBinaryOper::LE:
                    case AstBinaryOper::GE:
                        return registry->typeBool();
                    default:
                        return l->type;
                }
            }
            module->diagnostics().errorAt(ast, "type '%s' does not support this operator (missing schema '%s').",
                st->getName().cstr(), schema.cstr());
            return registry->typeError();
        }

        SemaTypeOpsContext ctx = this->opsContext();
        SemaType* t = l->type->checkBinary(op, l, r, out, ctx);
        if (t == nullptr)
        {
            module->diagnostics().errorAt(ast, "type '%s' does not support this operator.",
                SemaTypeRegistry::describe(l->type).cstr());
            return registry->typeError();
        }
        return t;
    }

    SemaType* SemaAnalyzer::checkUnaryOp(AstNodeExprUnary* ast, SemaExprUnary* out)
    {
        SemaExpr* v = out->operand;
        AstUnaryOper op = out->op;

        if (v->type == nullptr || v->type->isError())
            return registry->typeError();

        if (v->type->isClass())
        {
            auto* st = static_cast<SemaTypeClass*>(v->type);
            String schema = SemaBuiltins::unaryOpSchema(op);
            SemaTypeSchema* sc = schema.isEmpty() ? nullptr : builtins->getSchema(schema);
            if (sc != nullptr && SemaSatisfaction::satisfies(v->type, sc))
            {
                out->dispatch = SemaOperDispatch::SCHEMA_METHOD;
                out->schemaMethod = SemaBuiltins::unaryOpMethod(op);
                return v->type;
            }
            module->diagnostics().errorAt(ast, "type '%s' does not support this unary operator.", st->getName().cstr());
            return registry->typeError();
        }

        SemaTypeOpsContext ctx = this->opsContext();
        SemaType* t = v->type->checkUnary(op, v, out, ctx);
        if (t == nullptr)
        {
            module->diagnostics().errorAt(ast, "type '%s' does not support this unary operator.",
                SemaTypeRegistry::describe(v->type).cstr());
            return registry->typeError();
        }
        return t;
    }

    SemaExpr* SemaAnalyzer::analyzeMakeExpr(AstNodeMakeExpr* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprMake>();
        attachSourceMap(out, node);
        SemaType* elem = node->elementType != nullptr
            ? this->resolveType(node->elementType, scope) : nullptr;
        if (elem == nullptr || elem->isError())
        {
            out->type = registry->typeError();
            return out;
        }
        out->elementType = elem;

        if (node->count != nullptr)
            out->count = this->analyzeExpr(node->count, scope);
        else
        {
            auto* one = module->newExpr<SemaExprLiteralInt>();
            one->value = 1;
            one->type = registry->typeI32();
            out->count = one;
        }
        SemaType* u64 = registry->typeU64();
        if (out->count->type == nullptr || out->count->type->isError())
        {
            out->type = registry->typeError();
            return out;
        }
        bool makeOk = true;

        if (!this->couldConvertTo(out->count, u64))
        {
            module->diagnostics().errorAt(node, "make region length must be compatible with U64.");
            makeOk = false;
        }

        for (auto* e : node->inits)
            out->inits.push_back(this->analyzeExpr(e, scope));

        for (auto* init : out->inits)
        {
            if (init == nullptr || init->type == nullptr || init->type->isError())
                continue;
            if (!this->couldConvertTo(init, elem))
            {
                module->diagnostics().errorAt(node,
                    "make init-list element is not compatible with '%s'.",
                    SemaTypeRegistry::describe(elem).cstr());
                makeOk = false;
            }
        }

        bool needDefault = true;
        i64_t countConst = 0;
        bool hasCountConst = false;
        if (out->count->kind == SemaExprKind::LITERAL_INT)
        {
            countConst = static_cast<SemaExprLiteralInt*>(out->count)->value;
            hasCountConst = true;
        }
        else if (out->count->kind == SemaExprKind::UNARY)
        {
            auto* unary = static_cast<SemaExprUnary*>(out->count);
            if (unary->op == AstUnaryOper::NEG
                && unary->operand != nullptr
                && unary->operand->kind == SemaExprKind::LITERAL_INT)
            {
                countConst = -static_cast<SemaExprLiteralInt*>(unary->operand)->value;
                hasCountConst = true;
            }
        }

        if (hasCountConst)
        {
            if (countConst < 0)
            {
                module->diagnostics().errorAt(node, "make region length must not be negative.");
                makeOk = false;
            }
            const u64_t count = static_cast<u64_t>(countConst);
            if (out->inits.size() > static_cast<size_t>(count))
            {
                module->diagnostics().errorAt(node,
                    "make init-list has more elements than the region length.");
                makeOk = false;
            }
            needDefault = out->inits.size() < static_cast<size_t>(count);
        }

        if (needDefault && !this->hasDefaultValue(elem))
        {
            module->diagnostics().errorAt(node,
                "make %s[...] requires a type with a default value when the init-list does not cover every element.",
                SemaTypeRegistry::describe(elem).cstr());
            makeOk = false;
        }

        if (!makeOk)
        {
            out->type = registry->typeError();
            return out;
        }

        out->type = module->newType<SemaTypeRef>(elem);
        return out;
    }
}
