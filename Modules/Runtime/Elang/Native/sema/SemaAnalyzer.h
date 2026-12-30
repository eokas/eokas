#ifndef _EOKAS_SEMA_ANALYZER_H_
#define _EOKAS_SEMA_ANALYZER_H_

#include "SemaHeader.h"
#include "SemaModule.h"
#include "SemaBuiltins.h"
#include <map>

namespace eokas
{
    /**
     * The semantic analyzer. Works on a single module at a time: it consumes an
     * `AstNodeModule`, resolves symbols / scopes / types, performs full type
     * checking, inference and generic-instantiation recording, and produces a
     * self-contained `SemaModule`. Imports are resolved against modules that
     * were analyzed earlier and registered in the `SemaProgram`.
     */
    class SemaAnalyzer
    {
    public:
        explicit SemaAnalyzer(SemaProgram* program);
        ~SemaAnalyzer() = default;

        // Analyzes one module (or merges a fragment into an existing module when
        // `merge` is true). Returns the analyzed module on success, or nullptr
        // if it contained errors (the module is still registered in the program
        // for diagnostic aggregation).
        SemaModule* analyze(AstNodeModule* node, bool merge = false);

    private:
        // ---- passes ----
        void resolveImports(AstNodeModule* node);
        void collectDecls(AstNodeModule* node);
        void completeTypes();
        void analyzeGlobals();
        void analyzeFuncs();
        void buildToplevels(AstNodeModule* node);
        void collectExports(AstNodeModule* node);

        // ---- type resolution ----
        SemaType* resolveType(AstNodeTypeRef* node, SemaScope* scope);
        SemaType* resolveReturnType(AstNodeTypeRef* node, SemaScope* scope);
        SemaType* resolveHandleType(const String& name, SemaTypeKind kind, AstNodeTypeRef* node, SemaScope* scope);
        SemaTypeStruct* instantiateStruct(SemaTypeStruct* tpl, const std::vector<SemaType*>& args, SemaScope* scope);
        SemaTypeClass* instantiateClass(SemaTypeClass* tpl, const std::vector<SemaType*>& args, SemaScope* scope);
        SemaType* selfClassType(SemaTypeClass* type, SemaScope* scope);
        SemaTypeSchema* instantiateSchema(SemaTypeSchema* tpl, const std::vector<SemaType*>& args, SemaScope* scope);
        SemaTypeFunc* instantiateFuncType(SemaTypeFunc* tpl, const std::vector<SemaType*>& args, SemaScope* scope);

        // ---- declarations ----
        void completeStruct(SemaTypeStruct* type);
        void completeClass(SemaTypeClass* type);
        void completeSchema(SemaTypeSchema* type);
        void completeSchemaBases(SemaTypeSchema* type);
        void finalizeSchema(SemaTypeSchema* type);
        void computeSchemaEffective(SemaTypeSchema* type);
        void checkClassSatisfies(SemaTypeClass* type);
        void checkTypeArgConstrains(const String& context, const std::vector<AstNodeGenericDef*>& defs,
            const std::vector<SemaType*>& args, SemaScope* scope);
        void checkConstrain(const String& context, const String& paramName, SemaType* arg, SemaType* schema);
        SemaFunc* analyzeFuncSignature(AstNodeFuncDef* node, const String& name, SemaScope* scope);
        void analyzeFuncBody(SemaFunc* func);
        bool matchesEntrySignature(SemaFunc* func) const;
        void applyEntryFunction(SemaFunc* func);

        // ---- statements ----
        SemaStmt* analyzeStmt(AstNodeStmt* node, SemaScope* scope);
        SemaStmtBlock* analyzeBlock(AstNodeBlock* node, SemaScope* scope, bool ownScope);
        SemaStmt* analyzeSymbolDef(AstNodeSymbolDef* node, SemaScope* scope);
        SemaStmt* analyzeAssign(AstNodeAssign* node, SemaScope* scope);
        SemaStmt* analyzeReturn(AstNodeReturn* node, SemaScope* scope);
        SemaStmt* analyzeIf(AstNodeIf* node, SemaScope* scope);
        SemaStmt* analyzeFor(AstNodeFor* node, SemaScope* scope);
        SemaStmt* analyzeWhile(AstNodeWhile* node, SemaScope* scope);
        SemaStmt* analyzeSwitch(AstNodeSwitch* node, SemaScope* scope);
        SemaStmt* analyzeInvoke(AstNodeInvoke* node, SemaScope* scope);
        SemaStmt* analyzeDropStmt(AstNodeDropStmt* node, SemaScope* scope);

