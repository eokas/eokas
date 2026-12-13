#ifndef _EOKAS_SEMA_HEADER_H_
#define _EOKAS_SEMA_HEADER_H_

#include <Base/Main.h>
#include <utility>
#include "../ast/Ast.h"

namespace eokas
{
    /*
     * The semantic analysis layer ("sema") is a fully self-contained pipeline
     * stage that sits between the parser and the code generators. It consumes an
     * `AstNodeModule` and produces a typed semantic model (types, symbols,
     * scopes, typed expressions / statements) which one or more backends can
     * translate into target code.
     *
     * This layer does NOT depend on the `omis` or the legacy AST-coupled cpp
     * coder. Its only inputs are the AST (`ast/*`) and the base library.
     */

    // ---- kinds ----
    enum class SemaTypeKind
    {
        PRIMITIVE,      // I8..U64, F32, F64, Bool, Char, void, String
        FUNC,           // function type
        STRUCT,         // value-type aggregate
        ENUM,           // nominal enumeration
        SCHEMA,         // 契约: value type whose payload Satisfies the schema
        ARRAY,          // built-in Array<T>
        HEAP,           // built-in Heap<T>
        REF,            // built-in Ref<T>
        GENERIC_PARAM,  // a type parameter (T) inside a generic definition
        ERROR_TYPE,     // error-recovery placeholder
    };

    enum class SemaPrimitiveKind
    {
        PRIM_VOID, PRIM_BOOL, PRIM_CHAR, PRIM_STRING,
        PRIM_I8, PRIM_I16, PRIM_I32, PRIM_I64,
        PRIM_U8, PRIM_U16, PRIM_U32, PRIM_U64,
        PRIM_F32, PRIM_F64,
    };

    enum class SemaExprKind
    {
        TRINARY, BINARY, UNARY,
        LITERAL_INT, LITERAL_FLOAT, LITERAL_BOOL, LITERAL_CHAR, LITERAL_STRING,
        SYMBOL_REF, FUNC_REF, FUNC_DEF,
        ARRAY_VALUE, ARRAY_REF, OBJECT_VALUE, OBJECT_REF,
        ERROR_EXPR,
    };

    enum class SemaStmtKind
    {
        BLOCK, SYMBOL_DEF, ASSIGN, RETURN,
        IF, FOR, WHILE, SWITCH, BREAK, CONTINUE, INVOKE,
    };

    enum class SemaDeclKind
    {
        STRUCT, ENUM, SCHEMA, META, FUNC, SYMBOL,
    };

    enum class SemaScopeKind
    {
        MODULE, FUNCTION, BLOCK, STRUCT,
    };

    // C / C++ header origin of a native String parameter or return.
    // Eokas type is always String; lowering follows this origin.
    enum class SemaCxxOrigin
    {
        NONE,
        CONST_CHAR_PTR,
        STD_STRING,
        CONST_STD_STRING,
        CONST_STD_STRING_REF,
        C_PTR,          // T* mapped to Ref<T>
        C_CONST_PTR,    // const T* mapped to Ref<T>
        VOID_PTR,       // void* mapped to Ref<U8>
    };

    enum class SemaDiagnosticLevel
    {
        INFO, WARNING, SEVERE,
    };

    // ---- forward declarations ----
    struct SemaDiagnostic;
    class SemaDiagnostics;

    class SemaType;
    class SemaTypePrimitive;
    class SemaTypeInteger;
    class SemaTypeFloat;
    class SemaTypeVoid;
    class SemaTypeBool;
    class SemaTypeChar;
    class SemaTypeString;
    class SemaTypeI8;
    class SemaTypeI16;
    class SemaTypeI32;
    class SemaTypeI64;
    class SemaTypeU8;
    class SemaTypeU16;
    class SemaTypeU32;
    class SemaTypeU64;
    class SemaTypeF32;
    class SemaTypeF64;
    class SemaTypeFunc;
    class SemaTypeStruct;
    class SemaTypeEnum;
    class SemaTypeSchema;
    class SemaTypeHandle;
    class SemaTypeArray;
    class SemaTypeHeap;
    class SemaTypeRef;
    class SemaTypeGenericParam;
    class SemaBuiltins;
    class SemaTypeRegistry;

    struct SemaValueSymbol;
    struct SemaTypeSymbol;
    class SemaScope;

    struct SemaExpr;
    struct SemaExprBinary;
    struct SemaExprUnary;
    struct SemaExprFuncRef;
    struct SemaStmt;
    struct SemaStmtSymbolDef;
    struct SemaFunc;
    struct SemaMeta;
    struct SemaDecl;

    class SemaModule;
    class SemaProgram;
    class SemaAnalyzer;
    class SemaBackend;
}

#endif //_EOKAS_SEMA_HEADER_H_
