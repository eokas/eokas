#include "SemaAnalyzer.h"

namespace eokas
{
    /*
    ============================================================================
    ==== statement dispatch
    ============================================================================
    */
    SemaStmt* SemaAnalyzer::analyzeStmt(AstNodeStmt* node, SemaScope* scope)
    {
        if (node == nullptr)
            return nullptr;

        switch (node->category)
        {
            case AstCategory::BLOCK:
                return this->analyzeBlock(static_cast<AstNodeBlock*>(node), scope, true);
            case AstCategory::SYMBOL_DEF:
                return this->analyzeSymbolDef(static_cast<AstNodeSymbolDef*>(node), scope);
            case AstCategory::ASSIGN:
                return this->analyzeAssign(static_cast<AstNodeAssign*>(node), scope);
            case AstCategory::RETURN:
                return this->analyzeReturn(static_cast<AstNodeReturn*>(node), scope);
            case AstCategory::IF:
                return this->analyzeIf(static_cast<AstNodeIf*>(node), scope);
            case AstCategory::FOR:
                return this->analyzeFor(static_cast<AstNodeFor*>(node), scope);
            case AstCategory::WHILE:
                return this->analyzeWhile(static_cast<AstNodeWhile*>(node), scope);
            case AstCategory::SWITCH:
                return this->analyzeSwitch(static_cast<AstNodeSwitch*>(node), scope);
            case AstCategory::BREAK:
            {
                if (loopDepth <= 0 && switchDepth <= 0)
                    module->diagnostics().errorAt(node, "'break' is only valid inside a loop or switch.");
                return module->newStmt<SemaStmtBreak>();
            }
            case AstCategory::CONTINUE:
            {
                if (loopDepth <= 0)
                    module->diagnostics().errorAt(node, "'continue' is only valid inside a loop.");
                return module->newStmt<SemaStmtContinue>();
            }
            case AstCategory::INVOKE:
                return this->analyzeInvoke(static_cast<AstNodeInvoke*>(node), scope);
            case AstCategory::DROP_STMT:
                return this->analyzeDropStmt(static_cast<AstNodeDropStmt*>(node), scope);
            default:
                module->diagnostics().errorAt(node, "unsupported statement (category=%d).", (int) node->category);
                return nullptr;
        }
    }

    SemaStmtBlock* SemaAnalyzer::analyzeBlock(AstNodeBlock* node, SemaScope* scope, bool ownScope)
    {
        auto* out = module->newStmt<SemaStmtBlock>();
        attachSourceMap(out, node);
        out->scope = ownScope ? module->newScope(SemaScopeKind::BLOCK, scope) : scope;

        for (auto* s : node->stmts)
        {
            SemaStmt* r = this->analyzeStmt(s, out->scope);
            if (r != nullptr)
                out->stmts.push_back(r);
        }

        return out;
    }

    SemaStmt* SemaAnalyzer::analyzeSymbolDef(AstNodeSymbolDef* node, SemaScope* scope)
    {
        auto* out = module->newStmt<SemaStmtSymbolDef>();
        attachSourceMap(out, node);
        out->name = node->name;
        out->mutability = node->variable;

        SemaType* declared = node->type != nullptr ? this->resolveType(node->type, scope) : nullptr;
        SemaExpr* value = node->value != nullptr ? this->analyzeExpr(node->value, scope) : nullptr;
        out->value = value;

        SemaType* type = nullptr;
        if (declared != nullptr)
        {
            type = declared;
            if (value == nullptr && this->isSchemaType(declared))
                module->diagnostics().errorAt(node,
                    "schema-typed '%s' requires an initializer that satisfies '%s'.",
                    node->name.cstr(),
                    SemaTypeRegistry::describe(declared).cstr());
            else if (value != nullptr && !this->couldConvertTo(value, declared))
                module->diagnostics().errorAt(node,
                    "cannot initialize '%s' of type '%s' with a value of type '%s'.",
                    node->name.cstr(),
                    SemaTypeRegistry::describe(declared).cstr(),
                    SemaTypeRegistry::describe(value->type).cstr());
        }
        else if (value != nullptr)
        {
            // infer from the initializer; literals collapse to a concrete width.
            if (isIntLiteral(value))
                type = registry->typeI32();
            else if (isFloatLiteral(value))
                type = registry->typeF64();
            else
                type = value->type;

            if (this->isSchemaType(type))
            {
                module->diagnostics().errorAt(node, "cannot infer a schema type for '%s'.", node->name.cstr());
                type = registry->typeError();
            }
        }
        else
        {
            module->diagnostics().errorAt(node, "'%s' needs an explicit type or an initializer.", node->name.cstr());
            type = registry->typeError();
        }
        out->type = type;

        // register the binding (locals only; globals are pre-registered).
        auto* existing = scope->getValue(node->name, false);
        if (existing == nullptr)
        {
            auto* vsym = module->newValueSymbol();
            vsym->name = node->name;
            vsym->type = type;
            vsym->mutability = node->variable;
            vsym->decl = node;
            vsym->scope = scope;
            scope->addValue(vsym);
        }
        else if (scope->getKind() != SemaScopeKind::MODULE)
        {
            module->diagnostics().errorAt(node, "redefinition of '%s' in the same scope.", node->name.cstr());
        }

        return out;
    }

