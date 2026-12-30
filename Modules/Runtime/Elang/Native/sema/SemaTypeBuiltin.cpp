#include "SemaTypeBuiltin.h"
#include "SemaDiagnostics.h"
#include "SemaSatisfaction.h"
#include "SemaModule.h"
#include "SemaBuiltins.h"
#include "SemaExpr.h"

namespace eokas
{
    namespace
    {
        bool isKernelSchema(SemaTypeSchema* schema)
        {
            if (schema == nullptr)
                return false;
            return schema->isKernel || (schema->origin != nullptr && schema->origin->isKernel);
        }

        String castTo(const char* cppType, const String& value)
        {
            return String::format("static_cast<%s>(%s)", cppType, value.cstr());
        }

        bool toStarExceptSelf(const SemaType* self, const String& schemaName)
        {
            static const char* kPairs[][2] = {
                {"ToI8", "I8"}, {"ToI16", "I16"}, {"ToI32", "I32"}, {"ToI64", "I64"},
                {"ToU8", "U8"}, {"ToU16", "U16"}, {"ToU32", "U32"}, {"ToU64", "U64"},
            };
            for (auto& pair : kPairs)
            {
                if (schemaName == pair[0])
                    return self->getName() != pair[1];
            }
            return false;
        }

        SemaType* lookupIdentityToMethod(const SemaType* self, const String& method, SemaTypeOpsContext& ctx)
        {
            static const char* kPairs[][2] = {
                {"toI8", "I8"}, {"toI16", "I16"}, {"toI32", "I32"}, {"toI64", "I64"},
                {"toU8", "U8"}, {"toU16", "U16"}, {"toU32", "U32"}, {"toU64", "U64"},
            };
            for (auto& pair : kPairs)
            {
                if (method != pair[0] || self->getName() != pair[1])
                    continue;
                SemaType* target = nullptr;
                const String& tn = pair[1];
                if (tn == "I8") target = ctx.registry->typeI8();
                else if (tn == "I16") target = ctx.registry->typeI16();
                else if (tn == "I32") target = ctx.registry->typeI32();
                else if (tn == "I64") target = ctx.registry->typeI64();
                else if (tn == "U8") target = ctx.registry->typeU8();
                else if (tn == "U16") target = ctx.registry->typeU16();
                else if (tn == "U32") target = ctx.registry->typeU32();
                else if (tn == "U64") target = ctx.registry->typeU64();
                if (target == nullptr)
                    return nullptr;
                return ctx.makeFuncType(target, {});
            }
            return nullptr;
        }

        SemaType* lookupToStar(const SemaType* self, const String& key, SemaTypeOpsContext& ctx)
        {
            static const char* kToSchema[] = {
                "ToI8", "ToI16", "ToI32", "ToI64", "ToU8", "ToU16", "ToU32", "ToU64",
                "ToF32", "ToF64", "ToBool", "ToString",
            };
            if (ctx.builtins == nullptr)
                return nullptr;
            for (const char* name : kToSchema)
            {
                SemaTypeSchema* sc = ctx.builtins->getSchema(name);
                if (sc == nullptr)
                    continue;
                const SemaTypeSchema::Method* m = SemaSatisfaction::findEffective(sc, key);
                if (m == nullptr || m->type == nullptr)
                    continue;
                if (!self->satisfiesKernel(sc))
                    continue;
                return m->type;
            }
            return nullptr;
        }

        bool kernelEqualsCompareArgOk(const SemaType* self, SemaTypeSchema* schema)
        {
            if (schema->typeArgs.size() != 1)
                return false;
            return SemaTypeRegistry::equals(const_cast<SemaType*>(self), schema->typeArgs[0]);
        }

