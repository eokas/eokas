#ifndef _EOKAS_AST_HEADER_H_
#define _EOKAS_AST_HEADER_H_

#include <Base/Main.h>

namespace eokas
{
	enum class AstCategory
	{
		NONE,

		MODULE, IMPORT, EXPORT,

		GENERIC_DEF, TYPE_REF,

		PROC_DEF,
        FUNC_DEF, FUNC_REF,
        SYMBOL_DEF, SYMBOL_REF,

        EXPR_TRINARY, EXPR_BINARY, EXPR_UNARY,
        LITERAL_INT, LITERAL_FLOAT, LITERAL_BOOL, LITERAL_CHAR, LITERAL_STRING,
        ARRAY_VALUE,
        ARRAY_REF,
		OBJECT_VALUE, OBJECT_REF,
		MAKE_EXPR,

		STRUCT_DEF, CLASS_DEF, ENUM_DEF, SCHEMA_DEF, META_DEF,

		ANNOTATION,

        RETURN, IF, FOR, WHILE, SWITCH, BREAK, CONTINUE, BLOCK, ASSIGN, INVOKE, DROP_STMT,
	};
	
	enum class AstBinaryOper
	{
		OR = 100,
        AND = 200,
        EQ = 300, NE, LE, GE, LT, GT,
        ADD = 400, SUB,
        MUL = 500, DIV, MOD,
        BIT_AND = 600, BIT_OR, BIT_XOR, SHIFT_L, SHIFT_R,
        MAX_LEVEL = 800,
        UNKNOWN = 0x7FFFFFFF
	};
	
	enum class AstUnaryOper
	{
		POS = 900, NEG, FLIP,
        NOT = 1000,
        MAX_LEVEL = 1100,
        UNKNOWN = 0x7FFFFFFF
	};
	
	struct AstPos
	{
		int row;
		int col;
		
		AstPos()
			: row(0), col(0)
		{
		}
		
		void set(int r, int c)
		{
			this->row = r;
			this->col = c;
		}
	};
	
    struct AstNode;
	
    struct AstNodeModule;
	struct AstNodeImport;
    struct AstNodeExport;

	struct AstNodeTypeRef;
	struct AstNodeExpr;
	struct AstNodeStmt;

    struct AstNodeProcDef;
    struct AstNodeFuncDef;
    struct AstNodeFuncRef;

    struct AstNodeSymbolDef;
    struct AstNodeSymbolRef;

	struct AstNodeExprTrinary;
	struct AstNodeExprBinary;
	struct AstNodeExprUnary;

	struct AstNodeLiteralInt;
	struct AstNodeLiteralFloat;
	struct AstNodeLiteralBool;
	struct AstNodeLiteralChar;
	struct AstNodeLiteralString;

	struct AstNodeArrayValue;
	struct AstNodeArrayRef;
	struct AstNodeObjectValue;
	struct AstNodeObjectRef;
	struct AstNodeMakeExpr;

	struct AstNodeStructDef;
	struct AstNodeClassDef;
	struct AstNodeEnumDef;
	struct AstNodeSchemaDef;
	struct AstNodeMetaDef;
	struct AstNodeAnnotation;

    struct AstNodeReturn;
    struct AstNodeIf;
    struct AstNodeFor;
    struct AstNodeWhile;
    struct AstNodeSwitch;
	struct AstNodeBreak;
	struct AstNodeContinue;
	struct AstNodeBlock;
	struct AstNodeAssign;
	struct AstNodeInvoke;
	struct AstNodeDropStmt;

    struct AstFactory;
    struct AstScope;

}

#endif //_EOKAS_AST_HEADER_H_
