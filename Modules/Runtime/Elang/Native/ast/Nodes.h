
#ifndef _EOKAS_AST_NODES_H_
#define _EOKAS_AST_NODES_H_

#include "Header.h"
#include "../common/SourceMap.h"

namespace eokas
{
	struct AstNode
	{
		AstCategory category;
		AstNode* parent;
		SourceMap sourceMap = {};
		std::vector<AstNodeAnnotation*> annotations = {};

		explicit AstNode(AstCategory category, AstNode* parent)
			: category(category), parent(parent)
		{}

		virtual ~AstNode()
		{
			this->category = AstCategory::NONE;
			this->parent = nullptr;
			this->annotations.clear();
		}
	};
	
	struct AstNodeModule : public AstNode
	{
		String name = "";
		std::map<String, AstNodeImport*> imports = {};
		std::map<String, AstNodeExport*> exports = {};
		std::vector<AstNode*> items = {};

		explicit AstNodeModule(AstNode* parent)
			: AstNode(AstCategory::MODULE, parent)
		{}
	};

	struct AstNodeImport : public AstNode
	{
		String name = "";
		String target = "";
		String alias = "";       // non-empty when `import Alias = Target`

		explicit AstNodeImport(AstNode* parent)
			: AstNode(AstCategory::IMPORT, parent)
		{}
	};

	struct AstNodeExport : public AstNode
	{
		String name = "";
		bool moduleReexport = false;
		String modulePath = "";

		explicit AstNodeExport(AstNode* parent)
			: AstNode(AstCategory::EXPORT, parent)
		{}
	};

	struct AstNodeGenericDef : public AstNode
	{
		String name = "";
		std::vector<AstNodeTypeRef*> constrains = {};
		
		explicit AstNodeGenericDef(AstNode* parent)
			: AstNode(AstCategory::GENERIC_DEF, parent)
		{}
	};

	struct AstNodeTypeRef : public AstNode
	{
		String name = "";
		std::vector<AstNodeTypeRef*> typeArgs = {};
		
		explicit AstNodeTypeRef(AstNode* parent)
			: AstNode(AstCategory::TYPE_REF, parent)
		{}
	};

	struct AstNodeExpr : public AstNode
	{
		explicit AstNodeExpr(AstCategory category, AstNode* parent)
			: AstNode(category, parent)
		{}
	};

	struct AstNodeStmt : public AstNode
	{
		explicit AstNodeStmt(AstCategory category, AstNode* parent)
			: AstNode(category, parent)
		{}
	};

	struct AstNodeProcDef : public AstNode
	{
		String name = "";
		std::vector<AstNodeGenericDef*> genericDefs = {};
		std::vector<AstNodeSymbolDef*> params = {};
		AstNodeTypeRef* ret = nullptr;

		explicit AstNodeProcDef(AstNode* parent)
			: AstNode(AstCategory::PROC_DEF, parent)
		{}
	};

	struct AstNodeFuncDef : public AstNodeExpr
	{
		String name = "";
		std::vector<AstNodeGenericDef*> genericDefs = {};
		std::vector<AstNodeSymbolDef*> funcArgs = {};
		AstNodeTypeRef* funcRet = nullptr;
		std::vector<AstNodeStmt*> funcBody = {};

		explicit AstNodeFuncDef(AstNode* parent)
			: AstNodeExpr(AstCategory::FUNC_DEF, parent)
		{}
	};

	struct AstNodeFuncRef : public AstNodeExpr
	{
		AstNodeExpr* func = nullptr;
		std::vector<AstNodeTypeRef*> typeArgs = {};
		std::vector<AstNodeExpr*> funcArgs = {};

		explicit AstNodeFuncRef(AstNode* parent)
			: AstNodeExpr(AstCategory::FUNC_REF, parent)
		{}
	};