        SemaType* lookupKernelCompareMethod(const SemaType* self, const String& key, SemaTypeOpsContext& ctx)
        {
            if (key != "equals" && key != "compare")
                return nullptr;
            if (ctx.builtins == nullptr)
                return nullptr;
            SemaTypeSchema* closed = ctx.builtins->closedSchema(
                key == "equals" ? "Equals" : "Compare", const_cast<SemaType*>(self));
            if (closed == nullptr || !self->satisfiesKernel(closed))
                return nullptr;
            const SemaTypeSchema::Method* m = SemaSatisfaction::findEffective(closed, key);
            return m != nullptr ? m->type : nullptr;
        }

        bool isIntLiteral(SemaExpr* expr)
        {
            return expr != nullptr && expr->kind == SemaExprKind::LITERAL_INT;
        }

        bool isFloatLiteral(SemaExpr* expr)
        {
            return expr != nullptr && expr->kind == SemaExprKind::LITERAL_FLOAT;
        }

        bool isNumericLiteral(SemaExpr* expr)
        {
            return isIntLiteral(expr) || isFloatLiteral(expr);
        }

        SemaType* numericCombineWiden(SemaTypeOpsContext& ctx, SemaExpr* l, SemaExpr* r)
        {
            SemaType* lt = l->type;
            SemaType* rt = r->type;
            if (lt == nullptr || rt == nullptr)
                return nullptr;
            if (!lt->isNumeric() || !rt->isNumeric())
                return nullptr;

            bool ll = isNumericLiteral(l);
            bool rl = isNumericLiteral(r);
            if (ll && rl)
            {
                bool anyFloat = (l->kind == SemaExprKind::LITERAL_FLOAT) || (r->kind == SemaExprKind::LITERAL_FLOAT);
                return anyFloat ? (SemaType*) ctx.registry->typeF64() : (SemaType*) ctx.registry->typeI32();
            }
            if (ll && !rl)
                return rt;
            if (!ll && rl)
                return lt;
            return SemaTypeRegistry::commonNumericType(lt, rt);
        }

        SemaType* numericCombineExactInteger(SemaTypeOpsContext& ctx, SemaExpr* l, SemaExpr* r)
        {
            SemaType* lt = l->type;
            SemaType* rt = r->type;
            if (lt == nullptr || rt == nullptr)
                return nullptr;
            if (!lt->isInteger() || !rt->isInteger())
                return nullptr;

            if (isIntLiteral(l) && isIntLiteral(r))
                return ctx.registry->typeI32();
            if (isIntLiteral(l) && !isIntLiteral(r))
                return rt;
            if (!isIntLiteral(l) && isIntLiteral(r))
                return lt;
            return SemaTypeRegistry::equals(lt, rt) ? lt : nullptr;
        }

        SemaType* checkEquality(SemaExpr* l, SemaExpr* r, SemaTypeOpsContext& ctx)
        {
            if (!ctx.mutuallyCastable(l, r))
                ctx.diagnostics().error(SourceMap::merge(l->sourceMap, r->sourceMap), "cannot compare '%s' with '%s'.",
                    SemaTypeRegistry::describe(l->type).cstr(),
                    SemaTypeRegistry::describe(r->type).cstr());
            return ctx.registry->typeBool();
        }

        SemaType* checkOrdering(SemaExpr* l, SemaExpr* r, SemaTypeOpsContext& ctx)
        {
            if (!ctx.mutuallyCastable(l, r))
                ctx.diagnostics().error(SourceMap::merge(l->sourceMap, r->sourceMap), "cannot order '%s' with '%s'.",
                    SemaTypeRegistry::describe(l->type).cstr(),
                    SemaTypeRegistry::describe(r->type).cstr());
            return ctx.registry->typeBool();
        }
    }

    SemaTypeHandle* SemaNewHandle(SemaModule* module, SemaTypeKind kind, SemaType* element)
    {
        if (module == nullptr)
            return nullptr;
        switch (kind)
        {
            case SemaTypeKind::REF:
                return module->newType<SemaTypeRef>(element);
            default:
                return module->newType<SemaTypeHandle>(kind, "Handle", element);
        }
    }

