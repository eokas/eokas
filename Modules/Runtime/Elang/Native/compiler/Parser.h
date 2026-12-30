#ifndef _EOKAS_PARSER_H_
#define _EOKAS_PARSER_H_

#include <Base/Main.h>
#include "Scanner.h"
#include "../common/SourceMap.h"
#include "../ast/Ast.h"

namespace eokas
{
	class Parser
	{
	public:
		Parser();
		
		~Parser();
	
	public:
		AstNodeModule* parse(const char* source);
		std::vector<AstNodeModule*> parseAll(const char* source);
		void clear();

		void setSourceFile(const String& file) { this->mSourceFile = file; }
		ElangDiagnostics& diagnostics() { return this->parseDiags; }
		
		AstNodeModule* parseModule();
		AstNodeImport* parseImport(AstNode* p);
		AstNodeExport* parseExport(AstNode* p, AstNode** outDecl);
		
		AstNodeTypeRef* parseType(AstNode* p);
		AstNodeTypeRef* parseReturnType(AstNode* p);
		bool parseGenericDefs(AstNode* p, std::vector<AstNodeGenericDef*>& out);
		bool parseSchemaClause(AstNode* p, std::vector<AstNodeTypeRef*>& out);
		bool parseGenericTypeArgs(AstNode* p, std::vector<AstNodeTypeRef*>& out);
		String parseModulePath(bool required = true);
		static bool isValidModulePath(const String& path);
		
		AstNodeExpr* parseExpr(AstNode* p);
		AstNodeExpr* parseExprTrinary(AstNode* p);
		AstNodeExpr* parseExprBinary(AstNode* p, int priority = 1);
		AstNodeExpr* parseExprUnary(AstNode* p);
		AstNodeExpr* parseExprSuffixes(AstNode* p, AstNodeExpr* primary);
		AstNodeExpr* parseExprSuffixed(AstNode* p);
		AstNodeExpr* parseExprPrimary(AstNode* p);
		AstNodeExpr* parseMakeExpr(AstNode* p);
		bool parseMakeInitList(AstNodeMakeExpr* node);
		AstNodeExpr* parseLiteralInt(AstNode* p);
		AstNodeExpr* parseLiteralFloat(AstNode* p);
		AstNodeExpr* parseLiteralBool(AstNode* p);
		AstNodeExpr* parseLiteralChar(AstNode* p);
		AstNodeExpr* parseLiteralString(AstNode* p);
		AstNodeProcDef* parseProcDef(AstNode* p);
		AstNodeExpr* parseFuncDef(AstNode* p, bool requireBody = true);
		AstNodeFuncDef* parseNamedFuncDef(AstNode* p);
		bool parseValueParams(AstNode* parent, std::vector<AstNodeSymbolDef*>& out);
		bool parseFuncBody(AstNodeFuncDef* node);
		AstNodeExpr* parseObjectValue(AstNode* p, AstNodeTypeRef* type);
		AstNodeExpr* parseArrayValue(AstNode* p, AstNodeTypeRef* type);
		AstNodeExpr* parseBraceValue(AstNode* p, AstNodeTypeRef* type);
		AstNodeExpr* parseFuncCall(AstNode* p, AstNodeExpr* primary, const std::vector<AstNodeTypeRef*>& typeArgs);
		AstNodeExpr* parseIndexRef(AstNode* p, AstNodeExpr* primary);
		bool parseObjectField(AstNodeObjectValue* node);
		AstNodeExpr* parseObjectRef(AstNode* p, AstNodeExpr* primary);
		
		AstNodeStmt* parseStmt(AstNode* p);
		AstNode* parseExportableDecl(AstNode* p);
		AstNodeStructDef* parseStmtStructDef(AstNode* p);
		bool parseStmtStructMember(AstNodeStructDef* node);
		AstNodeClassDef* parseStmtClassDef(AstNode* p);
		bool parseStmtClassMember(AstNodeClassDef* node);
		AstNodeEnumDef* parseStmtEnumDef(AstNode* p);
		AstNodeSchemaDef* parseStmtSchemaDef(AstNode* p);
		bool parseStmtSchemaMember(AstNodeSchemaDef* node);
		AstNodeMetaDef* parseStmtMetaDef(AstNode* p);
		bool parseStmtMetaField(AstNodeMetaDef* node);
		AstNodeSymbolDef* parseStmtSymbolDef(AstNode* p);
		AstNodeContinue* parseStmtContinue(AstNode* p);
		AstNodeBreak* parseStmtBreak(AstNode* p);
		AstNodeReturn* parseStmtReturn(AstNode* p);
		AstNodeIf* parseStmtIf(AstNode* p);
		AstNodeFor* parseStmtFor(AstNode* p);
		AstNodeWhile* parseStmtWhile(AstNode* p);
		AstNodeSwitch* parseStmtSwitch(AstNode* p);
		AstNodeBlock* parseStmtBlock(AstNode* p);
		AstNodeStmt* parseStmtAssignOrCall(AstNode* p);
		AstNodeDropStmt* parseStmtDrop(AstNode* p);
		
		AstNodeAnnotation* parseAnnotation(AstNode* p);
		bool parseAnnotations(AstNode* p, std::vector<AstNodeAnnotation*>& out);
		void attachAnnotations(AstNode* node, const std::vector<AstNodeAnnotation*>& anns);
		String extractExportName(AstNode* node);
		
		void nextToken();
		struct Token& token();
		struct Token& lookAheadToken();
		bool checkToken(const Token::TokenType& tokenType, bool required = true, bool moveNext = true);
		AstUnaryOper checkUnaryOper(bool required = true, bool moveNext = true);
		AstBinaryOper checkBinaryOper(int priority, bool required = true, bool moveNext = true);
		
		void error(const char* fmt, ...);
		void errorTokenUnexpected();
		void errorImportExists(const String& entry);
		void errorExportExists(const String& entry);
		
		const String& error() const;
	
	private:
		SourceMap tokenSourceMap() const;
		void assignTokenSourceMap(AstNode* node);
		void mergeTokenSourceMap(AstNode* node);

		template<typename Node>
		Node* createAst(AstNode* parent)
		{
			Node* node = this->factory->create<Node>(parent);
			this->assignTokenSourceMap(node);
			return node;
		}

		class Scanner* scanner;
		class AstFactory* factory;
		String mSourceFile;
		ElangDiagnostics parseDiags;
		String errorMsg;
	};
}

#endif//_EOKAS_PARSER_H_
