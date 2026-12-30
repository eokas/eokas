#include "SemaType.h"
#include "SemaTypeBuiltin.h"
#include "SemaSatisfaction.h"
#include "SemaModule.h"
#include "SemaExpr.h"

namespace eokas
{
    namespace
    {
        struct NumericClass
        {
            int family = -1; // 0 = signed I, 1 = unsigned U, 2 = float F
            int bits = 0;
        };

        bool numericClassify(const SemaTypePrimitive* p, NumericClass& out)
        {
            if (p == nullptr)
                return false;
            switch (p->prim)
            {
                case SemaPrimitiveKind::PRIM_I8:  out = {0, 8}; return true;
                case SemaPrimitiveKind::PRIM_I16: out = {0, 16}; return true;
                case SemaPrimitiveKind::PRIM_I32: out = {0, 32}; return true;
                case SemaPrimitiveKind::PRIM_I64: out = {0, 64}; return true;
                case SemaPrimitiveKind::PRIM_U8:  out = {1, 8}; return true;
                case SemaPrimitiveKind::PRIM_U16: out = {1, 16}; return true;
                case SemaPrimitiveKind::PRIM_U32: out = {1, 32}; return true;
                case SemaPrimitiveKind::PRIM_U64: out = {1, 64}; return true;
                case SemaPrimitiveKind::PRIM_F32: out = {2, 32}; return true;
                case SemaPrimitiveKind::PRIM_F64: out = {2, 64}; return true;
                default:
                    return false;
            }
        }

        bool numericWidening(SemaType* to, SemaType* from)
        {
            if (to == nullptr || from == nullptr || !to->isPrimitive() || !from->isPrimitive())
                return false;
            NumericClass tc;
            NumericClass fc;
            if (!numericClassify(static_cast<SemaTypePrimitive*>(to), tc))
                return false;
            if (!numericClassify(static_cast<SemaTypePrimitive*>(from), fc))
                return false;
            return tc.family == fc.family && fc.bits <= tc.bits;
        }

        SemaType* numericWider(SemaType* a, SemaType* b)
        {
            if (a == nullptr || b == nullptr)
                return nullptr;
            if (numericWidening(b, a))
                return b;
            if (numericWidening(a, b))
                return a;
            if (SemaTypeRegistry::equals(a, b))
                return a;
            return nullptr;
        }
    }

    SemaType* SemaType::lookupMember(const String& name, SemaTypeOpsContext& ctx) const
    {
        (void) name;
        (void) ctx;
        return nullptr;
    }

    bool SemaType::satisfiesKernel(SemaTypeSchema* schema) const
    {
        (void) schema;
        return false;
    }

    bool SemaType::hasDefaultValue() const
    {
        return false;
    }