    /*
    ============================================================================
    ==== integer
    ============================================================================
    */
    SemaType* SemaTypeInteger::lookupMember(const String& name, SemaTypeOpsContext& ctx) const
    {
        if (SemaType* id = lookupIdentityToMethod(this, name, ctx))
            return id;
        if (SemaType* to = lookupToStar(this, name, ctx))
            return to;
        if (SemaType* eq = lookupKernelCompareMethod(this, name, ctx))
            return eq;
        if (name == "format")
            return ctx.makeFuncType(ctx.registry->typeString(), {ctx.registry->typeI32()});
        if (name == "toChar")
            return ctx.makeFuncType(ctx.registry->typeString(), {});
        if (name == "bitsToF32")
            return ctx.makeFuncType(ctx.registry->typeF32(), {});
        if (name == "bitsToF64")
            return ctx.makeFuncType(ctx.registry->typeF64(), {});
        return nullptr;
    }

    bool SemaTypeInteger::satisfiesKernel(SemaTypeSchema* schema) const
    {
        if (!isKernelSchema(schema))
            return false;
        const String& name = schema->getName();
        if (name == "ToString" || name == "ToBool" || name == "ToF32" || name == "ToF64")
            return true;
        if (toStarExceptSelf(this, name))
            return true;
        if (name == "Add" || name == "Sub" || name == "Mul" || name == "Div" || name == "Neg")
            return true;
        if (name == "Mod" || name == "BitOp")
            return true;
        if ((name == "Equals" || name == "Compare") && kernelEqualsCompareArgOk(this, schema))
            return true;
        return false;
    }

