
#ifndef _EOKAS_CPP_CODER_H_
#define _EOKAS_CPP_CODER_H_

#include "../ast/Ast.h"
#include <sstream>

namespace eokas
{
    /**
     * C++20 source code generator.
     *
     * Translates an eokas AST module into a single self-contained C++20
     * translation unit (a `.cpp` string). The generator is fully decoupled
     * from the omis / LLVM backend: it consumes `AstNodeModule*` directly.
     */
    class CppCoder
    {
    public:
        CppCoder() = default;
        ~CppCoder() = default;

        // Returns the generated C++20 source. On failure returns an empty
        // string and sets the error message (see `error()`).
        String generate(AstNodeModule* node);

        const String& error() const { return mError; }

    private:
        // ---- top-level ----
        bool genToplevel(AstNode* node);
        bool genStruct(AstNodeStructDef* node);
        bool genClass(AstNodeClassDef* node);
        bool genEnum(AstNodeEnumDef* node);
        bool genSchema(AstNodeSchemaDef* node);
        bool genMeta(AstNodeMetaDef* node);
        bool genGlobalSymbol(AstNodeSymbolDef* node);
        bool genNamedFunc(const String& name, AstNodeFuncDef* fn, bool asMain);

        // ---- types / operators ----
        String genType(AstNodeTypeRef* node);
        String mapBinary(AstBinaryOper op);
        String mapUnary(AstUnaryOper op);

        // ---- statements ----
        bool genStmt(AstNodeStmt* node);
        bool genBlock(AstNodeBlock* node);
        bool genSymbolDef(AstNodeSymbolDef* node);
        bool genAssign(AstNodeAssign* node);
        bool genReturn(AstNodeReturn* node);
        bool genIf(AstNodeIf* node);
        bool genFor(AstNodeFor* node);
        bool genWhile(AstNodeWhile* node);
        bool genSwitch(AstNodeSwitch* node);
        bool genInvoke(AstNodeInvoke* node);

        // Inline (no trailing newline / brace) statement form, used inside
        // `for(init; cond; step)` headers.
        String genStmtInline(AstNodeStmt* node);

        // ---- expressions ----
        String genExpr(AstNodeExpr* node);
        String genFuncLambda(AstNodeFuncDef* node);
        String genFuncRef(AstNodeFuncRef* node);
        String genObjectValue(AstNodeObjectValue* node);

        // ---- helpers ----
        String genFuncSignature(const String& name, AstNodeFuncDef* fn);
        bool genFuncBody(AstNodeFuncDef* fn);
        String genLiteralChar(u32_t c);
        String genLiteralString(const String& raw);
        void line(const String& s);
        void raw(const String& s);
        String indent() const;

    private:
        std::stringstream mOut;
        int mIndent = 0;
        String mError;
    };
}

#endif //_EOKAS_CPP_CODER_H_
