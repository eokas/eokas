#include "SemaAnalyzer.h"
#include "SemaSatisfaction.h"

namespace eokas
{
    namespace
    {
        SemaType* numericCombineLiterals(SemaTypeRegistry* reg,
                                              SemaExpr* l, SemaExpr* r,
                                              SemaType* lt, SemaType* rt,
                                              bool ll, bool rl)
        {
            if (ll && rl)
            {
                bool anyFloat = (l->kind == SemaExprKind::LITERAL_FLOAT) || (r->kind == SemaExprKind::LITERAL_FLOAT);
                return anyFloat ? (SemaType*) reg->typeF64() : (SemaType*) reg->typeI32();
            }
            if (ll && !rl)
                return rt;
            if (!ll && rl)
                return lt;
            return nullptr;
        }

        SemaType* numericCombineWiden(SemaTypeRegistry* reg,
                                             SemaExpr* l, SemaExpr* r)
        {
            SemaType* lt = l->type;
            SemaType* rt = r->type;
            bool ll = (l->kind == SemaExprKind::LITERAL_INT) || (l->kind == SemaExprKind::LITERAL_FLOAT);
            bool rl = (r->kind == SemaExprKind::LITERAL_INT) || (r->kind == SemaExprKind::LITERAL_FLOAT);

            if (lt == nullptr || rt == nullptr)
                return nullptr;
            if (!lt->isNumeric() || !rt->isNumeric())
                return nullptr;

            if (ll || rl)
            {
                SemaType* lit = numericCombineLiterals(reg, l, r, lt, rt, ll, rl);
                if (lit != nullptr)
                    return lit;
            }
            return SemaTypeRegistry::commonNumericType(lt, rt);
        }