	struct AstNodeSymbolDef : public AstNodeStmt
	{
		String name = "";
		AstNodeTypeRef* type = nullptr;
		AstNodeExpr* value = nullptr;
		bool variable = false;

		explicit AstNodeSymbolDef(AstNode* parent)
			: AstNodeStmt(AstCategory::SYMBOL_DEF, parent)
		{}
	};

	struct AstNodeSymbolRef : public AstNodeExpr
	{
		String name = "";

		explicit AstNodeSymbolRef(AstNode* parent)
			: AstNodeExpr(AstCategory::SYMBOL_REF, parent)
		{}
	};

	struct AstNodeExprTrinary : public AstNodeExpr
	{
		AstNodeExpr* cond = nullptr;
		AstNodeExpr* branchTrue = nullptr;
		AstNodeExpr* branchFalse = nullptr;

		explicit AstNodeExprTrinary(AstNode* parent)
			: AstNodeExpr(AstCategory::EXPR_TRINARY, parent)
		{}
	};

	struct AstNodeExprBinary : public AstNodeExpr
	{
		AstBinaryOper op = AstBinaryOper::UNKNOWN;
		AstNodeExpr* left = nullptr;
		AstNodeExpr* right = nullptr;

		explicit AstNodeExprBinary(AstNode* parent)
			: AstNodeExpr(AstCategory::EXPR_BINARY, parent)
		{}
	};

	struct AstNodeExprUnary : public AstNodeExpr
	{
		AstUnaryOper op = AstUnaryOper::UNKNOWN;
		AstNodeExpr* right = nullptr;

		explicit AstNodeExprUnary(AstNode* parent)
			: AstNodeExpr(AstCategory::EXPR_UNARY, parent)
		{}
	};

	struct AstNodeLiteralInt : public AstNodeExpr
	{
		i64_t value = 0;

		explicit AstNodeLiteralInt(AstNode* parent)
			: AstNodeExpr(AstCategory::LITERAL_INT, parent)
		{}
	};

	struct AstNodeLiteralFloat : public AstNodeExpr
	{
		f64_t value = 0;
		bool isF32 = false;

		explicit AstNodeLiteralFloat(AstNode* parent)
			: AstNodeExpr(AstCategory::LITERAL_FLOAT, parent)
		{}
	};

	struct AstNodeLiteralBool : public AstNodeExpr
	{
		bool value = false;

		explicit AstNodeLiteralBool(AstNode* parent)
			: AstNodeExpr(AstCategory::LITERAL_BOOL, parent)
		{}
	};

	struct AstNodeLiteralChar : public AstNodeExpr
	{
		u32_t value = 0;

		explicit AstNodeLiteralChar(AstNode* parent)
			: AstNodeExpr(AstCategory::LITERAL_CHAR, parent)
		{}
	};

	struct AstNodeLiteralString : public AstNodeExpr
	{
		String value = "";

		explicit AstNodeLiteralString(AstNode* parent)
			: AstNodeExpr(AstCategory::LITERAL_STRING, parent)
		{}
	};

	struct AstNodeArrayValue : public AstNodeExpr
	{
		AstNodeTypeRef* type = nullptr;
		std::vector<AstNodeExpr*> elements = {};

		explicit AstNodeArrayValue(AstNode* parent)
			: AstNodeExpr(AstCategory::ARRAY_VALUE, parent)
		{}
	};

	struct AstNodeArrayRef : public AstNodeExpr
	{
		AstNodeExpr* obj = nullptr;
		AstNodeExpr* key = nullptr;

		explicit AstNodeArrayRef(AstNode* parent)
			: AstNodeExpr(AstCategory::ARRAY_REF, parent)
		{}
	};

	struct AstNodeObjectValue : public AstNodeExpr
	{
		AstNodeTypeRef* type = nullptr;
		std::map<String, AstNodeExpr*> members = {};

		explicit AstNodeObjectValue(AstNode* parent)
			: AstNodeExpr(AstCategory::OBJECT_VALUE, parent)
		{}
	};