        // ---- expressions ----
        SemaExpr* analyzeExpr(AstNodeExpr* node, SemaScope* scope);
        SemaExpr* analyzeTrinary(AstNodeExprTrinary* node, SemaScope* scope);
        SemaExpr* analyzeBinary(AstNodeExprBinary* node, SemaScope* scope);
        SemaExpr* analyzeUnary(AstNodeExprUnary* node, SemaScope* scope);
        SemaExpr* analyzeSymbolRef(AstNodeSymbolRef* node, SemaScope* scope);
        SemaExpr* analyzeFuncRef(AstNodeFuncRef* node, SemaScope* scope);
        SemaExpr* analyzeFuncDef(AstNodeFuncDef* node, SemaScope* scope);
        SemaExpr* analyzeArrayRef(AstNodeArrayRef* node, SemaScope* scope);
        SemaExpr* analyzeArrayValue(AstNodeArrayValue* node, SemaScope* scope);
        SemaExpr* analyzeObjectValue(AstNodeObjectValue* node, SemaScope* scope);
        SemaExpr* analyzeObjectRef(AstNodeObjectRef* node, SemaScope* scope);
        SemaExpr* analyzeMakeExpr(AstNodeMakeExpr* node, SemaScope* scope);

        // ---- compile-time constants (see SemaConstEval.cpp) ----
        bool isConstValSymbol(SemaValueSymbol* sym) const;
        bool isConstantExpr(SemaExpr* expr, SemaScope* scope);

        // ---- operator typing ----
        SemaType* checkBinaryOp(AstNodeExprBinary* ast, SemaExprBinary* out);
        SemaType* checkUnaryOp(AstNodeExprUnary* ast, SemaExprUnary* out);

        // ---- helpers ----
        SemaExpr* errorExpr();
        bool expectBool(SemaExpr* expr, const String& context);
        bool isSchemaType(SemaType* t) const;
        SemaType* substituteType(SemaType* t, const std::map<String, SemaType*>& binding);
        // Match paramType (may contain T) against argType; write T -> concrete into binding.
        bool inferGenericBinding(SemaType* paramType, SemaType* argType, std::map<String, SemaType*>& binding);
        bool hasDefaultValue(SemaType* t);
        // Whether `from` may flow into type `to`, including numeric literal width
        // flexibility (AST literals carry no explicit I/U/F width).
        bool couldCastTo(SemaExpr* from, SemaType* to);
        // Directed contexts only. couldCastTo stays free of To*, so == / [] do not
        // pick up cross-family or toString conversions.
        bool couldConvertTo(SemaExpr* from, SemaType* to);
        bool satisfiesToStar(SemaType* from, SemaType* to) const;
        static bool isIntLiteral(SemaExpr* expr);
        static bool isFloatLiteral(SemaExpr* expr);
        static bool isPlaceExpr(SemaExpr* expr);
        bool isMutablePlace(SemaExpr* expr) const;
        void checkFieldWrite(SemaExpr* left, SemaScope* scope);

        // == / ordering: mutuallyCastable on static types, or literal adapt to peer.
        bool operandsMutuallyCastable(SemaExpr* left, SemaExpr* right);
        String mangleInstance(const String& base, const std::vector<SemaType*>& args);

        void bindGenericParams(SemaScope* scope, const std::vector<String>& names);
        void bindGenericConstrains(SemaScope* scope, const std::vector<AstNodeGenericDef*>& defs);
        std::vector<SemaType*> resolveConstrainList(AstNodeGenericDef* gd, SemaScope* scope);
        SemaTypeSymbol* addTypeSymbol(SemaScope* scope, const String& name, SemaType* type, const char* noun);
        SemaValueSymbol* addValueSymbol(SemaScope* scope, const String& name, bool mutability, AstNode* decl);
        SemaDecl* pushToplevel(SemaDeclKind kind);
        SemaTypeOpsContext opsContext() const;

        static void attachSourceMap(SemaExpr* out, const AstNode* node)
        {
            if (out != nullptr && node != nullptr)
                out->sourceMap = node->sourceMap;
        }

        static void attachSourceMap(SemaStmt* out, const AstNode* node)
        {
            if (out != nullptr && node != nullptr)
                out->sourceMap = node->sourceMap;
        }

    private:
        SemaProgram* program;
        SemaModule* module = nullptr;
        SemaTypeRegistry* registry = nullptr;
        SemaBuiltins* builtins = nullptr;

        // analysis context
        SemaFunc* activeFunc = nullptr;
        SemaType* currentReturnType = nullptr;
        int loopDepth = 0;
        int switchDepth = 0;

        // node -> result maps (used to preserve declaration order in buildToplevels)
        std::map<AstNode*, SemaType*> typeByNode = {};
        std::map<AstNode*, SemaFunc*> funcByNode = {};
        std::map<AstNode*, SemaStmtSymbolDef*> globalByNode = {};
        std::map<AstNode*, SemaMeta*> metaByNode = {};

        // completion work lists
        std::vector<SemaTypeStruct*> structsToComplete = {};
        std::vector<SemaTypeClass*> classesToComplete = {};
        std::vector<SemaTypeSchema*> schemasToComplete = {};
        std::vector<std::pair<AstNodeFuncDef*, String>> pendingFuncs = {};
        std::vector<AstNodeSymbolDef*> pendingGlobals = {};
        std::vector<AstNodeMetaDef*> pendingMetas = {};
        std::vector<AstNodeProcDef*> pendingProcs = {};
        std::vector<SemaFunc*> pendingMethods = {};
    };
}

#endif //_EOKAS_SEMA_ANALYZER_H_