        SemaType* numericCombineExactInteger(SemaTypeRegistry* reg,
                                                    SemaExpr* l, SemaExpr* r)
        {
            SemaType* lt = l->type;
            SemaType* rt = r->type;
            bool ll = l->kind == SemaExprKind::LITERAL_INT;
            bool rl = r->kind == SemaExprKind::LITERAL_INT;

            if (lt == nullptr || rt == nullptr)
                return nullptr;
            if (!lt->isInteger() || !rt->isInteger())
                return nullptr;

            if (ll && rl)
                return (SemaType*) reg->typeI32();
            if (ll && !rl)
                return rt;
            if (!ll && rl)
                return lt;
            return SemaTypeRegistry::equals(lt, rt) ? lt : nullptr;
        }
    }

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
                lit->value = static_cast<AstNodeLiteralInt*>(node)->value;
                lit->type = registry->typeI32();
                return lit;
            }
            case AstCategory::LITERAL_FLOAT:
            {
                auto* lit = module->newExpr<SemaExprLiteralFloat>();
                auto* n = static_cast<AstNodeLiteralFloat*>(node);
                lit->value = n->value;
                lit->type = n->isF32 ? registry->typeF32() : registry->typeF64();
                return lit;
            }
            case AstCategory::LITERAL_BOOL:
            {
                auto* lit = module->newExpr<SemaExprLiteralBool>();
                lit->value = static_cast<AstNodeLiteralBool*>(node)->value;
                lit->type = registry->typeBool();
                return lit;
            }
            case AstCategory::LITERAL_STRING:
            {
                auto* lit = module->newExpr<SemaExprLiteralString>();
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
            default:
                module->diagnostics().error("expr", "unsupported expression (category=%d).", (int) node->category);
                return this->errorExpr();
        }
    }

    SemaExpr* SemaAnalyzer::analyzeTrinary(AstNodeExprTrinary* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprTrinary>();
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
            module->diagnostics().error("?:", "ternary branches have mismatched types '%s' and '%s'.",
                SemaTypeRegistry::describe(out->branchTrue->type).cstr(),
                SemaTypeRegistry::describe(out->branchFalse->type).cstr());
            out->type = registry->typeError();
        }
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeBinary(AstNodeExprBinary* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprBinary>();
        out->op = node->op;
        out->left = this->analyzeExpr(node->left, scope);
        out->right = this->analyzeExpr(node->right, scope);
        out->type = this->checkBinaryOp(node, out);
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeUnary(AstNodeExprUnary* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprUnary>();
        out->op = node->op;
        out->operand = this->analyzeExpr(node->right, scope);
        out->type = this->checkUnaryOp(node, out);
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeSymbolRef(AstNodeSymbolRef* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprSymbolRef>();
        out->name = node->name;

        SemaValueSymbol* sym = scope->getValue(node->name);
        if (sym == nullptr)
        {
            module->diagnostics().error(node->name, "use of undeclared identifier '%s'.", node->name.cstr());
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
        out->callee = this->analyzeExpr(node->func, scope);
        for (auto* t : node->typeArgs)
            out->typeArgs.push_back(this->resolveType(t, scope));
        for (auto* a : node->funcArgs)
            out->args.push_back(this->analyzeExpr(a, scope));

        SemaType* calleeType = out->callee->type;
        if (calleeType == nullptr || !calleeType->isFunc())
        {
            if (calleeType == nullptr || !calleeType->isError())
                module->diagnostics().error("call", "called expression is not a function.");
            out->type = registry->typeError();
            return out;
        }

        auto* ft = static_cast<SemaTypeFunc*>(calleeType);

        std::map<String, SemaType*> binding;
        if (!ft->typeParams.empty())
        {
            if (!out->typeArgs.empty())
            {
                for (size_t i = 0; i < ft->typeParams.size() && i < out->typeArgs.size(); i++)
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
                    module->diagnostics().error("call",
                        "cannot infer type argument for '%s'.", tp.cstr());
                    out->type = registry->typeError();
                    return out;
                }
            }

            if (out->callee->kind == SemaExprKind::SYMBOL_REF)
            {
                auto* sr = static_cast<SemaExprSymbolRef*>(out->callee);
                if (sr->symbol != nullptr && sr->symbol->func != nullptr
                    && sr->symbol->func->isIntrinsic && sr->name == "make")
                {
                    auto it = binding.find("T");
                    if (it != binding.end() && !this->hasDefaultValue(it->second))
                    {
                        module->diagnostics().error("call",
                            "make<%s> requires a type with a default value.",
                            SemaTypeRegistry::describe(it->second).cstr());
                        out->type = registry->typeError();
                        return out;
                    }
                }
            }

            for (size_t i = 0; i < ft->typeParams.size(); i++)
            {
                auto it = binding.find(ft->typeParams[i]);
                if (it == binding.end())
                    continue;
                SemaType* constrain = i < ft->typeParamConstrains.size() ? ft->typeParamConstrains[i] : nullptr;
                if (constrain == nullptr)
                    continue;
                SemaType* subst = this->substituteType(constrain, binding);
                this->checkConstrain("call", ft->typeParams[i], it->second, subst);
            }
        }

        if (!ft->varg && out->args.size() != ft->params.size())
            module->diagnostics().error("call", "expected %d arguments, got %d.",
                (int) ft->params.size(), (int) out->args.size());

        for (size_t i = 0; i < ft->params.size() && i < out->args.size(); i++)
        {
            SemaType* expected = binding.empty() ? ft->params[i] : this->substituteType(ft->params[i], binding);
            if (expected != nullptr && !expected->isGenericParam() && !this->couldCastTo(out->args[i], expected))
                module->diagnostics().error("call", "argument %d has type '%s' but '%s' was expected.",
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
        SemaFunc* func = this->analyzeFuncSignature(node, node->name, scope);
        this->analyzeFuncBody(func);
        out->func = func;
        out->type = func->type;
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeArrayRef(AstNodeArrayRef* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprArrayRef>();
        out->obj = this->analyzeExpr(node->obj, scope);
        out->key = this->analyzeExpr(node->key, scope);

        SemaType* objType = out->obj->type;
        if (objType->isArray())
        {
            if (!this->couldCastTo(out->key, registry->typeI32()))
                module->diagnostics().error("[]", "array index must be of type 'I32', got '%s'.",
                    SemaTypeRegistry::describe(out->key->type).cstr());
            out->type = static_cast<SemaTypeHandle*>(objType)->element;
        }
        else if (objType->isStruct())
        {
            SemaTypeSchema* indexOp = builtins->getSchema("IndexOp");
            if (indexOp == nullptr || !SemaSatisfaction::satisfies(objType, indexOp))
                module->diagnostics().error("[]", "type '%s' is not indexable.",
                    SemaTypeRegistry::describe(objType).cstr());
            out->type = registry->typeError();
        }
        else if (!objType->isError())
        {
            module->diagnostics().error("[]", "type '%s' is not indexable.",
                SemaTypeRegistry::describe(objType).cstr());
            out->type = registry->typeError();
        }
        else
        {
            out->type = registry->typeError();
        }
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeArrayValue(AstNodeArrayValue* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprArrayValue>();
        out->type = node->type != nullptr ? this->resolveType(node->type, scope) : registry->typeError();

        SemaType* elem = nullptr;
        if (out->type->isArray())
            elem = static_cast<SemaTypeHandle*>(out->type)->element;
        else if (!out->type->isError())
        {
            module->diagnostics().error("array", "array literal requires an Array type, got '%s'.",
                SemaTypeRegistry::describe(out->type).cstr());
            out->type = registry->typeError();
        }

        for (auto* e : node->elements)
        {
            SemaExpr* value = this->analyzeExpr(e, scope);
            if (elem != nullptr && !this->couldCastTo(value, elem))
                module->diagnostics().error("array", "array element has type '%s' but '%s' was expected.",
                    SemaTypeRegistry::describe(value->type).cstr(),
                    SemaTypeRegistry::describe(elem).cstr());
            out->elements.push_back(value);
        }
        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeObjectValue(AstNodeObjectValue* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprObjectValue>();

        SemaType* type = node->type != nullptr ? this->resolveType(node->type, scope) : nullptr;
        if (type != nullptr && type->isSchema())
        {
            module->diagnostics().error("object",
                "cannot construct schema '%s' as a struct value; assign a satisfying struct instead.",
                SemaTypeRegistry::describe(type).cstr());
            out->type = type;
            return out;
        }

        if (type == nullptr || !type->isStruct())
        {
            if (type == nullptr)
                module->diagnostics().error("object", "object literal requires a struct type.");
            else if (!type->isError())
                module->diagnostics().error("object", "type '%s' is not a struct.",
                    SemaTypeRegistry::describe(type).cstr());
            out->type = type != nullptr ? type : registry->typeError();
            return out;
        }

        auto* st = static_cast<SemaTypeStruct*>(type);
        out->type = st;

        for (auto& f : st->fields)
        {
            auto iter = node->members.find(f.name);
            if (iter == node->members.end())
                continue;
            SemaExpr* value = this->analyzeExpr(iter->second, scope);
            if (f.type != nullptr && !this->couldCastTo(value, f.type))
                module->diagnostics().error("object", "field '%s' expects type '%s' but got '%s'.",
                    f.name.cstr(),
                    SemaTypeRegistry::describe(f.type).cstr(),
                    SemaTypeRegistry::describe(value->type).cstr());
            out->members.emplace_back(f.name, value);
        }
        for (auto& m : node->members)
        {
            if (st->getField(m.first) == nullptr)
                module->diagnostics().error("object", "struct '%s' has no field '%s'.",
                    st->getName().cstr(), m.first.cstr());
        }

        return out;
    }

    SemaExpr* SemaAnalyzer::analyzeObjectRef(AstNodeObjectRef* node, SemaScope* scope)
    {
        auto* out = module->newExpr<SemaExprObjectRef>();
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
                    module->diagnostics().error(sref->name,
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

                module->diagnostics().error(node->key,
                    "module '%s' has no exported symbol '%s'.",
                    aliasIt->second.cstr(), node->key.cstr());
                out->type = registry->typeError();
                return out;
            }

            if (module->defaultImportSegments.find(sref->name) != module->defaultImportSegments.end())
            {
                module->diagnostics().error(sref->name,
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
                        module->diagnostics().error(sref->name, "enum '%s' has no member '%s'.",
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
                module->diagnostics().error(node->key,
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
                    module->diagnostics().error(node->key, "struct '%s' has no member '%s'.",
                        st->getName().cstr(), node->key.cstr());
                    out->type = registry->typeError();
                }
            }
        }
        else if (objType->isArray() || objType->isHeap() || objType->isRef())
        {
            auto* handle = static_cast<SemaTypeHandle*>(objType);
            SemaType* api = this->builtinMemberType(handle, node->key);
            if (api != nullptr)
                out->type = api;
            else
            {
                module->diagnostics().error(node->key, "%s has no member '%s'.",
                    handle->getName().cstr(), node->key.cstr());
                out->type = registry->typeError();
            }
        }
        else if (objType->isString())
        {
            SemaType* api = this->stringMemberType(node->key);
            if (api != nullptr)
                out->type = api;
            else
            {
                module->diagnostics().error(node->key, "type 'String' has no member '%s'.",
                    node->key.cstr());
                out->type = registry->typeError();
            }
        }
        else if (objType->isInteger() || objType->isFloat())
        {
            SemaType* api = this->primitiveMemberType(objType, node->key);
            if (api != nullptr)
                out->type = api;
            else
            {
                module->diagnostics().error(node->key, "type '%s' has no member '%s'.",
                    SemaTypeRegistry::describe(objType).cstr(), node->key.cstr());
                out->type = registry->typeError();
            }
        }
        else if (!objType->isError())
        {
            module->diagnostics().error(node->key, "type '%s' has no member '%s'.",
                SemaTypeRegistry::describe(objType).cstr(), node->key.cstr());
            out->type = registry->typeError();
        }
        else
        {
            out->type = registry->typeError();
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
        (void) ast;
        SemaExpr* l = out->left;
        SemaExpr* r = out->right;
        AstBinaryOper op = out->op;

        if (l->type == nullptr || r->type == nullptr || l->type->isError() || r->type->isError())
            return registry->typeError();

        if (l->type->isStruct())
        {
            auto* st = static_cast<SemaTypeStruct*>(l->type);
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
            module->diagnostics().error("operator", "type '%s' does not support this operator (missing schema '%s').",
                st->getName().cstr(), schema.cstr());
            return registry->typeError();
        }

        switch (op)
        {
            case AstBinaryOper::ADD:
            case AstBinaryOper::SUB:
            case AstBinaryOper::MUL:
            case AstBinaryOper::DIV:
            {
                SemaType* t = numericCombineWiden(registry, l, r);
                if (t == nullptr)
                {
                    module->diagnostics().error("operator", "arithmetic operands have incompatible types '%s' and '%s'.",
                        SemaTypeRegistry::describe(l->type).cstr(),
                        SemaTypeRegistry::describe(r->type).cstr());
                    return registry->typeError();
                }
                return t;
            }
            case AstBinaryOper::MOD:
            {
                SemaType* t = numericCombineExactInteger(registry, l, r);
                if (t == nullptr || !t->isInteger())
                {
                    module->diagnostics().error("operator", "'%%' requires matching integer operands.");
                    return registry->typeError();
                }
                return t;
            }
            case AstBinaryOper::EQ:
            case AstBinaryOper::NE:
            {
                bool ok = this->operandsMutuallyCastable(l, r);
                if (!ok)
                    module->diagnostics().error("operator", "cannot compare '%s' with '%s'.",
                        SemaTypeRegistry::describe(l->type).cstr(),
                        SemaTypeRegistry::describe(r->type).cstr());
                return registry->typeBool();
            }
            case AstBinaryOper::LT:
            case AstBinaryOper::GT:
            case AstBinaryOper::LE:
            case AstBinaryOper::GE:
            {
                bool ok = (l->type->isNumeric() || l->type->isString()) &&
                          this->operandsMutuallyCastable(l, r);
                if (!ok)
                    module->diagnostics().error("operator", "cannot order '%s' with '%s'.",
                        SemaTypeRegistry::describe(l->type).cstr(),
                        SemaTypeRegistry::describe(r->type).cstr());
                return registry->typeBool();
            }
            case AstBinaryOper::AND:
            case AstBinaryOper::OR:
            {
                if (!l->type->isBool() || !r->type->isBool())
                    module->diagnostics().error("operator", "logical operands must both be 'bool'.");
                return registry->typeBool();
            }
            case AstBinaryOper::BIT_AND:
            case AstBinaryOper::BIT_OR:
            case AstBinaryOper::BIT_XOR:
            {
                SemaType* t = numericCombineExactInteger(registry, l, r);
                if (t == nullptr || !t->isInteger())
                {
                    module->diagnostics().error("operator", "bitwise operands must be matching integers.");
                    return registry->typeError();
                }
                return t;
            }
            case AstBinaryOper::SHIFT_L:
            case AstBinaryOper::SHIFT_R:
            {
                SemaType* t = numericCombineExactInteger(registry, l, r);
                if (t == nullptr)
                {
                    module->diagnostics().error("operator", "shift operands must be matching integers.");
                    return registry->typeError();
                }
                return t;
            }
            default:
                module->diagnostics().error("operator", "unknown binary operator.");
                return registry->typeError();
        }
    }

    SemaType* SemaAnalyzer::checkUnaryOp(AstNodeExprUnary* ast, SemaExprUnary* out)
    {
        (void) ast;
        SemaExpr* v = out->operand;
        AstUnaryOper op = out->op;

        if (v->type == nullptr || v->type->isError())
            return registry->typeError();

        if (v->type->isStruct())
        {
            auto* st = static_cast<SemaTypeStruct*>(v->type);
            String schema = SemaBuiltins::unaryOpSchema(op);
            SemaTypeSchema* sc = schema.isEmpty() ? nullptr : builtins->getSchema(schema);
            if (sc != nullptr && SemaSatisfaction::satisfies(v->type, sc))
            {
                out->dispatch = SemaOperDispatch::SCHEMA_METHOD;
                out->schemaMethod = SemaBuiltins::unaryOpMethod(op);
                return v->type;
            }
            module->diagnostics().error("operator", "type '%s' does not support this unary operator.", st->getName().cstr());
            return registry->typeError();
        }

        switch (op)
        {
            case AstUnaryOper::POS:
            case AstUnaryOper::NEG:
                if (!v->type->isNumeric())
                    module->diagnostics().error("operator", "unary +/- requires a numeric operand.");
                return v->type;
            case AstUnaryOper::NOT:
                if (!v->type->isBool())
                    module->diagnostics().error("operator", "'!' requires a 'bool' operand.");
                return registry->typeBool();
            case AstUnaryOper::FLIP:
                if (!v->type->isInteger())
                    module->diagnostics().error("operator", "'~' requires an integer operand.");
                return v->type;
            default:
                module->diagnostics().error("operator", "unknown unary operator.");
                return registry->typeError();
        }
    }
}
