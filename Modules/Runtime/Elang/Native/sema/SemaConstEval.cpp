#include "SemaAnalyzer.h"

namespace eokas
{
    bool SemaAnalyzer::isConstValSymbol(SemaValueSymbol* sym) const
    {
        if (sym == nullptr || sym->mutability)
            return false;
        if (sym->isParameter)
            return false;
        return sym->compileTimeConstant;
    }

    bool SemaAnalyzer::isConstantExpr(SemaExpr* expr, SemaScope* scope)
    {
        if (expr == nullptr || expr->type == nullptr || expr->type->isError())
            return false;

        switch (expr->kind)
        {
            case SemaExprKind::LITERAL_INT:
            case SemaExprKind::LITERAL_FLOAT:
            case SemaExprKind::LITERAL_BOOL:
            case SemaExprKind::LITERAL_CHAR:
            case SemaExprKind::LITERAL_STRING:
                return true;

            case SemaExprKind::SYMBOL_REF:
            {
                auto* ref = static_cast<SemaExprSymbolRef*>(expr);
                return this->isConstValSymbol(ref->symbol);
            }

            case SemaExprKind::UNARY:
            {
                auto* u = static_cast<SemaExprUnary*>(expr);
                return this->isConstantExpr(u->operand, scope);
            }

            case SemaExprKind::BINARY:
            {
                auto* b = static_cast<SemaExprBinary*>(expr);
                return this->isConstantExpr(b->left, scope)
                    && this->isConstantExpr(b->right, scope);
            }

            case SemaExprKind::TRINARY:
            {
                auto* t = static_cast<SemaExprTrinary*>(expr);
                return this->isConstantExpr(t->cond, scope)
                    && this->isConstantExpr(t->branchTrue, scope)
                    && this->isConstantExpr(t->branchFalse, scope);
            }

            case SemaExprKind::OBJECT_VALUE:
            {
                auto* ov = static_cast<SemaExprObjectValue*>(expr);
                if (ov->type == nullptr || !ov->type->isStruct())
                    return false;
                auto* st = static_cast<SemaTypeStruct*>(ov->type);
                for (auto& f : st->fields)
                {
                    SemaExpr* value = nullptr;
                    for (auto& m : ov->members)
                    {
                        if (m.first == f.name)
                        {
                            value = m.second;
                            break;
                        }
                    }
                    if (value == nullptr)
                        value = f.value;
                    if (f.isConst)
                    {
                        if (value == nullptr || !this->isConstantExpr(value, scope))
                            return false;
                    }
                    else if (value != nullptr && !this->isConstantExpr(value, scope))
                    {
                        return false;
                    }
                }
                return true;
            }

            case SemaExprKind::OBJECT_REF:
            {
                auto* orf = static_cast<SemaExprObjectRef*>(expr);
                if (orf->obj != nullptr && orf->obj->type != nullptr && orf->obj->type->isEnum())
                {
                    auto* en = static_cast<SemaTypeEnum*>(orf->obj->type);
                    return en->hasMember(orf->key);
                }
                return false;
            }

            case SemaExprKind::FUNC_REF:
            case SemaExprKind::FUNC_DEF:
            case SemaExprKind::ARRAY_VALUE:
            case SemaExprKind::ARRAY_REF:
            case SemaExprKind::ERROR_EXPR:
            default:
                return false;
        }
    }

    void SemaAnalyzer::requireConstantValFieldInit(SemaExpr* expr, SemaScope* scope, const String& fieldName)
    {
        if (expr == nullptr)
        {
            module->diagnostics().error(fieldName,
                "field '%s' is 'val' and requires a compile-time constant initializer.",
                fieldName.cstr());
            return;
        }
        if (!this->isConstantExpr(expr, scope))
            module->diagnostics().error(fieldName,
                "initializer for 'val' field '%s' must be a compile-time constant expression.",
                fieldName.cstr());
    }
}