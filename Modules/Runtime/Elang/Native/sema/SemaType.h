#ifndef _EOKAS_SEMA_TYPE_H_
#define _EOKAS_SEMA_TYPE_H_

#include "SemaHeader.h"
#include "SemaDiagnostics.h"
#include <initializer_list>
#include <map>
#include <vector>

namespace eokas
{
    /**
     * Services builtin type operations need from the analyzer (module factory,
     * canonical primitives, kernel schemas, diagnostics).
     */
    struct SemaTypeOpsContext
    {
        SemaModule* module = nullptr;
        SemaTypeRegistry* registry = nullptr;
        SemaBuiltins* builtins = nullptr;

        SemaDiagnostics& diagnostics() const;
        SemaTypeFunc* makeFuncType(SemaType* ret, const std::vector<SemaType*>& params) const;
        SemaTypeHandle* makeHandle(SemaTypeKind kind, SemaType* element) const;
        bool couldCastExpr(SemaExpr* from, SemaType* to) const;
        bool mutuallyCastable(SemaExpr* left, SemaExpr* right) const;
    };

    /**
     * Base of the semantic type model. Value positions resolve to a `SemaType`.
     * User `schema` (契约) is a value type whose static type is the schema and
     * whose payload is a class that Satisfies it (spec: 契约值类型).
     *
     * Builtin types override the virtual operations so the analyzer can ask
     * the type instead of switching on kind / primitive.
     */
    class SemaType
    {
    public:
        SemaType(SemaTypeKind kind, const String& name)
            : kind(kind), name(name)
        {}

        virtual ~SemaType() = default;

        SemaTypeKind getKind() const { return kind; }
        const String& getName() const { return name; }

        bool isPrimitive() const { return kind == SemaTypeKind::PRIMITIVE; }
        bool isFunc() const { return kind == SemaTypeKind::FUNC; }
        bool isStruct() const { return kind == SemaTypeKind::STRUCT; }
        bool isClass() const { return kind == SemaTypeKind::CLASS; }
        bool isEnum() const { return kind == SemaTypeKind::ENUM; }
        bool isSchema() const { return kind == SemaTypeKind::SCHEMA; }
        bool isRef() const { return kind == SemaTypeKind::REF; }
        bool isGenericParam() const { return kind == SemaTypeKind::GENERIC_PARAM; }
        bool isError() const { return kind == SemaTypeKind::ERROR_TYPE; }

        virtual bool isVoid() const { return false; }
        virtual bool isBool() const { return false; }
        virtual bool isChar() const { return false; }
        virtual bool isString() const { return false; }
        virtual bool isInteger() const { return false; }
        virtual bool isFloat() const { return false; }
        bool isNumeric() const { return this->isInteger() || this->isFloat(); }

        virtual SemaType* lookupMember(const String& name, SemaTypeOpsContext& ctx) const;
        virtual bool satisfiesKernel(SemaTypeSchema* schema) const;
        virtual bool hasDefaultValue() const;
        virtual SemaType* checkBinary(AstBinaryOper op, SemaExpr* lhs, SemaExpr* rhs,
            SemaExprBinary* out, SemaTypeOpsContext& ctx) const;
        virtual SemaType* checkUnary(AstUnaryOper op, SemaExpr* operand,
            SemaExprUnary* out, SemaTypeOpsContext& ctx) const;
        virtual SemaType* checkIndex(SemaExpr* index, SemaTypeOpsContext& ctx) const;

        virtual String toI8(const String& value) const { return ""; }
        virtual String toI16(const String& value) const { return ""; }
        virtual String toI32(const String& value) const { return ""; }
        virtual String toI64(const String& value) const { return ""; }
        virtual String toU8(const String& value) const { return ""; }
        virtual String toU16(const String& value) const { return ""; }
        virtual String toU32(const String& value) const { return ""; }
        virtual String toU64(const String& value) const { return ""; }
        virtual String toF32(const String& value) const { return ""; }
        virtual String toF64(const String& value) const { return ""; }
        virtual String toBool(const String& value) const { return ""; }
        virtual String toString(const String& value) const { return ""; }

