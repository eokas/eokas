#ifndef _EOKAS_SEMA_TYPE_BUILTIN_H_
#define _EOKAS_SEMA_TYPE_BUILTIN_H_

#include "SemaType.h"

namespace eokas
{
    /**
     * Shared integer operations (arithmetic, bitwise, To*, format / bits).
     * Leaf types `SemaTypeI8` … `SemaTypeU64` only differ by width / name.
     */
    class SemaTypeInteger : public SemaTypePrimitive
    {
    public:
        SemaTypeInteger(SemaPrimitiveKind prim, const String& name)
            : SemaTypePrimitive(prim, name)
        {}

        bool isInteger() const override { return true; }
        bool hasDefaultValue() const override { return true; }

        SemaType* lookupMember(const String& name, SemaTypeOpsContext& ctx) const override;
        bool satisfiesKernel(SemaTypeSchema* schema) const override;
        SemaType* checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
            SemaExprBinary* out, SemaTypeOpsContext& ctx) const override;
        SemaType* checkUnary(AstUnaryOper op, SemaExpr* operand,
            SemaExprUnary* out, SemaTypeOpsContext& ctx) const override;

        String toI8(const String& value) const override;
        String toI16(const String& value) const override;
        String toI32(const String& value) const override;
        String toI64(const String& value) const override;
        String toU8(const String& value) const override;
        String toU16(const String& value) const override;
        String toU32(const String& value) const override;
        String toU64(const String& value) const override;
        String toF32(const String& value) const override;
        String toF64(const String& value) const override;
        String toBool(const String& value) const override;
        String toString(const String& value) const override;
    };

    class SemaTypeFloat : public SemaTypePrimitive
    {
    public:
        SemaTypeFloat(SemaPrimitiveKind prim, const String& name)
            : SemaTypePrimitive(prim, name)
        {}

        bool isFloat() const override { return true; }
        bool hasDefaultValue() const override { return true; }

        SemaType* lookupMember(const String& name, SemaTypeOpsContext& ctx) const override;
        bool satisfiesKernel(SemaTypeSchema* schema) const override;
        SemaType* checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
            SemaExprBinary* out, SemaTypeOpsContext& ctx) const override;
        SemaType* checkUnary(AstUnaryOper op, SemaExpr* operand,
            SemaExprUnary* out, SemaTypeOpsContext& ctx) const override;

        String toI8(const String& value) const override;
        String toI16(const String& value) const override;
        String toI32(const String& value) const override;
        String toI64(const String& value) const override;
        String toU8(const String& value) const override;
        String toU16(const String& value) const override;
        String toU32(const String& value) const override;
        String toU64(const String& value) const override;
        String toF32(const String& value) const override;
        String toF64(const String& value) const override;
        String toString(const String& value) const override;
    };

    class SemaTypeVoid : public SemaTypePrimitive
    {
    public:
        SemaTypeVoid() : SemaTypePrimitive(SemaPrimitiveKind::PRIM_VOID, "void") {}

        bool isVoid() const override { return true; }
    };

    class SemaTypeBool : public SemaTypePrimitive
    {
    public:
        SemaTypeBool() : SemaTypePrimitive(SemaPrimitiveKind::PRIM_BOOL, "Bool") {}

        bool isBool() const override { return true; }
        bool hasDefaultValue() const override { return true; }

        SemaType* lookupMember(const String& name, SemaTypeOpsContext& ctx) const override;
        bool satisfiesKernel(SemaTypeSchema* schema) const override;
        SemaType* checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
            SemaExprBinary* out, SemaTypeOpsContext& ctx) const override;
        SemaType* checkUnary(AstUnaryOper op, SemaExpr* operand,
            SemaExprUnary* out, SemaTypeOpsContext& ctx) const override;

        String toI8(const String& value) const override;
        String toI16(const String& value) const override;
        String toI32(const String& value) const override;
        String toI64(const String& value) const override;
        String toU8(const String& value) const override;
        String toU16(const String& value) const override;
        String toU32(const String& value) const override;
        String toU64(const String& value) const override;
        String toString(const String& value) const override;
    };

    class SemaTypeChar : public SemaTypePrimitive
    {
    public:
        SemaTypeChar() : SemaTypePrimitive(SemaPrimitiveKind::PRIM_CHAR, "Char") {}

        bool isChar() const override { return true; }
        bool hasDefaultValue() const override { return true; }

        SemaType* lookupMember(const String& name, SemaTypeOpsContext& ctx) const override;
        bool satisfiesKernel(SemaTypeSchema* schema) const override;
        SemaType* checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
            SemaExprBinary* out, SemaTypeOpsContext& ctx) const override;

        String toI32(const String& value) const override;
        String toI64(const String& value) const override;
        String toU32(const String& value) const override;
        String toU64(const String& value) const override;
        String toString(const String& value) const override;
    };

    class SemaTypeString : public SemaTypePrimitive
    {
    public:
        SemaTypeString() : SemaTypePrimitive(SemaPrimitiveKind::PRIM_STRING, "String") {}

        bool isString() const override { return true; }
        bool hasDefaultValue() const override { return true; }

        SemaType* lookupMember(const String& name, SemaTypeOpsContext& ctx) const override;
        bool satisfiesKernel(SemaTypeSchema* schema) const override;
        SemaType* checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
            SemaExprBinary* out, SemaTypeOpsContext& ctx) const override;
    };

    class SemaTypeI8 final : public SemaTypeInteger
    {
    public:
        SemaTypeI8() : SemaTypeInteger(SemaPrimitiveKind::PRIM_I8, "I8") {}
    };

    class SemaTypeI16 final : public SemaTypeInteger
    {
    public:
        SemaTypeI16() : SemaTypeInteger(SemaPrimitiveKind::PRIM_I16, "I16") {}
    };

    class SemaTypeI32 final : public SemaTypeInteger
    {
    public:
        SemaTypeI32() : SemaTypeInteger(SemaPrimitiveKind::PRIM_I32, "I32") {}
    };

    class SemaTypeI64 final : public SemaTypeInteger
    {
    public:
        SemaTypeI64() : SemaTypeInteger(SemaPrimitiveKind::PRIM_I64, "I64") {}
    };

    class SemaTypeU8 final : public SemaTypeInteger
    {
    public:
        SemaTypeU8() : SemaTypeInteger(SemaPrimitiveKind::PRIM_U8, "U8") {}
    };

    class SemaTypeU16 final : public SemaTypeInteger
    {
    public:
        SemaTypeU16() : SemaTypeInteger(SemaPrimitiveKind::PRIM_U16, "U16") {}
    };

    class SemaTypeU32 final : public SemaTypeInteger
    {
    public:
        SemaTypeU32() : SemaTypeInteger(SemaPrimitiveKind::PRIM_U32, "U32") {}
    };

    class SemaTypeU64 final : public SemaTypeInteger
    {
    public:
        SemaTypeU64() : SemaTypeInteger(SemaPrimitiveKind::PRIM_U64, "U64") {}
    };

    class SemaTypeF32 final : public SemaTypeFloat
    {
    public:
        SemaTypeF32() : SemaTypeFloat(SemaPrimitiveKind::PRIM_F32, "F32") {}
    };

    class SemaTypeF64 final : public SemaTypeFloat
    {
    public:
        SemaTypeF64() : SemaTypeFloat(SemaPrimitiveKind::PRIM_F64, "F64") {}
    };

    class SemaTypeArray : public SemaTypeHandle
    {
    public:
        explicit SemaTypeArray(SemaType* element)
            : SemaTypeHandle(SemaTypeKind::ARRAY, "Array", element)
        {}

        bool hasDefaultValue() const override { return true; }

        SemaType* lookupMember(const String& name, SemaTypeOpsContext& ctx) const override;
        bool satisfiesKernel(SemaTypeSchema* schema) const override;
        SemaType* checkIndex(SemaExpr* index, SemaTypeOpsContext& ctx) const override;
    };

    class SemaTypeHeap : public SemaTypeHandle
    {
    public:
        explicit SemaTypeHeap(SemaType* element)
            : SemaTypeHandle(SemaTypeKind::HEAP, "Heap", element)
        {}

        SemaType* lookupMember(const String& name, SemaTypeOpsContext& ctx) const override;
    };

    class SemaTypeRef : public SemaTypeHandle
    {
    public:
        explicit SemaTypeRef(SemaType* element)
            : SemaTypeHandle(SemaTypeKind::REF, "Ref", element)
        {}

        bool hasDefaultValue() const override { return true; }

        SemaType* lookupMember(const String& name, SemaTypeOpsContext& ctx) const override;
    };

    // Creates Array<T> / Heap<T> / Ref<T> owned by `module`.
    SemaTypeHandle* SemaNewHandle(SemaModule* module, SemaTypeKind kind, SemaType* element);
}

#endif //_EOKAS_SEMA_TYPE_BUILTIN_H_