	struct AstNodeObjectRef : public AstNodeExpr
	{
		AstNodeExpr* obj = nullptr;
		String key = "";

		explicit AstNodeObjectRef(AstNode* parent)
			: AstNodeExpr(AstCategory::OBJECT_REF, parent)
		{}
	};

	struct AstNodeStructDef : public AstNodeStmt
	{
		struct Member
		{
			String name = "";
			AstNodeTypeRef* type = nullptr;
			AstNodeExpr* value = nullptr;
			bool isConst = false;
		};

		String name = "";
		std::vector<AstNodeGenericDef*> genericDefs = {};
		std::vector<Member> members = {};

		explicit AstNodeStructDef(AstNode* parent)
			: AstNodeStmt(AstCategory::STRUCT_DEF, parent)
		{ }

		Member* addMember(const String& name)
		{
			if(this->getMember(name) != nullptr)
				return nullptr;
			auto& m = this->members.emplace_back();
			m.name = name;
			return &m;
		}

		const Member* getMember(const String& name) const
		{
			for(auto& m : members)
			{
				if(m.name == name)
					return &m;
			}
			return nullptr;
		}
	};

	struct AstNodeClassDef : public AstNodeStmt
	{
		struct Member
		{
			String name = "";
			AstNodeTypeRef* type = nullptr;
			AstNodeExpr* value = nullptr;
			bool isConst = false;
		};

		String name = "";
		std::vector<AstNodeGenericDef*> genericDefs = {};
		std::vector<AstNodeTypeRef*> schemas = {};
		std::vector<Member> members = {};
		std::vector<AstNodeFuncDef*> methods = {};

		explicit AstNodeClassDef(AstNode* parent)
			: AstNodeStmt(AstCategory::CLASS_DEF, parent)
		{ }
		
		Member* addMember(const String& name)
		{
			if(this->getMember(name) != nullptr)
				return nullptr;
			
			auto& m = this->members.emplace_back();
			m.name = name;
			return &m;
		}
		
		const Member* getMember(const String& name) const
		{
			for(auto& m : members)
			{
				if(m.name == name)
					return &m;
			}
			return nullptr;
		}
	};

	struct AstNodeEnumDef : public AstNodeStmt
	{
		String name = "";
		std::map<String, i32_t> members = {};

		explicit AstNodeEnumDef(AstNode* parent)
			: AstNodeStmt(AstCategory::ENUM_DEF, parent)
		{ }
	};

	struct AstNodeSchemaDef : public AstNodeStmt
	{
		String name = "";
		std::vector<AstNodeGenericDef*> genericDefs = {};
		std::vector<AstNodeTypeRef*> bases = {};
		std::vector<AstNodeFuncDef*> methods = {};

		explicit AstNodeSchemaDef(AstNode* parent)
			: AstNodeStmt(AstCategory::SCHEMA_DEF, parent)
		{ }
	};

	struct AstNodeMetaDef : public AstNodeStmt
	{
		struct Field
		{
			String name = "";
			AstNodeTypeRef* type = nullptr;
			AstNodeExpr* value = nullptr;
			bool variable = true;
		};

		String name = "";
		std::vector<Field> fields = {};

		explicit AstNodeMetaDef(AstNode* parent)
			: AstNodeStmt(AstCategory::META_DEF, parent)
		{ }

		Field* addField(const String& name)
		{
			if(this->getField(name) != nullptr)
				return nullptr;

			auto& f = this->fields.emplace_back();
			f.name = name;
			return &f;
		}

		const Field* getField(const String& name) const
		{
			for(auto& f : fields)
			{
				if(f.name == name)
					return &f;
			}
			return nullptr;
		}
	};

	struct AstNodeAnnotation : public AstNode
	{
		String name = "";
		std::map<String, AstNodeExpr*> args = {};