    protected:
        SemaTypeKind kind;
        String name;
    };

    class SemaTypePrimitive : public SemaType
    {
    public:
        SemaTypePrimitive(SemaPrimitiveKind prim, const String& name)
            : SemaType(SemaTypeKind::PRIMITIVE, name), prim(prim)
        {}

        SemaPrimitiveKind prim;
    };

    class SemaTypeFunc : public SemaType
    {
    public:
        SemaTypeFunc(const String& name)
            : SemaType(SemaTypeKind::FUNC, name)
        {}

        SemaType* ret = nullptr;
        std::vector<SemaType*> params = {};
        std::vector<bool> paramVariable = {}; // parallel to params; true = `var`
        bool varg = false;
        std::vector<String> typeParams = {};
        std::vector<std::vector<SemaType*>> typeParamConstrains = {}; // Constrains list for T: S + R; empty if none
    };

    class SemaTypeStruct : public SemaType
    {
    public:
        struct Field
        {
            String name = "";
            SemaType* type = nullptr;
            SemaExpr* value = nullptr;
            bool isConst = false;
        };

        SemaTypeStruct(const String& name)
            : SemaType(SemaTypeKind::STRUCT, name)
        {}

        std::vector<String> typeParams = {};
        std::vector<SemaType*> typeArgs = {};
        std::vector<Field> fields = {};

        SemaTypeStruct* origin = nullptr;
        AstNodeStructDef* node = nullptr;

        const Field* getField(const String& name) const
        {
            for (const auto& f : fields)
            {
                if (f.name == name)
                    return &f;
            }
            return nullptr;
        }
    };

    class SemaTypeClass : public SemaType
    {
    public:
        struct Field
        {
            String name = "";
            SemaType* type = nullptr;
            SemaExpr* value = nullptr; // resolved default value (optional)
            bool isConst = false;
        };

        SemaTypeClass(const String& name)
            : SemaType(SemaTypeKind::CLASS, name)
        {}

        std::vector<String> typeParams = {};        // for a generic template
        std::vector<SemaType*> typeArgs = {};     // for an instantiation
        std::vector<Field> fields = {};
        std::vector<SemaFunc*> methods = {};
        std::vector<SemaTypeSchema*> schemas = {}; // 契约遵循子句

        SemaTypeClass* origin = nullptr; // template, if this is a closed instance
        AstNodeClassDef* node = nullptr;

        const Field* getField(const String& name) const
        {
            for (const auto& f : fields)
            {
                if (f.name == name)
                    return &f;
            }
            return nullptr;
        }
    };

    class SemaTypeEnum : public SemaType
    {
    public:
        SemaTypeEnum(const String& name)
            : SemaType(SemaTypeKind::ENUM, name)
        {}

        std::vector<std::pair<String, i32_t>> members = {};

        bool hasMember(const String& name) const
        {
            for (const auto& m : members)
            {
                if (m.first == name)
                    return true;
            }
            return false;
        }
    };

    class SemaTypeSchema : public SemaType
    {
    public:
        struct Member
        {
            String name = "";
            SemaType* type = nullptr;
            bool isFunc = false;
            bool isConst = false;
        };

        struct Method
        {
            String name = "";
            SemaTypeFunc* type = nullptr;
        };

        SemaTypeSchema(const String& name)
            : SemaType(SemaTypeKind::SCHEMA, name)
        {}

        std::vector<String> typeParams = {};
        std::vector<SemaType*> typeArgs = {};
        SemaTypeSchema* origin = nullptr;
        std::vector<SemaTypeSchema*> bases = {};
        std::vector<Member> members = {};
        std::vector<Method> methods = {};
        std::vector<Method> effective = {}; // 有效方法集
        bool effectiveReady = false;
        int walkState = 0; // 0 none, 1 visiting (cycle), 2 done
        bool isKernel = false; // bound from eokas.kernel operator schemas

        AstNodeSchemaDef* node = nullptr;

        const Member* getMember(const String& name) const
        {
            for (const auto& m : members)
            {
                if (m.name == name)
                    return &m;
            }
            for (auto* base : bases)
            {
                if (base != nullptr)
                {
                    const Member* m = base->getMember(name);
                    if (m != nullptr)
                        return m;
                }
            }
            return nullptr;
        }
    };