    SemaType* SemaType::checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
        SemaExprBinary* out, SemaTypeOpsContext& ctx) const
    {
        (void) out;
        if (op == AstBinaryOper::EQ || op == AstBinaryOper::NE)
        {
            if (!ctx.mutuallyCastable(lhs, rhs))
                ctx.diagnostics().error(SourceMap::merge(lhs->sourceMap, rhs->sourceMap), "cannot compare '%s' with '%s'.",
                    SemaTypeRegistry::describe(lhs->type).cstr(),
                    SemaTypeRegistry::describe(rhs->type).cstr());
            return ctx.registry->typeBool();
        }
        return nullptr;
    }

    SemaType* SemaType::checkUnary(AstUnaryOper op, SemaExpr* operand,
        SemaExprUnary* out, SemaTypeOpsContext& ctx) const
    {
        (void) op;
        (void) operand;
        (void) out;
        (void) ctx;
        return nullptr;
    }

    SemaType* SemaType::checkIndex(SemaExpr* index, SemaTypeOpsContext& ctx) const
    {
        (void) index;
        (void) ctx;
        return nullptr;
    }

    SemaDiagnostics& SemaTypeOpsContext::diagnostics() const
    {
        return module->diagnostics();
    }

    SemaTypeFunc* SemaTypeOpsContext::makeFuncType(SemaType* ret, const std::vector<SemaType*>& params) const
    {
        auto* ft = module->newType<SemaTypeFunc>("func");
        ft->ret = ret != nullptr ? ret : registry->typeVoid();
        ft->params = params;
        return ft;
    }

    SemaTypeHandle* SemaTypeOpsContext::makeHandle(SemaTypeKind kind, SemaType* element) const
    {
        return SemaNewHandle(module, kind, element);
    }

    bool SemaTypeOpsContext::couldCastExpr(SemaExpr* from, SemaType* to) const
    {
        if (to == nullptr || from == nullptr || from->type == nullptr)
            return false;
        if (to->isError() || from->type->isError())
            return true;
        if (from->kind == SemaExprKind::LITERAL_INT && to->isInteger())
            return true;
        if (from->kind == SemaExprKind::LITERAL_FLOAT && to->isFloat())
            return true;
        return SemaTypeRegistry::couldCastTo(from->type, to);
    }

    bool SemaTypeOpsContext::mutuallyCastable(SemaExpr* left, SemaExpr* right) const
    {
        if (left == nullptr || right == nullptr || left->type == nullptr || right->type == nullptr)
            return false;
        if (left->type->isError() || right->type->isError())
            return true;
        return SemaTypeRegistry::mutuallyCastable(left->type, right->type)
            || this->couldCastExpr(left, right->type)
            || this->couldCastExpr(right, left->type);
    }

    /*
    ============================================================================
    ==== registry
    ============================================================================
    */
    void SemaTypeRegistry::addPrimitive(SemaTypePrimitive* type, std::initializer_list<const char*> aliases)
    {
        owned.push_back(type);
        primList.push_back(type);
        for (const char* alias : aliases)
            primByName[String(alias)] = type;
    }

    SemaTypeRegistry::SemaTypeRegistry()
    {
        primVoid = new SemaTypeVoid();
        primBool = new SemaTypeBool();
        primChar = new SemaTypeChar();
        primString = new SemaTypeString();
        primI8 = new SemaTypeI8();
        primI16 = new SemaTypeI16();
        primI32 = new SemaTypeI32();
        primI64 = new SemaTypeI64();
        primU8 = new SemaTypeU8();
        primU16 = new SemaTypeU16();
        primU32 = new SemaTypeU32();
        primU64 = new SemaTypeU64();
        primF32 = new SemaTypeF32();
        primF64 = new SemaTypeF64();
        errorType = new SemaType(SemaTypeKind::ERROR_TYPE, "<error>");

        this->addPrimitive(primVoid, {"void"});
        this->addPrimitive(primBool, {"bool", "Bool"});
        this->addPrimitive(primChar, {"Char"});
        this->addPrimitive(primString, {"String"});
        this->addPrimitive(primI8, {"i8", "I8"});
        this->addPrimitive(primI16, {"i16", "I16"});
        this->addPrimitive(primI32, {"i32", "I32"});
        this->addPrimitive(primI64, {"i64", "I64"});
        this->addPrimitive(primU8, {"u8", "U8"});
        this->addPrimitive(primU16, {"u16", "U16"});
        this->addPrimitive(primU32, {"u32", "U32"});
        this->addPrimitive(primU64, {"u64", "U64"});
        this->addPrimitive(primF32, {"f32", "F32"});
        this->addPrimitive(primF64, {"f64", "F64"});
        owned.push_back(errorType);
    }

    SemaTypeRegistry::~SemaTypeRegistry()
    {
        _DeleteList(owned);
    }

    SemaTypePrimitive* SemaTypeRegistry::getPrimitive(const String& name) const
    {
        auto iter = primByName.find(name);
        return iter != primByName.end() ? iter->second : nullptr;
    }

    bool SemaTypeRegistry::equals(SemaType* a, SemaType* b)
    {
        if (a == b)
            return true;
        if (a == nullptr || b == nullptr)
            return false;
        if (a->isError() || b->isError())
            return true; // suppress cascade errors
        if (a->getKind() != b->getKind())
            return false;

        switch (a->getKind())
        {
            case SemaTypeKind::PRIMITIVE:
            {
                auto pa = static_cast<SemaTypePrimitive*>(a);
                auto pb = static_cast<SemaTypePrimitive*>(b);
                return pa->prim == pb->prim;
            }
            case SemaTypeKind::FUNC:
            {
                auto fa = static_cast<SemaTypeFunc*>(a);
                auto fb = static_cast<SemaTypeFunc*>(b);
                if (!equals(fa->ret, fb->ret))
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
                    if (!equals(fa->params[i], fb->params[i]))
                        return false;
                }
                if (!fa->paramVariable.empty() && !fb->paramVariable.empty())
                {
                    if (fa->paramVariable.size() != fb->paramVariable.size())
                        return false;
                    for (size_t i = 0; i < fa->paramVariable.size(); i++)
                    {
                        if (fa->paramVariable[i] != fb->paramVariable[i])
                            return false;
                    }
                }
                return true;
            }
            case SemaTypeKind::REF:
            {
                auto ha = static_cast<SemaTypeHandle*>(a);
                auto hb = static_cast<SemaTypeHandle*>(b);
                return equals(ha->element, hb->element);
            }
            case SemaTypeKind::STRUCT:
            {
                auto sa = static_cast<SemaTypeStruct*>(a);
                auto sb = static_cast<SemaTypeStruct*>(b);
                if (sa->getName() != sb->getName())
                    return false;
                if (sa->typeArgs.size() != sb->typeArgs.size())
                    return false;
                for (size_t i = 0; i < sa->typeArgs.size(); i++)
                {
                    if (!equals(sa->typeArgs[i], sb->typeArgs[i]))
                        return false;
                }
                return true;
            }
            case SemaTypeKind::CLASS:
            {
                auto sa = static_cast<SemaTypeClass*>(a);
                auto sb = static_cast<SemaTypeClass*>(b);
                if (sa->getName() != sb->getName())
                    return false;
                if (sa->typeArgs.size() != sb->typeArgs.size())
                    return false;
                for (size_t i = 0; i < sa->typeArgs.size(); i++)
                {
                    if (!equals(sa->typeArgs[i], sb->typeArgs[i]))
                        return false;
                }
                return true;
            }
            case SemaTypeKind::SCHEMA:
            {
                auto sa = static_cast<SemaTypeSchema*>(a);
                auto sb = static_cast<SemaTypeSchema*>(b);
                if (sa->getName() != sb->getName())
                    return false;
                if (sa->typeArgs.size() != sb->typeArgs.size())
                    return false;
                for (size_t i = 0; i < sa->typeArgs.size(); i++)
                {
                    if (!equals(sa->typeArgs[i], sb->typeArgs[i]))
                        return false;
                }
                return true;
            }
            case SemaTypeKind::ENUM:
            case SemaTypeKind::GENERIC_PARAM:
                return a->getName() == b->getName();
            default:
                return false;
        }
    }

    bool SemaTypeRegistry::couldCastTo(SemaType* from, SemaType* to)
    {
        if (to == nullptr || from == nullptr)
            return false;
        if (to->isError() || from->isError())
            return true;
        if (equals(to, from))
            return true;
        if (numericWidening(to, from))
            return true;
        if (to->isSchema() && from->isClass())
        {
            auto* sc = static_cast<SemaTypeSchema*>(to);
            return SemaSatisfaction::satisfies(from, sc);
        }
        return false;
    }

    bool SemaTypeRegistry::mutuallyCastable(SemaType* a, SemaType* b)
    {
        return couldCastTo(a, b) || couldCastTo(b, a);
    }

    SemaType* SemaTypeRegistry::commonNumericType(SemaType* a, SemaType* b)
    {
        return numericWider(a, b);
    }

    String SemaTypeRegistry::describe(SemaType* t)
    {
        if (t == nullptr)
            return "<null>";

        switch (t->getKind())
        {
            case SemaTypeKind::FUNC:
            {
                auto f = static_cast<SemaTypeFunc*>(t);
                String s = "func(";
                for (size_t i = 0; i < f->params.size(); i++)
                {
                    if (i > 0) s += ", ";
                    s += describe(f->params[i]);
                }
                s += ") -> ";
                s += describe(f->ret);
                return s;
            }
            case SemaTypeKind::REF:
            {
                auto h = static_cast<SemaTypeHandle*>(t);
                return String::format("Ref<%s>", describe(h->element).cstr());
            }
            case SemaTypeKind::STRUCT:
            {
                auto s = static_cast<SemaTypeStruct*>(t);
                if (s->typeArgs.empty())
                    return s->getName();
                String r = s->getName();
                r += "<";
                for (size_t i = 0; i < s->typeArgs.size(); i++)
                {
                    if (i > 0) r += ", ";
                    r += describe(s->typeArgs[i]);
                }
                r += ">";
                return r;
            }
            case SemaTypeKind::CLASS:
            {
                auto s = static_cast<SemaTypeClass*>(t);
                if (s->typeArgs.empty())
                    return s->getName();
                String r = s->getName();
                r += "<";
                for (size_t i = 0; i < s->typeArgs.size(); i++)
                {
                    if (i > 0) r += ", ";
                    r += describe(s->typeArgs[i]);
                }
                r += ">";
                return r;
            }
            case SemaTypeKind::SCHEMA:
            {
                auto s = static_cast<SemaTypeSchema*>(t);
                if (s->typeArgs.empty())
                    return s->getName();
                String r = s->getName();
                r += "<";
                for (size_t i = 0; i < s->typeArgs.size(); i++)
                {
                    if (i > 0) r += ", ";
                    r += describe(s->typeArgs[i]);
                }
                r += ">";
                return r;
            }
            default:
                return t->getName();
        }
    }
}
