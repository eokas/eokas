#ifndef _EOKAS_CPP_BACKEND_H_
#define _EOKAS_CPP_BACKEND_H_

#include "../sema/SemaBackend.h"
#include "../sema/SemaModule.h"
#include <sstream>
#include <vector>

namespace eokas
{
    /**
     * C++20 source generator driven by the semantic model.
     *
     * Unlike the legacy AST-coupled coder, this backend consumes the fully typed
     * `SemaModule` produced by the sema layer: every expression already
     * carries its resolved type and operator dispatch, so generation is a
     * straightforward, decision-free translation.
     */
    class CppBackend : public SemaBackend
    {
    public:
        CppBackend() = default;
        ~CppBackend() override = default;

        String generate(SemaModule* module) override;
        String generateProgram(const std::vector<SemaModule*>& modules);
        const String& error() const override { return mError; }

    private:
        void emitPreamble();
        void emitRuntimeBegin();
        void emitRuntimeHelpers();
        void emitRuntimeEnd();
        void emitHostMain();
        bool emitCPrototypes(const std::vector<SemaModule*>& modules);
        bool emitCPrototype(SemaFunc* func);
        bool emitModule(SemaModule* module);

        // ---- declarations ----
        bool genDecl(SemaDecl* decl);
        bool genStruct(SemaTypeStruct* type);
        bool genClass(SemaTypeClass* type);
        bool genEnum(SemaTypeEnum* type);
        bool genSchema(SemaTypeSchema* type);
        bool genMeta(SemaMeta* meta);
        bool genGlobal(SemaStmtSymbolDef* sym);
        bool genFunc(SemaFunc* func);

        // ---- types ----
        String genType(SemaType* type);
        String genCType(SemaType* type, SemaCxxOrigin origin = SemaCxxOrigin::NONE);
        String genSchemaIfaceName(SemaTypeSchema* type);
        String coerceExpr(SemaExpr* expr, SemaType* dest);
        String genBuiltinTo(SemaType* source, SemaType* dest, const String& value);
        String genCoercedArg(SemaExpr* arg, SemaType* expected);
        String genFuncSignature(const String& name, SemaFunc* func, bool isMethod = false, bool isOverride = false);
        static SemaFunc* nativeFuncOf(SemaExpr* callee);
        String marshalNativeCall(SemaFunc* native, const String& call);
        String marshalNativeArg(SemaExpr* arg, SemaType* expected, SemaCxxOrigin origin);
        static SemaFunc* funcOf(SemaExpr* callee);
        bool genFuncBody(SemaFunc* func);

        // ---- statements ----
        bool genStmt(SemaStmt* stmt);
        bool genBlock(SemaStmtBlock* stmt);
        bool genSymbolDef(SemaStmtSymbolDef* stmt);
        bool genAssign(SemaStmtAssign* stmt);
        bool genReturn(SemaStmtReturn* stmt);
        bool genIf(SemaStmtIf* stmt);
        bool genFor(SemaStmtFor* stmt);
        bool genWhile(SemaStmtWhile* stmt);
        bool genSwitch(SemaStmtSwitch* stmt);
        bool genInvoke(SemaStmtInvoke* stmt);
        bool genDrop(SemaStmtDrop* stmt);
        String genStmtInline(SemaStmt* stmt);

        // ---- expressions ----
        String genExpr(SemaExpr* expr);
        String genMakeExpr(SemaExprMake* expr);
        String genFuncLambda(SemaFunc* func);
        String genFuncRef(SemaExprFuncRef* expr);
        String genPrimitiveMemberCall(SemaExprObjectRef* callee, SemaExprFuncRef* expr);
        String genHandleMemberCall(SemaExprObjectRef* callee, SemaExprFuncRef* expr);
        String genObjectValue(SemaExprObjectValue* expr);
        String genLiteralChar(u32_t c);
        String genLiteralString(const String& raw);

        // ---- operators ----
        static String mapBinary(AstBinaryOper op);
        static String mapUnary(AstUnaryOper op);
        static String cppIdent(const String& name);

        // ---- output ----
        void line(const String& s);
        void raw(const String& s);
        String indent() const;

    private:
        std::stringstream mOut;
        int mIndent = 0;
        int mTempSeq = 0;
        String mError = "";
        SemaModule* mModule = nullptr;
        bool mHasEntry = false;
    };
}

#endif //_EOKAS_CPP_BACKEND_H_