    // built-in Ref<T>
    class SemaTypeHandle : public SemaType
    {
    public:
        SemaTypeHandle(SemaTypeKind kind, const String& name, SemaType* element)
            : SemaType(kind, name), element(element)
        {}

        SemaType* element = nullptr;
    };

    class SemaTypeGenericParam : public SemaType
    {
    public:
        SemaTypeGenericParam(const String& name)
            : SemaType(SemaTypeKind::GENERIC_PARAM, name)
        {}

        /** Non-empty when this param was declared as `Name: SchemaList`. */
        std::vector<SemaTypeSchema*> constrains = {};
    };

    /**
     * Owns the canonical primitive types and provides structural type equality
     * plus assignability rules. Composite types (class / enum / schema / func /
     * handle / generic-param) are created and owned by the module that declares
     * them; this registry only manages the shared primitives.
     */
    class SemaTypeRegistry
    {
    public:
        SemaTypeRegistry();
        ~SemaTypeRegistry();

        SemaTypePrimitive* typeVoid() const { return primVoid; }
        SemaTypePrimitive* typeBool() const { return primBool; }
        SemaTypePrimitive* typeChar() const { return primChar; }
        SemaTypePrimitive* typeString() const { return primString; }
        SemaTypePrimitive* typeI8() const { return primI8; }
        SemaTypePrimitive* typeI16() const { return primI16; }
        SemaTypePrimitive* typeI32() const { return primI32; }
        SemaTypePrimitive* typeI64() const { return primI64; }
        SemaTypePrimitive* typeU8() const { return primU8; }
        SemaTypePrimitive* typeU16() const { return primU16; }
        SemaTypePrimitive* typeU32() const { return primU32; }
        SemaTypePrimitive* typeU64() const { return primU64; }
        SemaTypePrimitive* typeF32() const { return primF32; }
        SemaTypePrimitive* typeF64() const { return primF64; }
        SemaType* typeError() const { return errorType; }

        // Returns the primitive whose name matches, or nullptr.
        SemaTypePrimitive* getPrimitive(const String& name) const;

        // Canonical primitive types in inject order (void, Bool, Char, ...).
        const std::vector<SemaTypePrimitive*>& primitives() const { return primList; }

        // Structural / nominal type equality (ignores generic template names).
        // Spec: 类型相同（签名、相同整数运算等）；不是值相容。
        static bool equals(SemaType* a, SemaType* b);

        // Whether a value of type `from` may flow into a slot of type `to` per spec
        // 类型相容: equals, I/U/F narrow-to-wide widening, class -> schema
        // when the class Satisfies the schema; not schema -> class.
        static bool couldCastTo(SemaType* from, SemaType* to);

        // Spec 类型相容，双向（如 == 操作数）。
        static bool mutuallyCastable(SemaType* a, SemaType* b);

        // Wider of two primitive numeric types in the same I/U/F family, or nullptr.
        static SemaType* commonNumericType(SemaType* a, SemaType* b);

        // Human readable type name (for diagnostics).
        static String describe(SemaType* t);

    private:
        SemaTypePrimitive* primVoid;
        SemaTypePrimitive* primBool;
        SemaTypePrimitive* primChar;
        SemaTypePrimitive* primString;
        SemaTypePrimitive* primI8;
        SemaTypePrimitive* primI16;
        SemaTypePrimitive* primI32;
        SemaTypePrimitive* primI64;
        SemaTypePrimitive* primU8;
        SemaTypePrimitive* primU16;
        SemaTypePrimitive* primU32;
        SemaTypePrimitive* primU64;
        SemaTypePrimitive* primF32;
        SemaTypePrimitive* primF64;
        SemaType* errorType;

        std::vector<SemaType*> owned = {};
        std::vector<SemaTypePrimitive*> primList = {};
        std::map<String, SemaTypePrimitive*> primByName = {};

        void addPrimitive(SemaTypePrimitive* type, std::initializer_list<const char*> aliases);
    };
}

#endif //_EOKAS_SEMA_TYPE_H_