		explicit AstNodeAnnotation(AstNode* parent)
			: AstNode(AstCategory::ANNOTATION, parent)
		{ }
	};

	struct AstNodeReturn : public AstNodeStmt
	{
		AstNodeExpr* value = nullptr;

		explicit AstNodeReturn(AstNode* parent)
			: AstNodeStmt(AstCategory::RETURN, parent)
		{ }
	};

	struct AstNodeIf : public AstNodeStmt
	{
		AstNodeExpr* cond = nullptr;
		AstNodeStmt* branchTrue = nullptr;
		AstNodeStmt* branchFalse = nullptr;

		explicit AstNodeIf(AstNode* parent)
			: AstNodeStmt(AstCategory::IF, parent)
		{ }
	};

	struct AstNodeFor : public AstNodeStmt
	{
		AstNodeStmt* init = nullptr;
		AstNodeExpr* cond = nullptr;
		AstNodeStmt* step = nullptr;
		AstNodeStmt* body = nullptr;

		explicit AstNodeFor(AstNode* parent)
			: AstNodeStmt(AstCategory::FOR, parent)
		{ }
	};

	struct AstNodeWhile : public AstNodeStmt
	{
		AstNodeExpr* cond = nullptr;
		AstNodeStmt* body = nullptr;

		explicit AstNodeWhile(AstNode* parent)
			: AstNodeStmt(AstCategory::WHILE, parent)
		{ }
	};

	struct AstNodeSwitch : public AstNodeStmt
	{
		struct Case
		{
			AstNodeExpr* value = nullptr;
			std::vector<AstNodeStmt*> body = {};
		};

		AstNodeExpr* expr = nullptr;
		std::vector<Case> cases = {};
		std::vector<AstNodeStmt*> defaultBody = {};

		explicit AstNodeSwitch(AstNode* parent)
			: AstNodeStmt(AstCategory::SWITCH, parent)
		{ }
	};

	struct AstNodeBreak : public AstNodeStmt
	{
		explicit AstNodeBreak(AstNode* parent)
			: AstNodeStmt(AstCategory::BREAK, parent)
		{ }
	};

	struct AstNodeContinue : public AstNodeStmt
	{
		explicit AstNodeContinue(AstNode* parent)
			: AstNodeStmt(AstCategory::CONTINUE, parent)
		{ }
	};

	struct AstNodeBlock : public AstNodeStmt
	{
		std::vector<AstNodeStmt*> stmts = {};

		explicit AstNodeBlock(AstNode* parent)
			: AstNodeStmt(AstCategory::BLOCK, parent)
		{ }
	};

	struct AstNodeAssign : public AstNodeStmt
	{
		AstNodeExpr* left = nullptr;
		AstNodeExpr* right = nullptr;

		explicit AstNodeAssign(AstNode* parent)
			: AstNodeStmt(AstCategory::ASSIGN, parent)
		{ }
	};
	
	struct AstNodeInvoke : public AstNodeStmt
	{
		AstNodeFuncRef* expr = nullptr;
		
		explicit AstNodeInvoke(AstNode* parent)
			: AstNodeStmt(AstCategory::INVOKE, parent)
		{ }
	};

	struct AstNodeMakeExpr : public AstNodeExpr
	{
		AstNodeTypeRef* elementType = nullptr;
		AstNodeExpr* count = nullptr;
		std::vector<AstNodeExpr*> inits = {};

		explicit AstNodeMakeExpr(AstNode* parent)
			: AstNodeExpr(AstCategory::MAKE_EXPR, parent)
		{}
	};

	struct AstNodeDropStmt : public AstNodeStmt
	{
		AstNodeExpr* target = nullptr;

		explicit AstNodeDropStmt(AstNode* parent)
			: AstNodeStmt(AstCategory::DROP_STMT, parent)
		{}
	};
}

#endif//_EOKAS_AST_NODES_H_
