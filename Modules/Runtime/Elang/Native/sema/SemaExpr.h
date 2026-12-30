#ifndef _EOKAS_SEMA_EXPR_H_
#define _EOKAS_SEMA_EXPR_H_

#include "SemaHeader.h"

namespace eokas
{
    // How an operator was resolved during analysis.
    enum class SemaOperDispatch
    {
        BUILTIN,        // primitive / built-in operator semantics
        SCHEMA_METHOD,  // dispatched to a struct member (UFCS Schema method)
    };

    /**
     * Base of the typed expression model. Every node carries its resolved result
     * `type`; backends never need to re-run type analysis.
     */
    struct SemaExpr
    {
        SemaExprKind kind;
        SemaType* type = nullptr; // result type
        SourceMap sourceMap = {};

        explicit SemaExpr(SemaExprKind kind)
            : kind(kind)
        {}

        virtual ~SemaExpr() = default;
    };

    struct SemaExprTrinary : public SemaExpr
    {
        SemaExpr* cond = nullptr;
        SemaExpr* branchTrue = nullptr;
        SemaExpr* branchFalse = nullptr;

        SemaExprTrinary() : SemaExpr(SemaExprKind::TRINARY) {}
    };

    struct SemaExprBinary : public SemaExpr
    {
        AstBinaryOper op = AstBinaryOper::UNKNOWN;
        SemaExpr* left = nullptr;
        SemaExpr* right = nullptr;
        SemaOperDispatch dispatch = SemaOperDispatch::BUILTIN;
        String schemaMethod = ""; // when dispatch == SCHEMA_METHOD

        SemaExprBinary() : SemaExpr(SemaExprKind::BINARY) {}
    };

    struct SemaExprUnary : public SemaExpr
    {
        AstUnaryOper op = AstUnaryOper::UNKNOWN;
        SemaExpr* operand = nullptr;
        SemaOperDispatch dispatch = SemaOperDispatch::BUILTIN;
        String schemaMethod = "";

        SemaExprUnary() : SemaExpr(SemaExprKind::UNARY) {}
    };

    struct SemaExprLiteralInt : public SemaExpr
    {
        i64_t value = 0;
        SemaExprLiteralInt() : SemaExpr(SemaExprKind::LITERAL_INT) {}
    };

    struct SemaExprLiteralFloat : public SemaExpr
    {
        f64_t value = 0;
        SemaExprLiteralFloat() : SemaExpr(SemaExprKind::LITERAL_FLOAT) {}
    };

    struct SemaExprLiteralBool : public SemaExpr
    {
        bool value = false;
        SemaExprLiteralBool() : SemaExpr(SemaExprKind::LITERAL_BOOL) {}
    };

    struct SemaExprLiteralChar : public SemaExpr
    {
        u32_t value = 0;
        SemaExprLiteralChar() : SemaExpr(SemaExprKind::LITERAL_CHAR) {}
    };

    struct SemaExprLiteralString : public SemaExpr
    {
        String value = "";
        SemaExprLiteralString() : SemaExpr(SemaExprKind::LITERAL_STRING) {}
    };

    struct SemaExprSymbolRef : public SemaExpr
    {
        String name = "";
        SemaValueSymbol* symbol = nullptr;
        SemaExprSymbolRef() : SemaExpr(SemaExprKind::SYMBOL_REF) {}
    };

    struct SemaExprFuncRef : public SemaExpr
    {
        SemaExpr* callee = nullptr;
        std::vector<SemaType*> typeArgs = {};
        std::vector<SemaExpr*> args = {};
        std::vector<SemaType*> resolvedParams = {};
        SemaExprFuncRef() : SemaExpr(SemaExprKind::FUNC_REF) {}
    };

    struct SemaExprFuncDef : public SemaExpr
    {
        SemaFunc* func = nullptr; // lambda / function value
        SemaExprFuncDef() : SemaExpr(SemaExprKind::FUNC_DEF) {}
    };

    struct SemaExprArrayRef : public SemaExpr
    {
        SemaExpr* obj = nullptr;
        SemaExpr* key = nullptr;
        SemaExprArrayRef() : SemaExpr(SemaExprKind::ARRAY_REF) {}
    };

    struct SemaExprArrayValue : public SemaExpr
    {
        std::vector<SemaExpr*> elements = {};
        SemaExprArrayValue() : SemaExpr(SemaExprKind::ARRAY_VALUE) {}
    };

    struct SemaExprObjectValue : public SemaExpr
    {
        // The struct type being constructed (resolved). `members` preserves
        // source order of the provided fields.
        std::vector<std::pair<String, SemaExpr*>> members = {};
        SemaExprObjectValue() : SemaExpr(SemaExprKind::OBJECT_VALUE) {}
    };

    struct SemaExprObjectRef : public SemaExpr
    {
        SemaExpr* obj = nullptr;
        String key = "";
        SemaExprObjectRef() : SemaExpr(SemaExprKind::OBJECT_REF) {}
    };

    struct SemaExprMake : public SemaExpr
    {
        SemaType* elementType = nullptr;
        SemaExpr* count = nullptr;
        std::vector<SemaExpr*> inits = {};
        SemaExprMake() : SemaExpr(SemaExprKind::MAKE) {}
    };

    struct SemaExprError : public SemaExpr
    {
        SemaExprError() : SemaExpr(SemaExprKind::ERROR_EXPR) {}
    };

    /**
     * A function (named top-level function, member method, or anonymous lambda).
     * Holds resolved parameter types, return type, body statements and its own
     * scope.
     */
    struct SemaFunc
    {
        struct Param
        {
            String name = "";
            SemaType* type = nullptr;
            bool variable = false;
            SemaCxxOrigin cxxOrigin = SemaCxxOrigin::NONE;
        };

        String name = "";
        SemaTypeFunc* type = nullptr;  // resolved function type
        SemaType* ret = nullptr;
        SemaCxxOrigin retCxxOrigin = SemaCxxOrigin::NONE;
        std::vector<Param> params = {};
        std::vector<String> typeParams = {};
        std::vector<SemaStmt*> body = {};
        SemaScope* scope = nullptr;
        bool isMain = false;
        bool externC = false;
        bool isIntrinsic = false; // reserved for compiler-provided func bodies
        AstNodeFuncDef* node = nullptr;
    };
}

#endif //_EOKAS_SEMA_EXPR_H_