    SemaStmt* SemaAnalyzer::analyzeAssign(AstNodeAssign* node, SemaScope* scope)
    {
        auto* out = module->newStmt<SemaStmtAssign>();
        attachSourceMap(out, node);
        out->left = this->analyzeExpr(node->left, scope);
        out->right = this->analyzeExpr(node->right, scope);

        // mutability check for simple symbol targets.
        if (out->left->kind == SemaExprKind::SYMBOL_REF)
        {
            auto* ref = static_cast<SemaExprSymbolRef*>(out->left);
            if (ref->symbol != nullptr && !ref->symbol->mutability)
                module->diagnostics().errorAt(node, "cannot assign to immutable 'val' symbol '%s'.", ref->name.cstr());
        }
        else if (out->left->kind == SemaExprKind::OBJECT_REF)
        {
            this->checkFieldWrite(out->left, scope);
        }

        if (out->left->type != nullptr && !this->couldConvertTo(out->right, out->left->type))
            module->diagnostics().errorAt(node,
                "cannot assign a value of type '%s' to a target of type '%s'.",
                SemaTypeRegistry::describe(out->right->type).cstr(),
                SemaTypeRegistry::describe(out->left->type).cstr());

        return out;
    }

    SemaStmt* SemaAnalyzer::analyzeReturn(AstNodeReturn* node, SemaScope* scope)
    {
        auto* out = module->newStmt<SemaStmtReturn>();
        attachSourceMap(out, node);
        out->value = node->value != nullptr ? this->analyzeExpr(node->value, scope) : nullptr;

        SemaType* ret = currentReturnType != nullptr ? currentReturnType : registry->typeVoid();
        out->expectedType = ret;
        if (ret->isVoid())
        {
            if (out->value != nullptr && !out->value->type->isVoid())
                module->diagnostics().errorAt(node, "a void function must not return a value.");
        }
        else
        {
            if (out->value == nullptr)
                module->diagnostics().errorAt(node, "a non-void function must return a value of type '%s'.",
                    SemaTypeRegistry::describe(ret).cstr());
            else if (!this->couldConvertTo(out->value, ret))
                module->diagnostics().errorAt(node,
                    "returned value of type '%s' is incompatible with the declared return type '%s'.",
                    SemaTypeRegistry::describe(out->value->type).cstr(),
                    SemaTypeRegistry::describe(ret).cstr());
        }

        return out;
    }

    SemaStmt* SemaAnalyzer::analyzeIf(AstNodeIf* node, SemaScope* scope)
    {
        auto* out = module->newStmt<SemaStmtIf>();
        attachSourceMap(out, node);
        out->cond = this->analyzeExpr(node->cond, scope);
        this->expectBool(out->cond, "if");
        out->branchTrue = node->branchTrue != nullptr ? this->analyzeStmt(node->branchTrue, scope) : nullptr;
        out->branchFalse = node->branchFalse != nullptr ? this->analyzeStmt(node->branchFalse, scope) : nullptr;
        return out;
    }

    SemaStmt* SemaAnalyzer::analyzeFor(AstNodeFor* node, SemaScope* scope)
    {
        auto* out = module->newStmt<SemaStmtFor>();
        attachSourceMap(out, node);
        out->scope = module->newScope(SemaScopeKind::BLOCK, scope);
        out->init = node->init != nullptr ? this->analyzeStmt(node->init, out->scope) : nullptr;
        out->cond = node->cond != nullptr ? this->analyzeExpr(node->cond, out->scope) : nullptr;
        if (out->cond != nullptr)
            this->expectBool(out->cond, "for");
        out->step = node->step != nullptr ? this->analyzeStmt(node->step, out->scope) : nullptr;

        loopDepth += 1;
        out->body = node->body != nullptr ? this->analyzeStmt(node->body, out->scope) : nullptr;
        loopDepth -= 1;

        return out;
    }