    SemaType* SemaTypeInteger::checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
        SemaExprBinary* out, SemaTypeOpsContext& ctx) const
    {
        (void) out;
        switch (op)
        {
            case AstBinaryOper::ADD:
            case AstBinaryOper::SUB:
            case AstBinaryOper::MUL:
            case AstBinaryOper::DIV:
            {
                SemaType* t = numericCombineWiden(ctx, lhs, rhs);
                if (t == nullptr)
                {
                    ctx.diagnostics().error(SourceMap::merge(lhs->sourceMap, rhs->sourceMap), "arithmetic operands have incompatible types '%s' and '%s'.",
                        SemaTypeRegistry::describe(lhs->type).cstr(),
                        SemaTypeRegistry::describe(rhs->type).cstr());
                    return ctx.registry->typeError();
                }
                return t;
            }
            case AstBinaryOper::MOD:
            {
                SemaType* t = numericCombineExactInteger(ctx, lhs, rhs);
                if (t == nullptr || !t->isInteger())
                {
                    ctx.diagnostics().error(SourceMap::merge(lhs->sourceMap, rhs->sourceMap), "'%%' requires matching integer operands.");
                    return ctx.registry->typeError();
                }
                return t;
            }
            case AstBinaryOper::EQ:
            case AstBinaryOper::NE:
                return checkEquality(lhs, rhs, ctx);
            case AstBinaryOper::LT:
            case AstBinaryOper::GT:
            case AstBinaryOper::LE:
            case AstBinaryOper::GE:
                return checkOrdering(lhs, rhs, ctx);
            case AstBinaryOper::BIT_AND:
            case AstBinaryOper::BIT_OR:
            case AstBinaryOper::BIT_XOR:
            {
                SemaType* t = numericCombineExactInteger(ctx, lhs, rhs);
                if (t == nullptr || !t->isInteger())
                {
                    ctx.diagnostics().error(SourceMap::merge(lhs->sourceMap, rhs->sourceMap), "bitwise operands must be matching integers.");
                    return ctx.registry->typeError();
                }
                return t;
            }
            case AstBinaryOper::SHIFT_L:
            case AstBinaryOper::SHIFT_R:
            {
                SemaType* t = numericCombineExactInteger(ctx, lhs, rhs);
                if (t == nullptr)
                {
                    ctx.diagnostics().error(SourceMap::merge(lhs->sourceMap, rhs->sourceMap), "shift operands must be matching integers.");
                    return ctx.registry->typeError();
                }
                return t;
            }
            default:
                return SemaType::checkBinary(op, lhs, rhs, out, ctx);
        }
    }

    SemaType* SemaTypeInteger::checkUnary(AstUnaryOper op, SemaExpr* operand,
        SemaExprUnary* out, SemaTypeOpsContext& ctx) const
    {
        (void) ctx;
        (void) out;
        switch (op)
        {
            case AstUnaryOper::POS:
            case AstUnaryOper::NEG:
            case AstUnaryOper::FLIP:
                return operand->type;
            default:
                return nullptr;
        }
    }

    String SemaTypeInteger::toI8(const String& value) const { return castTo("std::int8_t", value); }
    String SemaTypeInteger::toI16(const String& value) const { return castTo("std::int16_t", value); }
    String SemaTypeInteger::toI32(const String& value) const { return castTo("std::int32_t", value); }
    String SemaTypeInteger::toI64(const String& value) const { return castTo("std::int64_t", value); }
    String SemaTypeInteger::toU8(const String& value) const { return castTo("std::uint8_t", value); }
    String SemaTypeInteger::toU16(const String& value) const { return castTo("std::uint16_t", value); }
    String SemaTypeInteger::toU32(const String& value) const { return castTo("std::uint32_t", value); }
    String SemaTypeInteger::toU64(const String& value) const { return castTo("std::uint64_t", value); }
    String SemaTypeInteger::toF32(const String& value) const { return castTo("float", value); }
    String SemaTypeInteger::toF64(const String& value) const { return castTo("double", value); }

    String SemaTypeInteger::toBool(const String& value) const
    {
        return String::format("(%s) != 0", value.cstr());
    }

    String SemaTypeInteger::toString(const String& value) const
    {
        bool uns = prim == SemaPrimitiveKind::PRIM_U8
            || prim == SemaPrimitiveKind::PRIM_U16
            || prim == SemaPrimitiveKind::PRIM_U32
            || prim == SemaPrimitiveKind::PRIM_U64;
        if (uns)
            return String::format("std::to_string(static_cast<unsigned long long>(%s))", value.cstr());
        return String::format("std::to_string(static_cast<long long>(%s))", value.cstr());
    }

    /*
    ============================================================================
    ==== float
    ============================================================================
    */
    SemaType* SemaTypeFloat::lookupMember(const String& name, SemaTypeOpsContext& ctx) const
    {
        if (SemaType* to = lookupToStar(this, name, ctx))
            return to;
        if (SemaType* eq = lookupKernelCompareMethod(this, name, ctx))
            return eq;
        if (name == "toBits")
        {
            if (prim == SemaPrimitiveKind::PRIM_F32)
                return ctx.makeFuncType(ctx.registry->typeU32(), {});
            return ctx.makeFuncType(ctx.registry->typeU64(), {});
        }
        return nullptr;
    }

    bool SemaTypeFloat::satisfiesKernel(SemaTypeSchema* schema) const
    {
        if (!isKernelSchema(schema))
            return false;
        const String& name = schema->getName();
        if (name == "ToString")
            return true;
        if (name == "ToF32")
            return getName() == "F64";
        if (name == "ToF64")
            return getName() == "F32";
        if (toStarExceptSelf(this, name))
            return true;
        if (name == "Add" || name == "Sub" || name == "Mul" || name == "Div" || name == "Neg")
            return true;
        if (name == "Compare" && kernelEqualsCompareArgOk(this, schema))
            return true;
        return false;
    }

    SemaType* SemaTypeFloat::checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
        SemaExprBinary* out, SemaTypeOpsContext& ctx) const
    {
        switch (op)
        {
            case AstBinaryOper::ADD:
            case AstBinaryOper::SUB:
            case AstBinaryOper::MUL:
            case AstBinaryOper::DIV:
            {
                SemaType* t = numericCombineWiden(ctx, lhs, rhs);
                if (t == nullptr)
                {
                    ctx.diagnostics().error(SourceMap::merge(lhs->sourceMap, rhs->sourceMap), "arithmetic operands have incompatible types '%s' and '%s'.",
                        SemaTypeRegistry::describe(lhs->type).cstr(),
                        SemaTypeRegistry::describe(rhs->type).cstr());
                    return ctx.registry->typeError();
                }
                return t;
            }
            case AstBinaryOper::EQ:
            case AstBinaryOper::NE:
                return checkEquality(lhs, rhs, ctx);
            case AstBinaryOper::LT:
            case AstBinaryOper::GT:
            case AstBinaryOper::LE:
            case AstBinaryOper::GE:
                return checkOrdering(lhs, rhs, ctx);
            default:
                return SemaType::checkBinary(op, lhs, rhs, out, ctx);
        }
    }

    SemaType* SemaTypeFloat::checkUnary(AstUnaryOper op, SemaExpr* operand,
        SemaExprUnary* out, SemaTypeOpsContext& ctx) const
    {
        (void) ctx;
        (void) out;
        switch (op)
        {
            case AstUnaryOper::POS:
            case AstUnaryOper::NEG:
                return operand->type;
            default:
                return nullptr;
        }
    }

    String SemaTypeFloat::toI8(const String& value) const { return castTo("std::int8_t", value); }
    String SemaTypeFloat::toI16(const String& value) const { return castTo("std::int16_t", value); }
    String SemaTypeFloat::toI32(const String& value) const { return castTo("std::int32_t", value); }
    String SemaTypeFloat::toI64(const String& value) const { return castTo("std::int64_t", value); }
    String SemaTypeFloat::toU8(const String& value) const { return castTo("std::uint8_t", value); }
    String SemaTypeFloat::toU16(const String& value) const { return castTo("std::uint16_t", value); }
    String SemaTypeFloat::toU32(const String& value) const { return castTo("std::uint32_t", value); }
    String SemaTypeFloat::toU64(const String& value) const { return castTo("std::uint64_t", value); }
    String SemaTypeFloat::toF32(const String& value) const { return castTo("float", value); }
    String SemaTypeFloat::toF64(const String& value) const { return castTo("double", value); }

    String SemaTypeFloat::toString(const String& value) const
    {
        return String::format("std::to_string(%s)", value.cstr());
    }

    /*
    ============================================================================
    ==== bool
    ============================================================================
    */
    SemaType* SemaTypeBool::lookupMember(const String& name, SemaTypeOpsContext& ctx) const
    {
        if (SemaType* to = lookupToStar(this, name, ctx))
            return to;
        return lookupKernelCompareMethod(this, name, ctx);
    }

    bool SemaTypeBool::satisfiesKernel(SemaTypeSchema* schema) const
    {
        if (!isKernelSchema(schema))
            return false;
        const String& name = schema->getName();
        if (name == "ToString")
            return true;
        if (toStarExceptSelf(this, name))
            return true;
        if (name == "Equals" && kernelEqualsCompareArgOk(this, schema))
            return true;
        if (name == "Compare" && kernelEqualsCompareArgOk(this, schema))
            return true;
        if (name == "Predicate")
            return true;
        return false;
    }

    SemaType* SemaTypeBool::checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
        SemaExprBinary* out, SemaTypeOpsContext& ctx) const
    {
        switch (op)
        {
            case AstBinaryOper::AND:
            case AstBinaryOper::OR:
                if (!lhs->type->isBool() || !rhs->type->isBool())
                    ctx.diagnostics().error(SourceMap::merge(lhs->sourceMap, rhs->sourceMap), "logical operands must both be 'bool'.");
                return ctx.registry->typeBool();
            case AstBinaryOper::EQ:
            case AstBinaryOper::NE:
                return checkEquality(lhs, rhs, ctx);
            case AstBinaryOper::LT:
            case AstBinaryOper::GT:
            case AstBinaryOper::LE:
            case AstBinaryOper::GE:
                if (!lhs->type->isBool() || !rhs->type->isBool())
                    ctx.diagnostics().error(SourceMap::merge(lhs->sourceMap, rhs->sourceMap), "cannot order '%s' with '%s'.",
                        SemaTypeRegistry::describe(lhs->type).cstr(),
                        SemaTypeRegistry::describe(rhs->type).cstr());
                return ctx.registry->typeBool();
            default:
                return SemaType::checkBinary(op, lhs, rhs, out, ctx);
        }
    }

    SemaType* SemaTypeBool::checkUnary(AstUnaryOper op, SemaExpr* operand,
        SemaExprUnary* out, SemaTypeOpsContext& ctx) const
    {
        (void) operand;
        (void) out;
        if (op == AstUnaryOper::NOT)
            return ctx.registry->typeBool();
        return nullptr;
    }

    String SemaTypeBool::toI8(const String& value) const { return castTo("std::int8_t", value); }
    String SemaTypeBool::toI16(const String& value) const { return castTo("std::int16_t", value); }
    String SemaTypeBool::toI32(const String& value) const { return castTo("std::int32_t", value); }
    String SemaTypeBool::toI64(const String& value) const { return castTo("std::int64_t", value); }
    String SemaTypeBool::toU8(const String& value) const { return castTo("std::uint8_t", value); }
    String SemaTypeBool::toU16(const String& value) const { return castTo("std::uint16_t", value); }
    String SemaTypeBool::toU32(const String& value) const { return castTo("std::uint32_t", value); }
    String SemaTypeBool::toU64(const String& value) const { return castTo("std::uint64_t", value); }

    String SemaTypeBool::toString(const String& value) const
    {
        return String::format("std::string((%s) ? \"true\" : \"false\")", value.cstr());
    }

    /*
    ============================================================================
    ==== char
    ============================================================================
    */
    SemaType* SemaTypeChar::lookupMember(const String& name, SemaTypeOpsContext& ctx) const
    {
        if (SemaType* to = lookupToStar(this, name, ctx))
            return to;
        if (SemaType* eq = lookupKernelCompareMethod(this, name, ctx))
            return eq;
        if (name == "toString")
            return ctx.makeFuncType(ctx.registry->typeString(), {});
        if (name == "toI32")
            return ctx.makeFuncType(ctx.registry->typeI32(), {});
        if (name == "toI64")
            return ctx.makeFuncType(ctx.registry->typeI64(), {});
        if (name == "toU32")
            return ctx.makeFuncType(ctx.registry->typeU32(), {});
        if (name == "toU64")
            return ctx.makeFuncType(ctx.registry->typeU64(), {});
        if (name == "isInRange")
        {
            return ctx.makeFuncType(ctx.registry->typeBool(),
                {ctx.registry->typeChar(), ctx.registry->typeChar()});
        }
        if (name == "isAscii" || name == "isControl" || name == "isSpace"
            || name == "isNumber" || name == "isUpper" || name == "isLower"
            || name == "isPunct" || name == "isAlpha" || name == "isHex"
            || name == "isAlphaNumber" || name == "isAlpha_" || name == "isAlphaNumber_")
            return ctx.makeFuncType(ctx.registry->typeBool(), {});
        return nullptr;
    }

    bool SemaTypeChar::satisfiesKernel(SemaTypeSchema* schema) const
    {
        if (!isKernelSchema(schema))
            return false;
        const String& name = schema->getName();
        if (name == "ToString")
            return true;
        if ((name == "Equals" || name == "Compare") && kernelEqualsCompareArgOk(this, schema))
            return true;
        if (name == "ToI32" || name == "ToI64" || name == "ToU32" || name == "ToU64")
            return true;
        return false;
    }

    SemaType* SemaTypeChar::checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
        SemaExprBinary* out, SemaTypeOpsContext& ctx) const
    {
        switch (op)
        {
            case AstBinaryOper::EQ:
            case AstBinaryOper::NE:
                return checkEquality(lhs, rhs, ctx);
            case AstBinaryOper::LT:
            case AstBinaryOper::GT:
            case AstBinaryOper::LE:
            case AstBinaryOper::GE:
                return checkOrdering(lhs, rhs, ctx);
            default:
                return SemaType::checkBinary(op, lhs, rhs, out, ctx);
        }
    }

    String SemaTypeChar::toI32(const String& value) const { return castTo("std::int32_t", String::format("(%s).v", value.cstr())); }
    String SemaTypeChar::toI64(const String& value) const { return castTo("std::int64_t", String::format("(%s).v", value.cstr())); }
    String SemaTypeChar::toU32(const String& value) const { return castTo("std::uint32_t", String::format("(%s).v", value.cstr())); }
    String SemaTypeChar::toU64(const String& value) const { return castTo("std::uint64_t", String::format("(%s).v", value.cstr())); }

    String SemaTypeChar::toString(const String& value) const
    {
        return String::format("eokas_char_to_string((%s).v)", value.cstr());
    }

    /*
    ============================================================================
    ==== string
    ============================================================================
    */
    SemaType* SemaTypeString::lookupMember(const String& name, SemaTypeOpsContext& ctx) const
    {
        if (name == "count")
            return ctx.makeFuncType(ctx.registry->typeU64(), {});
        if (name == "at")
            return ctx.makeFuncType(ctx.registry->typeChar(), {ctx.registry->typeU64()});
        if (name == "concat")
            return ctx.makeFuncType(ctx.registry->typeString(), {ctx.registry->typeString()});
        if (name == "slice")
            return ctx.makeFuncType(ctx.registry->typeString(), {ctx.registry->typeU64(), ctx.registry->typeU64()});
        if (name == "replace")
            return ctx.makeFuncType(ctx.registry->typeString(), {ctx.registry->typeString(), ctx.registry->typeString()});
        if (name == "startsWith")
            return ctx.makeFuncType(ctx.registry->typeBool(), {ctx.registry->typeString()});
        if (SemaType* eq = lookupKernelCompareMethod(this, name, ctx))
            return eq;
        return nullptr;
    }

    bool SemaTypeString::satisfiesKernel(SemaTypeSchema* schema) const
    {
        if (!isKernelSchema(schema))
            return false;
        const String& name = schema->getName();
        if (name != "Equals" && name != "Compare")
            return false;
        return kernelEqualsCompareArgOk(this, schema);
    }

    SemaType* SemaTypeString::checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
        SemaExprBinary* out, SemaTypeOpsContext& ctx) const
    {
        switch (op)
        {
            case AstBinaryOper::EQ:
            case AstBinaryOper::NE:
                return checkEquality(lhs, rhs, ctx);
            case AstBinaryOper::LT:
            case AstBinaryOper::GT:
            case AstBinaryOper::LE:
            case AstBinaryOper::GE:
                return checkOrdering(lhs, rhs, ctx);
            default:
                return SemaType::checkBinary(op, lhs, rhs, out, ctx);
        }
    }

    /*
    ============================================================================
    ==== Ref
    ============================================================================
    */
    SemaType* SemaTypeRef::lookupMember(const String& name, SemaTypeOpsContext& ctx) const
    {
        SemaType* elem = element;
        SemaType* refT = ctx.makeHandle(SemaTypeKind::REF, elem);
        if (name == "get")
            return ctx.makeFuncType(elem, {});
        if (name == "set")
            return ctx.makeFuncType(ctx.registry->typeVoid(), {elem});
        if (name == "valid")
            return ctx.makeFuncType(ctx.registry->typeBool(), {});
        if (name == "reset")
            return ctx.makeFuncType(ctx.registry->typeVoid(), {});
        if (name == "count")
            return ctx.makeFuncType(ctx.registry->typeU64(), {});
        if (name == "at")
            return ctx.makeFuncType(refT, {ctx.registry->typeU64()});
        return nullptr;
    }
}
