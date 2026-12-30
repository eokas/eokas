#ifndef _EOKAS_SEMA_STMT_H_
#define _EOKAS_SEMA_STMT_H_

#include "SemaHeader.h"

namespace eokas
{
    /**
     * Base of the typed statement model. Statements reference resolved
     * sub-expressions / sub-statements and the scope they belong to.
     */
    struct SemaStmt
    {
        SemaStmtKind kind;
        SourceMap sourceMap = {};

        explicit SemaStmt(SemaStmtKind kind)
            : kind(kind)
        {}

        virtual ~SemaStmt() = default;
    };

    struct SemaStmtBlock : public SemaStmt
    {
        std::vector<SemaStmt*> stmts = {};
        SemaScope* scope = nullptr;
        SemaStmtBlock() : SemaStmt(SemaStmtKind::BLOCK) {}
    };

    struct SemaStmtSymbolDef : public SemaStmt
    {
        String name = "";
        SemaType* type = nullptr; // resolved declared/inferred type
        SemaExpr* value = nullptr;
        bool mutability = false;     // true for `var`
        SemaStmtSymbolDef() : SemaStmt(SemaStmtKind::SYMBOL_DEF) {}
    };

    struct SemaStmtAssign : public SemaStmt
    {
        SemaExpr* left = nullptr;
        SemaExpr* right = nullptr;
        SemaStmtAssign() : SemaStmt(SemaStmtKind::ASSIGN) {}
    };

    struct SemaStmtReturn : public SemaStmt
    {
        SemaExpr* value = nullptr;
        SemaType* expectedType = nullptr;
        SemaStmtReturn() : SemaStmt(SemaStmtKind::RETURN) {}
    };

    struct SemaStmtIf : public SemaStmt
    {
        SemaExpr* cond = nullptr;
        SemaStmt* branchTrue = nullptr;
        SemaStmt* branchFalse = nullptr;
        SemaStmtIf() : SemaStmt(SemaStmtKind::IF) {}
    };

    struct SemaStmtFor : public SemaStmt
    {
        SemaStmt* init = nullptr;
        SemaExpr* cond = nullptr;
        SemaStmt* step = nullptr;
        SemaStmt* body = nullptr;
        SemaScope* scope = nullptr;
        SemaStmtFor() : SemaStmt(SemaStmtKind::FOR) {}
    };

    struct SemaStmtWhile : public SemaStmt
    {
        SemaExpr* cond = nullptr;
        SemaStmt* body = nullptr;
        SemaStmtWhile() : SemaStmt(SemaStmtKind::WHILE) {}
    };

    struct SemaStmtSwitch : public SemaStmt
    {
        struct Case
        {
            SemaExpr* value = nullptr;
            std::vector<SemaStmt*> body = {};
        };

        SemaExpr* expr = nullptr;
        std::vector<Case> cases = {};
        std::vector<SemaStmt*> defaultBody = {};
        SemaStmtSwitch() : SemaStmt(SemaStmtKind::SWITCH) {}
    };

    struct SemaStmtBreak : public SemaStmt
    {
        SemaStmtBreak() : SemaStmt(SemaStmtKind::BREAK) {}
    };

    struct SemaStmtContinue : public SemaStmt
    {
        SemaStmtContinue() : SemaStmt(SemaStmtKind::CONTINUE) {}
    };

    struct SemaStmtInvoke : public SemaStmt
    {
        SemaExprFuncRef* expr = nullptr;
        SemaStmtInvoke() : SemaStmt(SemaStmtKind::INVOKE) {}
    };

    struct SemaStmtDrop : public SemaStmt
    {
        SemaExpr* target = nullptr;
        SemaStmtDrop() : SemaStmt(SemaStmtKind::DROP) {}
    };
}

#endif //_EOKAS_SEMA_STMT_H_