    SemaStmt* SemaAnalyzer::analyzeWhile(AstNodeWhile* node, SemaScope* scope)
    {
        auto* out = module->newStmt<SemaStmtWhile>();
        attachSourceMap(out, node);
        out->cond = this->analyzeExpr(node->cond, scope);
        this->expectBool(out->cond, "while");

        loopDepth += 1;
        out->body = node->body != nullptr ? this->analyzeStmt(node->body, scope) : nullptr;
        loopDepth -= 1;

        return out;
    }

    SemaStmt* SemaAnalyzer::analyzeSwitch(AstNodeSwitch* node, SemaScope* scope)
    {
        auto* out = module->newStmt<SemaStmtSwitch>();
        attachSourceMap(out, node);
        out->expr = this->analyzeExpr(node->expr, scope);

        SemaType* disc = out->expr != nullptr ? out->expr->type : nullptr;
        if (disc != nullptr && !disc->isError() &&
            !disc->isInteger() && !disc->isChar() && !disc->isString() && !disc->isEnum())
        {
            module->diagnostics().errorAt(node,
                "switch expression must be an integer, Char, String, or enum, got '%s'.",
                SemaTypeRegistry::describe(disc).cstr());
        }

        switchDepth += 1;
        for (auto& c : node->cases)
        {
            SemaStmtSwitch::Case sc;
            sc.value = this->analyzeExpr(c.value, scope);
            if (disc != nullptr && !disc->isError() && sc.value != nullptr && sc.value->type != nullptr)
            {
                bool ok = false;
                if (disc->isInteger())
                    ok = this->isIntLiteral(sc.value) && this->couldCastTo(sc.value, disc);
                else if (disc->isChar())
                    ok = sc.value->kind == SemaExprKind::LITERAL_CHAR;
                else if (disc->isString())
                    ok = sc.value->kind == SemaExprKind::LITERAL_STRING;
                else if (disc->isEnum())
                    ok = sc.value->type != nullptr && SemaTypeRegistry::equals(sc.value->type, disc);
                else
                    ok = this->couldCastTo(sc.value, disc);

                if (!ok)
                {
                    if (disc->isChar())
                        module->diagnostics().errorAt(node, "Char switch case must be a character literal.");
                    else if (disc->isString())
                        module->diagnostics().errorAt(node, "String switch case must be a string literal.");
                    else
                        module->diagnostics().errorAt(node,
                            "case value type '%s' does not match switch expression type '%s'.",
                            SemaTypeRegistry::describe(sc.value->type).cstr(),
                            SemaTypeRegistry::describe(disc).cstr());
                }
            }
            for (auto* s : c.body)
            {
                SemaStmt* r = this->analyzeStmt(s, scope);
                if (r != nullptr)
                    sc.body.push_back(r);
            }
            out->cases.push_back(sc);
        }
        for (auto* s : node->defaultBody)
        {
            SemaStmt* r = this->analyzeStmt(s, scope);
            if (r != nullptr)
                out->defaultBody.push_back(r);
        }
        switchDepth -= 1;

        return out;
    }

    SemaStmt* SemaAnalyzer::analyzeInvoke(AstNodeInvoke* node, SemaScope* scope)
    {
        auto* out = module->newStmt<SemaStmtInvoke>();
        attachSourceMap(out, node);
        SemaExpr* expr = this->analyzeExpr(node->expr, scope);
        if (expr->kind == SemaExprKind::FUNC_REF)
            out->expr = static_cast<SemaExprFuncRef*>(expr);
        else
            module->diagnostics().errorAt(node, "invoked expression is not a function call.");
        return out;
    }

    SemaStmt* SemaAnalyzer::analyzeDropStmt(AstNodeDropStmt* node, SemaScope* scope)
    {
        auto* out = module->newStmt<SemaStmtDrop>();
        attachSourceMap(out, node);
        out->target = this->analyzeExpr(node->target, scope);
        if (out->target == nullptr || out->target->type == nullptr || out->target->type->isError())
            return out;
        if (!out->target->type->isRef())
        {
            module->diagnostics().errorAt(node, "drop statement requires a Ref<T> operand.");
            return out;
        }
        if (activeFunc != nullptr && activeFunc->isMain
            && out->target->kind == SemaExprKind::SYMBOL_REF)
        {
            auto* argRef = static_cast<SemaExprSymbolRef*>(out->target);
            if (argRef->name == "args"
                || (argRef->symbol != nullptr && argRef->symbol->name == "args"))
            {
                module->diagnostics().errorAt(node,
                    "must not drop entry function parameter 'args'; runtime releases it after main returns.");
            }
        }
        return out;
    }
}
