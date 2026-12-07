#include "SemaType.h"
#include "SemaSatisfaction.h"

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

    bool SemaType::isVoid() const
    {
        if (kind != SemaTypeKind::PRIMITIVE)
            return false;
        return static_cast<const SemaTypePrimitive*>(this)->prim == SemaPrimitiveKind::PRIM_VOID;
    }

    bool SemaType::isBool() const
    {
        if (kind != SemaTypeKind::PRIMITIVE)
            return false;
        return static_cast<const SemaTypePrimitive*>(this)->prim == SemaPrimitiveKind::PRIM_BOOL;
    }

    bool SemaType::isString() const
    {
        if (kind != SemaTypeKind::PRIMITIVE)
            return false;
        return static_cast<const SemaTypePrimitive*>(this)->prim == SemaPrimitiveKind::PRIM_STRING;
    }

    bool SemaType::isInteger() const
    {
        if (kind != SemaTypeKind::PRIMITIVE)
            return false;
        switch (static_cast<const SemaTypePrimitive*>(this)->prim)
        {
            case SemaPrimitiveKind::PRIM_I8:
            case SemaPrimitiveKind::PRIM_I16:
            case SemaPrimitiveKind::PRIM_I32:
            case SemaPrimitiveKind::PRIM_I64:
            case SemaPrimitiveKind::PRIM_U8:
            case SemaPrimitiveKind::PRIM_U16:
            case SemaPrimitiveKind::PRIM_U32:
            case SemaPrimitiveKind::PRIM_U64:
                return true;
            default:
                return false;
        }
    }

    bool SemaType::isFloat() const
    {
        if (kind != SemaTypeKind::PRIMITIVE)
            return false;
        auto p = static_cast<const SemaTypePrimitive*>(this)->prim;
        return p == SemaPrimitiveKind::PRIM_F32 || p == SemaPrimitiveKind::PRIM_F64;
    }

    bool SemaType::isNumeric() const
    {
        return this->isInteger() || this->isFloat();
    }

    /*
    ============================================================================
    ==== registry
    ============================================================================
    */
    SemaTypeRegistry::SemaTypeRegistry()
    {
        primVoid = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_VOID, "void");
        primBool = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_BOOL, "Bool");
        primString = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_STRING, "String");
        primI8 = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_I8, "I8");
        primI16 = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_I16, "I16");
        primI32 = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_I32, "I32");
        primI64 = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_I64, "I64");
        primU8 = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_U8, "U8");
        primU16 = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_U16, "U16");
        primU32 = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_U32, "U32");
        primU64 = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_U64, "U64");
        primF32 = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_F32, "F32");
        primF64 = new SemaTypePrimitive(SemaPrimitiveKind::PRIM_F64, "F64");
        errorType = new SemaType(SemaTypeKind::ERROR_TYPE, "<error>");

        owned = {
            primVoid, primBool, primString,
            primI8, primI16, primI32, primI64,
            primU8, primU16, primU32, primU64,
            primF32, primF64, errorType,
        };
    }

    SemaTypeRegistry::~SemaTypeRegistry()
    {
        _DeleteList(owned);
    }

    SemaTypePrimitive* SemaTypeRegistry::getPrimitive(const String& name) const
    {
        if (name == "void") return primVoid;
        if (name == "bool" || name == "Bool") return primBool;
        if (name == "String") return primString;
        if (name == "i8" || name == "I8") return primI8;
        if (name == "i16" || name == "I16") return primI16;
        if (name == "i32" || name == "I32") return primI32;
        if (name == "i64" || name == "I64") return primI64;
        if (name == "u8" || name == "U8") return primU8;
        if (name == "u16" || name == "U16") return primU16;
        if (name == "u32" || name == "U32") return primU32;
        if (name == "u64" || name == "U64") return primU64;
        if (name == "f32" || name == "F32") return primF32;
        if (name == "f64" || name == "F64") return primF64;
        return nullptr;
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
            case SemaTypeKind::ARRAY:
            case SemaTypeKind::HEAP:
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
        if (to->isSchema() && from->isStruct())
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
            case SemaTypeKind::ARRAY:
            {
                auto h = static_cast<SemaTypeHandle*>(t);
                return String::format("Array<%s>", describe(h->element).cstr());
            }
            case SemaTypeKind::HEAP:
            {
                auto h = static_cast<SemaTypeHandle*>(t);
                return String::format("Heap<%s>", describe(h->element).cstr());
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
