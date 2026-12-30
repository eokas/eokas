#include "Parser.h"
#include "Scanner.h"
#include "../ast/Ast.h"

namespace eokas {

	namespace {
		int hexNibble(char c) {
			if(c >= '0' && c <= '9') return c - '0';
			if(c >= 'A' && c <= 'F') return c - 'A' + 10;
			if(c >= 'a' && c <= 'f') return c - 'a' + 10;
			return -1;
		}

		String decodeXEscapes(const String& raw) {
			String out;
			const size_t n = raw.length();
			for(size_t i = 0; i < n; ) {
				if(i + 3 < n && raw.at(i) == '\\' && raw.at(i + 1) == 'x') {
					const int hi = hexNibble(raw.at(i + 2));
					const int lo = hexNibble(raw.at(i + 3));
					if(hi >= 0 && lo >= 0) {
						out.append(static_cast<char>((hi << 4) | lo));
						i += 4;
						continue;
					}
				}
				out.append(raw.at(i));
				i += 1;
			}
			return out;
		}
	}

	Parser::Parser()
		: scanner(new Scanner())
		, factory(new AstFactory())
		, errorMsg() { }

	Parser::~Parser() {
		this->clear();
		_DeletePointer(this->scanner);
		_DeletePointer(this->factory);
	}

	AstNodeModule* Parser::parse(const char* source) {
		auto all = this->parseAll(source);
		return all.empty() ? nullptr : all.front();
	}

	std::vector<AstNodeModule*> Parser::parseAll(const char* source) {
		std::vector<AstNodeModule*> out;
		this->clear();
		this->scanner->ready(source);
		this->nextToken();

		while(this->token().type != Token::EOS) {
			AstNodeModule* mod = this->parseModule();
			if(mod == nullptr)
				return {};
			out.push_back(mod);
		}
		return out;
	}

	void Parser::clear() {
		this->scanner->clear();
		this->factory->clear();
		this->parseDiags.clear();
		this->errorMsg.clear();
		this->mSourceFile = "";
	}

	SourceMap Parser::tokenSourceMap() const
	{
		const Token& t = this->scanner->token();
		return SourceMap::range(this->mSourceFile, t.start, t.end);
	}

	void Parser::assignTokenSourceMap(AstNode* node)
	{
		if (node != nullptr)
			node->sourceMap = this->tokenSourceMap();
	}

	void Parser::mergeTokenSourceMap(AstNode* node)
	{
		if (node != nullptr)
			node->sourceMap = SourceMap::merge(node->sourceMap, this->tokenSourceMap());
	}

	void Parser::attachAnnotations(AstNode* node, const std::vector<AstNodeAnnotation*>& anns) {
		if(node == nullptr)
			return;
		node->annotations = anns;
		for(auto* ann : anns) {
			if(ann != nullptr)
				ann->parent = node;
		}
	}

	String Parser::extractExportName(AstNode* node) {
		if(node == nullptr)
			return "";
		switch(node->category) {
			case AstCategory::STRUCT_DEF:
				return dynamic_cast<AstNodeStructDef*>(node)->name;
			case AstCategory::CLASS_DEF:
				return dynamic_cast<AstNodeClassDef*>(node)->name;
			case AstCategory::ENUM_DEF:
				return dynamic_cast<AstNodeEnumDef*>(node)->name;
			case AstCategory::SCHEMA_DEF:
				return dynamic_cast<AstNodeSchemaDef*>(node)->name;
			case AstCategory::META_DEF:
				return dynamic_cast<AstNodeMetaDef*>(node)->name;
			case AstCategory::SYMBOL_DEF:
				return dynamic_cast<AstNodeSymbolDef*>(node)->name;
			case AstCategory::PROC_DEF:
				return dynamic_cast<AstNodeProcDef*>(node)->name;
			case AstCategory::FUNC_DEF:
				return dynamic_cast<AstNodeFuncDef*>(node)->name;
			default:
				return "";
		}
	}

	String Parser::parseModulePath(bool required) {
		if(!this->checkToken(Token::ID, required, false))
			return "";

		String path = this->token().value;
		this->nextToken();

		while(this->checkToken(Token::DOT, false)) {
			if(!this->checkToken(Token::ID, true, false))
				return "";
			path = path + "." + this->token().value;
			this->nextToken();
		}

		return path;
	}

	bool Parser::isValidModulePath(const String& path) {
		if(path.isEmpty())
			return false;
		size_t start = 0;
		const size_t n = path.length();
		for(size_t i = 0; i <= n; i++) {
			if(i < n && path.at(i) != '.')
				continue;
			if(i == start)
				return false;
			if(!Token::isIdentifier(path.substr(start, i - start)))
				return false;
			start = i + 1;
		}
		return true;
	}

	bool Parser::parseGenericDefs(AstNode* p, std::vector<AstNodeGenericDef*>& out) {
		if(!this->checkToken(Token::LT, false))
			return true;

		do {
			if(!this->checkToken(Token::ID, true, false))
				return false;

			auto* gd = createAst<AstNodeGenericDef>(p);
			gd->name = this->token().value;
			this->nextToken();

			if(this->checkToken(Token::COLON, false)) {
				do {
					auto* constrain = this->parseType(p);
					if(constrain == nullptr)
						return false;
					gd->constrains.push_back(constrain);
				} while(this->checkToken(Token::ADD, false));
			}

			out.push_back(gd);
		} while(this->checkToken(Token::COMMA, false));

		if(!this->checkToken(Token::GT))
			return false;

		return true;
	}

	bool Parser::parseSchemaClause(AstNode* p, std::vector<AstNodeTypeRef*>& out) {
		out.clear();
		if(!this->checkToken(Token::COLON, false))
			return true;

		do {
			auto* schema = this->parseType(p);
			if(schema == nullptr)
				return false;
			out.push_back(schema);
		} while(this->checkToken(Token::ADD, false));

		return true;
	}

	bool Parser::parseGenericTypeArgs(AstNode* p, std::vector<AstNodeTypeRef*>& out) {
		out.clear();
		if(!this->checkToken(Token::LT, false))
			return true;

		do {
			auto* arg = this->parseType(p);
			if(arg == nullptr)
				return false;
			out.push_back(arg);
		} while(this->checkToken(Token::COMMA, false));

		if(out.empty()) {
			this->error("type arguments is empty.");
			return false;
		}

		if(!this->checkToken(Token::GT))
			return false;

		return true;
	}

	AstNodeModule* Parser::parseModule() {
		if(!this->checkToken(Token::MODULE, true))
			return nullptr;

		auto* module = createAst<AstNodeModule>(nullptr);

		module->name = this->parseModulePath();
		if(module->name.isEmpty())
			return nullptr;
		if(!this->checkToken(Token::LCB))
			return nullptr;

		while(this->token().type != Token::EOS) {
			if(this->checkToken(Token::RCB, false)) {
				if(!this->checkToken(Token::SEMICOLON))
					return nullptr;
				break;
			}

			if(this->checkToken(Token::MODULE, false)) {
				this->error("nested module definition is not allowed.");
				return nullptr;
			}

			auto& token = this->token();
			switch(token.type) {
				case Token::IMPORT: {
					AstNodeImport* _import = this->parseImport(module);
					if(_import == nullptr)
						return nullptr;
					const String key = !_import->alias.isEmpty() ? _import->alias : _import->target;
					auto iter = module->imports.find(key);
					if(iter != module->imports.end()) {
						this->errorImportExists(key);
						return nullptr;
					}
					module->imports.insert(std::make_pair(key, _import));
				} break;
				case Token::EXPORT: {
					AstNode* decl = nullptr;
					AstNodeExport* _export = this->parseExport(module, &decl);
					if(_export == nullptr)
						return nullptr;
					if(!_export->moduleReexport && decl == nullptr)
						return nullptr;
					const String key = _export->moduleReexport ? _export->modulePath : _export->name;
					auto iter = module->exports.find(key);
					if(iter != module->exports.end()) {
						this->errorExportExists(key);
						return nullptr;
					}
					module->exports.insert(std::make_pair(key, _export));
					if(decl != nullptr)
						module->items.push_back(decl);
				} break;
				default: {
					AstNode* item = this->parseExportableDecl(module);
					if(item == nullptr)
						return nullptr;
					if(item->category == AstCategory::SYMBOL_DEF) {
						if(!this->checkToken(Token::SEMICOLON))
							return nullptr;
					}
					module->items.push_back(item);
				} break;
			}
		}

		this->mergeTokenSourceMap(module);
		return module;
	}

	AstNodeImport* Parser::parseImport(AstNode* p) {
		if(p->category != AstCategory::MODULE)
			return nullptr;

		if(!this->checkToken(Token::IMPORT))
			return nullptr;

		auto node = createAst<AstNodeImport>(p);
		if(!this->checkToken(Token::ID, true, false))
			return nullptr;

		String first = this->token().value;
		this->nextToken();

		if(this->checkToken(Token::ASSIGN, false)) {
			node->alias = first;
			node->target = this->parseModulePath();
		} else {
			node->target = first;
			while(this->checkToken(Token::DOT, false)) {
				if(!this->checkToken(Token::ID, true, false))
					return nullptr;
				node->target = node->target + "." + this->token().value;
				this->nextToken();
			}
		}

		if(node->target.isEmpty())
			return nullptr;

		const size_t dot = node->target.rfind('.');
		node->name = dot != String::npos ? node->target.substr(dot + 1) : node->target;

		if(!this->checkToken(Token::SEMICOLON))
			return nullptr;

		return node;
	}

	AstNodeExport* Parser::parseExport(AstNode* p, AstNode** outDecl) {
		if(outDecl != nullptr)
			*outDecl = nullptr;

		if(p->category != AstCategory::MODULE)
			return nullptr;

		if(!this->checkToken(Token::EXPORT))
			return nullptr;

		auto* mod = dynamic_cast<AstNodeModule*>(p);
		const Token::TokenType next = this->token().type;
		if(next == Token::ID) {
			auto node = createAst<AstNodeExport>(p);
			node->moduleReexport = true;
			node->modulePath = this->parseModulePath();
			if(node->modulePath.isEmpty())
				return nullptr;
			if(mod != nullptr && node->modulePath == mod->name) {
				this->error("cannot re-export module '%s' from itself.", node->modulePath.cstr());
				return nullptr;
			}
			node->name = node->modulePath;
			if(!this->checkToken(Token::SEMICOLON))
				return nullptr;
			return node;
		}

		AstNode* decl = this->parseExportableDecl(p);
		if(decl == nullptr)
			return nullptr;

		const String name = this->extractExportName(decl);
		if(name.isEmpty()) {
			this->errorTokenUnexpected();
			return nullptr;
		}

		auto node = createAst<AstNodeExport>(p);
		node->name = name;

		if(outDecl != nullptr)
			*outDecl = decl;

		if(decl->category == AstCategory::SYMBOL_DEF) {
			if(!this->checkToken(Token::SEMICOLON))
				return nullptr;
		}

		return node;
	}

	AstNode* Parser::parseExportableDecl(AstNode* p) {
		std::vector<AstNodeAnnotation*> anns;
		if(!this->parseAnnotations(p, anns))
			return nullptr;

		AstNode* node = nullptr;
		switch(this->token().type) {
			case Token::STRUCT:
				node = this->parseStmtStructDef(p);
			break;
			case Token::CLASS:
				node = this->parseStmtClassDef(p);
			break;
			case Token::ENUM:
				node = this->parseStmtEnumDef(p);
			break;
			case Token::SCHEMA:
				node = this->parseStmtSchemaDef(p);
			break;
			case Token::META:
				node = this->parseStmtMetaDef(p);
			break;
			case Token::PROC:
				node = this->parseProcDef(p);
			break;
			case Token::FUNC: {
				auto* func = this->parseNamedFuncDef(p);
				node = func;
			} break;
			case Token::VAR:
			case Token::VAL:
				node = this->parseStmtSymbolDef(p);
			break;
			default:
				this->errorTokenUnexpected();
			return nullptr;
		}

		if(node == nullptr)
			return nullptr;

		this->attachAnnotations(node, anns);
		return node;
	}

	AstNodeTypeRef* Parser::parseType(AstNode* p) {
		if(!this->checkToken(Token::ID, true, false))
			return nullptr;

		String name = this->token().value;
		auto* node = createAst<AstNodeTypeRef>(p);
		node->name = name;
		this->nextToken();

		if(!this->parseGenericTypeArgs(p, node->typeArgs))
			return nullptr;

		return node;
	}

	AstNodeTypeRef* Parser::parseReturnType(AstNode* p) {
		if(this->checkToken(Token::VOID, false)) {
			auto* node = createAst<AstNodeTypeRef>(p);
			node->name = "void";
			return node;
		}
		return this->parseType(p);
	}

	AstNodeExpr* Parser::parseExpr(AstNode* p) {
		return this->parseExprTrinary(p);
	}

	AstNodeExpr* Parser::parseExprTrinary(AstNode* p) {
		AstNodeExpr* binary = this->parseExprBinary(p, 1);
		if(binary == nullptr)
			return nullptr;

		if(this->checkToken(Token::QUESTION, false)) {
			auto* trinary = createAst<AstNodeExprTrinary>(p);
			trinary->cond = binary;
			binary->parent = trinary;

			trinary->branchTrue = this->parseExpr(trinary);
			if(trinary->branchTrue == nullptr)
				return nullptr;

			if(!this->checkToken(Token::COLON))
				return nullptr;

			trinary->branchFalse = this->parseExpr(trinary);
			if(trinary->branchFalse == nullptr)
				return nullptr;

			this->mergeTokenSourceMap(trinary);
			return trinary;
		}

		this->mergeTokenSourceMap(binary);
		return binary;
	}

	AstNodeExpr* Parser::parseExprBinary(AstNode* p, int priority) {
		AstNodeExpr* left = nullptr;

		if(priority < static_cast<int>(AstBinaryOper::MAX_LEVEL) / 100)
			left = this->parseExprBinary(p, priority + 1);
		else
			left = this->parseExprUnary(p);

		if(left == nullptr)
			return nullptr;

		for(;;) {
			AstBinaryOper oper = this->checkBinaryOper(priority, false);
			if(oper == AstBinaryOper::UNKNOWN)
				break;

			AstNodeExpr* right = nullptr;
			if(priority < static_cast<int>(AstBinaryOper::MAX_LEVEL) / 100)
				right = this->parseExprBinary(p, priority + 1);
			else
				right = this->parseExprUnary(p);

			if(right == nullptr) {
				this->errorTokenUnexpected();
				return nullptr;
			}

			auto* binary = createAst<AstNodeExprBinary>(p);
			binary->op = oper;
			binary->left = left;
			binary->right = right;
			left = binary;
			this->mergeTokenSourceMap(left);
		}

		this->mergeTokenSourceMap(left);
		return left;
	}

	AstNodeExpr* Parser::parseExprUnary(AstNode* p) {
		AstUnaryOper oper = this->checkUnaryOper(false, true);
		if(oper != AstUnaryOper::UNKNOWN) {
			AstNodeExpr* right = this->parseExprUnary(p);
			if(right == nullptr)
				return nullptr;
			auto* unary = createAst<AstNodeExprUnary>(p);
			unary->op = oper;
			unary->right = right;
			right->parent = unary;
			return unary;
		}

		AstNodeExpr* right = nullptr;
		Token& token = this->token();
		const Token::TokenType startType = token.type;
		switch(startType) {
			case Token::INT_B:
			case Token::INT_X:
			case Token::INT_D:
				right = this->parseLiteralInt(p);
			break;
			case Token::FLOAT:
				right = this->parseLiteralFloat(p);
			break;
			case Token::CHAR:
				right = this->parseLiteralChar(p);
			break;
			case Token::STRING:
				right = this->parseLiteralString(p);
			break;
			case Token::TRUE:
			case Token::FALSE:
				right = this->parseLiteralBool(p);
			break;
			case Token::FUNC:
				right = this->parseFuncDef(p, true);
			break;
			case Token::MAKE:
				right = this->parseMakeExpr(p);
			break;
			case Token::ID:
			case Token::SELF:
			case Token::THIS:
			case Token::LRB:
				right = this->parseExprSuffixed(p);
			break;
			default:
				this->errorTokenUnexpected();
			return nullptr;
		}

		if(right == nullptr)
			return nullptr;
		switch(startType) {
			case Token::INT_B:
			case Token::INT_X:
			case Token::INT_D:
			case Token::FLOAT:
			case Token::CHAR:
			case Token::STRING:
			case Token::TRUE:
			case Token::FALSE:
			case Token::MAKE:
				return this->parseExprSuffixes(p, right);
			default:
				return right;
		}
	}

	AstNodeExpr* Parser::parseExprSuffixes(AstNode* p, AstNodeExpr* primary) {
		if(primary == nullptr)
			return nullptr;

		for(;;) {
			AstNodeExpr* suffixed = nullptr;
			Token& token = this->token();

			switch(token.type) {
				case Token::DOT:
					suffixed = this->parseObjectRef(p, primary);
				break;
				case Token::LSB:
					suffixed = this->parseIndexRef(p, primary);
				break;
				case Token::LRB:
					suffixed = this->parseFuncCall(p, primary, {});
				break;
				default:
					return primary;
			}

			if(suffixed == nullptr)
				return nullptr;

			primary = suffixed;
		}
	}

	AstNodeExpr* Parser::parseExprSuffixed(AstNode* p) {
		AstNodeExpr* primary = this->parseExprPrimary(p);
		return this->parseExprSuffixes(p, primary);
	}

	AstNodeExpr* Parser::parseExprPrimary(AstNode* p) {
		if(this->checkToken(Token::LRB, false)) {
			AstNodeExpr* expr = this->parseExpr(p);
			if(expr == nullptr)
				return nullptr;
			if(!this->checkToken(Token::RRB))
				return nullptr;
			return expr;
		}

		if(this->token().type == Token::SELF || this->token().type == Token::THIS) {
			auto* node = createAst<AstNodeSymbolRef>(p);
			node->name = this->token().value;
			this->nextToken();
			return node;
		}

		if(this->token().type == Token::ID) {
			String typeName = this->token().value;
			this->nextToken();

			if(this->checkToken(Token::LCB, false, false)) {
				if(typeName == "Array") {
					this->error("Array<T> is removed; use make Type { } or make Type[count] { } with Ref<T>.");
					return nullptr;
				}
				if(typeName == "Heap") {
					this->error("Heap is removed; use make Type { } or make Type[count] { } with Ref<T>.");
					return nullptr;
				}
				auto* typeNode = createAst<AstNodeTypeRef>(p);
				typeNode->name = typeName;
				return this->parseBraceValue(p, typeNode);
			}

			if(this->checkToken(Token::LT, false, false)) {
				auto cp = scanner->checkpoint();
				String savedErr = errorMsg;
				auto* typeNode = createAst<AstNodeTypeRef>(p);
				typeNode->name = typeName;
				if(this->parseGenericTypeArgs(p, typeNode->typeArgs)
				   && (this->token().type == Token::LCB || this->token().type == Token::LRB)) {
					if(this->token().type == Token::LCB)
						return this->parseBraceValue(p, typeNode);
					auto* sym = createAst<AstNodeSymbolRef>(p);
					sym->name = typeName;
					return this->parseFuncCall(p, sym, typeNode->typeArgs);
				}
				scanner->restore(cp);
				errorMsg = savedErr;
			}

			auto* node = createAst<AstNodeSymbolRef>(p);
			node->name = typeName;
			return node;
		}

		this->errorTokenUnexpected();
		return nullptr;
	}

	AstNodeExpr* Parser::parseLiteralInt(AstNode* p) {
		Token& token = this->token();
		switch(token.type) {
			case Token::INT_B: {
				auto* node = createAst<AstNodeLiteralInt>(p);
				node->value = String::binstrToValue<i64_t>(token.value);
				this->nextToken();
				return node;
			}
			case Token::INT_X: {
				auto* node = createAst<AstNodeLiteralInt>(p);
				node->value = String::hexstrToValue<i64_t>(token.value);
				this->nextToken();
				return node;
			}
			case Token::INT_D: {
				auto* node = createAst<AstNodeLiteralInt>(p);
				node->value = String::stringToValue<i64_t>(token.value);
				this->nextToken();
				return node;
			}
			default:
				this->errorTokenUnexpected();
			return nullptr;
		}
	}

	AstNodeExpr* Parser::parseLiteralFloat(AstNode* p) {
		if(this->token().type != Token::FLOAT) {
			this->errorTokenUnexpected();
			return nullptr;
		}
		auto* node = createAst<AstNodeLiteralFloat>(p);
		String lex = this->token().value;
		if(!lex.isEmpty()) {
			char last = lex.at(lex.length() - 1);
			if(last == 'f' || last == 'F') {
				node->isF32 = true;
				lex = lex.substr(0, lex.length() - 1);
			}
		}
		node->value = String::stringToValue<f64_t>(lex);
		this->nextToken();
		return node;
	}

	AstNodeExpr* Parser::parseLiteralBool(AstNode* p) {
		if(this->token().type != Token::TRUE && this->token().type != Token::FALSE) {
			this->errorTokenUnexpected();
			return nullptr;
		}
		auto* node = createAst<AstNodeLiteralBool>(p);
		node->value = String::stringToValue<bool>(this->token().value);
		this->nextToken();
		return node;
	}

	AstNodeExpr* Parser::parseLiteralChar(AstNode* p) {
		if(this->token().type != Token::CHAR) {
			this->errorTokenUnexpected();
			return nullptr;
		}
		const String& raw = this->token().value;
		u32_t value = 0;
		if(raw.length() == 4 && raw.at(0) == '\\' && raw.at(1) == 'x') {
			const int hi = hexNibble(raw.at(2));
			const int lo = hexNibble(raw.at(3));
			if(hi < 0 || lo < 0) {
				this->error("character literal must contain exactly one character.");
				return nullptr;
			}
			value = static_cast<u32_t>((hi << 4) | lo);
		} else if(raw.length() >= 1 && raw.length() <= 4) {
			for(size_t i = 0; i < raw.length(); i++)
				value |= static_cast<u32_t>(static_cast<unsigned char>(raw.at(i))) << (8 * i);
		} else {
			this->error("character literal must contain exactly one character.");
			return nullptr;
		}
		auto* node = createAst<AstNodeLiteralChar>(p);
		node->value = value;
		this->nextToken();
		return node;
	}

	AstNodeExpr* Parser::parseLiteralString(AstNode* p) {
		if(this->token().type != Token::STRING) {
			this->errorTokenUnexpected();
			return nullptr;
		}
		auto* node = createAst<AstNodeLiteralString>(p);
		node->value = decodeXEscapes(this->token().value);
		this->nextToken();
		return node;
	}

	AstNodeProcDef* Parser::parseProcDef(AstNode* p) {
		if(!this->checkToken(Token::PROC))
			return nullptr;

		auto* node = createAst<AstNodeProcDef>(p);
		if(!this->checkToken(Token::ID, true, false))
			return nullptr;
		node->name = this->token().value;
		this->nextToken();
		if(!this->parseGenericDefs(p, node->genericDefs))
			return nullptr;
		if(!this->parseValueParams(node, node->params))
			return nullptr;
		if(!this->checkToken(Token::ARROW))
			return nullptr;
		node->ret = this->parseReturnType(node);
		if(node->ret == nullptr)
			return nullptr;
		if(!this->checkToken(Token::SEMICOLON))
			return nullptr;
		return node;
	}

	AstNodeExpr* Parser::parseFuncDef(AstNode* p, bool requireBody) {
		if(!this->checkToken(Token::FUNC))
			return nullptr;

		auto* node = createAst<AstNodeFuncDef>(p);

		if(this->token().type == Token::ID) {
			Token& ahead = this->lookAheadToken();
			if(ahead.type == Token::LT || ahead.type == Token::LRB) {
				node->name = this->token().value;
				this->nextToken();
			}
		}

		if(!this->parseGenericDefs(p, node->genericDefs))
			return nullptr;

		if(!this->parseValueParams(node, node->funcArgs))
			return nullptr;

		if(!this->checkToken(Token::ARROW))
			return nullptr;

		node->funcRet = this->parseReturnType(node);
		if(node->funcRet == nullptr)
			return nullptr;

		if(requireBody) {
			if(!this->parseFuncBody(node))
				return nullptr;
		} else if(this->checkToken(Token::LCB, false, false)) {
			if(!this->parseFuncBody(node))
				return nullptr;
		}

		return node;
	}

	AstNodeFuncDef* Parser::parseNamedFuncDef(AstNode* p) {
		return dynamic_cast<AstNodeFuncDef*>(this->parseFuncDef(p, true));
	}

	bool Parser::parseValueParams(AstNode* parent, std::vector<AstNodeSymbolDef*>& out) {
		if(!this->checkToken(Token::LRB))
			return false;

		do {
			if(this->token().type == Token::RRB)
				break;

			bool isVar = true;
			if(this->checkToken(Token::VAR, false, false))
				isVar = true;
			else if(this->checkToken(Token::VAL, false, false))
				isVar = false;
			else
				return false;
			this->nextToken();

			if(!this->checkToken(Token::ID, true, false))
				return false;
			const String name = this->token().value;
			for(auto* existing : out) {
				if(existing != nullptr && existing->name == name) {
					this->errorTokenUnexpected();
					return false;
				}
			}
			this->nextToken();

			if(!this->checkToken(Token::COLON))
				return false;

			AstNodeTypeRef* type = this->parseType(parent);
			if(type == nullptr)
				return false;

			auto* arg = createAst<AstNodeSymbolDef>(parent);
			arg->name = name;
			arg->type = type;
			arg->variable = isVar;
			out.push_back(arg);
		} while(this->checkToken(Token::COMMA, false));

		return this->checkToken(Token::RRB);
	}

	bool Parser::parseFuncBody(AstNodeFuncDef* node) {
		if(!this->checkToken(Token::LCB))
			return false;

		while(!this->checkToken(Token::RCB, false, false)) {
			AstNodeStmt* stmt = this->parseStmt(node);
			if(stmt == nullptr)
				return false;
			node->funcBody.push_back(stmt);
		}

		return this->checkToken(Token::RCB);
	}

	AstNodeExpr* Parser::parseFuncCall(AstNode* p, AstNodeExpr* primary, const std::vector<AstNodeTypeRef*>& typeArgs) {
		auto* node = createAst<AstNodeFuncRef>(p);
		node->typeArgs = typeArgs;

		if(node->typeArgs.empty() && this->checkToken(Token::LT, false, false)) {
			if(!this->parseGenericTypeArgs(p, node->typeArgs))
				return nullptr;
		}

		if(!this->checkToken(Token::LRB))
			return nullptr;

		while(!this->checkToken(Token::RRB, false, false)) {
			if(!node->funcArgs.empty() && !this->checkToken(Token::COMMA))
				return nullptr;

			AstNodeExpr* arg = this->parseExpr(node);
			if(arg == nullptr)
				return nullptr;
			node->funcArgs.push_back(arg);
		}

		if(!this->checkToken(Token::RRB))
			return nullptr;

		node->func = primary;
		primary->parent = node;
		return node;
	}

	AstNodeExpr* Parser::parseBraceValue(AstNode* p, AstNodeTypeRef* type) {
		auto cp = scanner->checkpoint();
		String savedErr = errorMsg;
		this->nextToken();
		bool empty = this->token().type == Token::RCB;
		bool isClassLiteral = false;
		if(this->token().type == Token::ID)
			isClassLiteral = this->lookAheadToken().type == Token::ASSIGN;
		scanner->restore(cp);
		errorMsg = savedErr;

		if(type->name == "Array") {
			this->error("Array<T> is removed; use make Type { } or make Type[count] { } with Ref<T>.");
			return nullptr;
		}
		if(type->name == "Heap") {
			this->error("Heap is removed; use make Type { } or make Type[count] { } with Ref<T>.");
			return nullptr;
		}
		if(isClassLiteral || empty)
			return this->parseObjectValue(p, type);
		this->error("brace initializer with expression list is not supported; use class { field = expr } form.");
		return nullptr;
	}

	AstNodeExpr* Parser::parseArrayValue(AstNode* p, AstNodeTypeRef* type) {
		auto* node = createAst<AstNodeArrayValue>(p);
		node->type = type;
		type->parent = node;
		if(!this->checkToken(Token::LCB))
			return nullptr;
		do {
			if(this->token().type == Token::RCB)
				break;
			AstNodeExpr* elem = this->parseExpr(node);
			if(elem == nullptr)
				return nullptr;
			node->elements.push_back(elem);
		} while(this->checkToken(Token::COMMA, false));
		if(!this->checkToken(Token::RCB))
			return nullptr;
		return node;
	}

	AstNodeExpr* Parser::parseObjectValue(AstNode* p, AstNodeTypeRef* type) {
		auto* node = createAst<AstNodeObjectValue>(p);
		node->type = type;
		type->parent = node;

		if(!this->checkToken(Token::LCB))
			return nullptr;

		do {
			if(this->token().type == Token::RCB)
				break;
			if(!this->parseObjectField(node))
				return nullptr;
		} while(this->checkToken(Token::COMMA, false));

		if(!this->checkToken(Token::RCB))
			return nullptr;

		return node;
	}

	bool Parser::parseObjectField(AstNodeObjectValue* node) {
		if(!this->checkToken(Token::ID, true, false))
			return false;

		const String key = this->token().value;
		this->nextToken();

		if(!this->checkToken(Token::ASSIGN))
			return false;

		AstNodeExpr* expr = this->parseExpr(node);
		if(expr == nullptr)
			return false;

		node->members[key] = expr;
		return true;
	}

	AstNodeExpr* Parser::parseIndexRef(AstNode* p, AstNodeExpr* primary) {
		auto* node = createAst<AstNodeArrayRef>(p);

		if(!this->checkToken(Token::LSB))
			return nullptr;

		node->key = this->parseExpr(node);
		if(node->key == nullptr)
			return nullptr;

		if(!this->checkToken(Token::RSB))
			return nullptr;

		node->obj = primary;
		primary->parent = node;
		return node;
	}

	AstNodeExpr* Parser::parseObjectRef(AstNode* p, AstNodeExpr* primary) {
		auto* node = createAst<AstNodeObjectRef>(p);

		if(!this->checkToken(Token::DOT))
			return nullptr;

		if(!this->checkToken(Token::ID, true, false))
			return nullptr;

		node->key = this->token().value;
		this->nextToken();

		node->obj = primary;
		primary->parent = node;
		return node;
	}

	AstNodeAnnotation* Parser::parseAnnotation(AstNode* p) {
		if(!this->checkToken(Token::AT))
			return nullptr;

		if(!this->checkToken(Token::ID, true, false))
			return nullptr;

		auto* node = createAst<AstNodeAnnotation>(p);
		node->name = this->token().value;
		this->nextToken();

		if(this->checkToken(Token::LRB, false)) {
			while(!this->checkToken(Token::RRB, false, false)) {
				if(!node->args.empty() && !this->checkToken(Token::COMMA))
					return nullptr;

				if(!this->checkToken(Token::ID, true, false))
					return nullptr;
				const String key = this->token().value;
				this->nextToken();

				if(!this->checkToken(Token::ASSIGN))
					return nullptr;

				AstNodeExpr* value = this->parseExpr(node);
				if(value == nullptr)
					return nullptr;
				node->args[key] = value;
			}

			if(!this->checkToken(Token::RRB))
				return nullptr;
		}

		return node;
	}

	bool Parser::parseAnnotations(AstNode* p, std::vector<AstNodeAnnotation*>& out) {
		out.clear();
		while(this->checkToken(Token::AT, false, false)) {
			auto* ann = this->parseAnnotation(p);
			if(ann == nullptr)
				return false;
			out.push_back(ann);
		}
		return true;
	}

	AstNodeStmt* Parser::parseStmt(AstNode* p) {
		std::vector<AstNodeAnnotation*> anns;
		if(!this->parseAnnotations(p, anns))
			return nullptr;

		AstNodeStmt* stmt = nullptr;
		bool semicolon = false;

		switch(this->token().type) {
			case Token::VAR:
			case Token::VAL:
				stmt = this->parseStmtSymbolDef(p);
			semicolon = true;
			break;
			case Token::BREAK:
				stmt = this->parseStmtBreak(p);
			semicolon = true;
			break;
			case Token::CONTINUE:
				stmt = this->parseStmtContinue(p);
			semicolon = true;
			break;
			case Token::RETURN:
				stmt = this->parseStmtReturn(p);
			semicolon = true;
			break;
			case Token::IF:
				stmt = reinterpret_cast<AstNodeStmt*>(this->parseStmtIf(p));
			break;
			case Token::FOR:
				stmt = reinterpret_cast<AstNodeStmt*>(this->parseStmtFor(p));
			break;
			case Token::WHILE:
				stmt = reinterpret_cast<AstNodeStmt*>(this->parseStmtWhile(p));
			break;
			case Token::SWITCH:
				stmt = reinterpret_cast<AstNodeStmt*>(this->parseStmtSwitch(p));
			break;
			case Token::LCB:
				stmt = this->parseStmtBlock(p);
			break;
			case Token::DROP:
				stmt = this->parseStmtDrop(p);
			semicolon = true;
			break;
			default:
				stmt = this->parseStmtAssignOrCall(p);
			semicolon = true;
		}

		if(stmt == nullptr)
			return nullptr;

		this->attachAnnotations(reinterpret_cast<AstNode*>(stmt), anns);

		if(semicolon && !this->checkToken(Token::SEMICOLON))
			return nullptr;

		return stmt;
	}

	AstNodeStructDef* Parser::parseStmtStructDef(AstNode* p) {
		if(!this->checkToken(Token::STRUCT))
			return nullptr;

		auto* node = createAst<AstNodeStructDef>(p);

		if(!this->checkToken(Token::ID, true, false))
			return nullptr;
		node->name = this->token().value;
		this->nextToken();

		if(!this->parseGenericDefs(p, node->genericDefs))
			return nullptr;

		if(this->checkToken(Token::COLON, false, false)) {
			this->error("struct cannot declare a schema clause (':'); use 'class' for Satisfies.");
			return nullptr;
		}

		if(!this->checkToken(Token::LCB))
			return nullptr;

		while(this->token().type != Token::RCB) {
			if(this->token().type == Token::FUNC) {
				this->error("struct cannot declare methods; use 'class'.");
				return nullptr;
			}
			if(!this->parseStmtStructMember(node))
				return nullptr;
			if(!this->checkToken(Token::SEMICOLON))
				return nullptr;
		}

		if(!this->checkToken(Token::RCB))
			return nullptr;

		return node;
	}

	bool Parser::parseStmtStructMember(AstNodeStructDef* p) {
		bool isConst = false;
		switch(this->token().type) {
			case Token::VAL:
				isConst = true;
				this->nextToken();
			break;
			case Token::VAR:
				isConst = false;
				this->nextToken();
			break;
			default:
				return false;
		}

		if(!this->checkToken(Token::ID, true, false))
			return false;

		const String& name = this->token().value;
		auto* node = p->addMember(name);
		if(node == nullptr) {
			this->errorTokenUnexpected();
			return false;
		}
		this->nextToken();

		if(!this->checkToken(Token::COLON))
			return false;

		node->type = this->parseType(p);
		if(node->type == nullptr)
			return false;

		node->isConst = isConst;

		if(this->checkToken(Token::ASSIGN, false)) {
			node->value = this->parseExpr(p);
			if(node->value == nullptr)
				return false;
		}
		return true;
	}

	AstNodeClassDef* Parser::parseStmtClassDef(AstNode* p) {
		if(!this->checkToken(Token::CLASS))
			return nullptr;

		auto* node = createAst<AstNodeClassDef>(p);

		if(!this->checkToken(Token::ID, true, false))
			return nullptr;
		node->name = this->token().value;
		this->nextToken();

		if(!this->parseGenericDefs(p, node->genericDefs))
			return nullptr;

		if(!this->parseSchemaClause(p, node->schemas))
			return nullptr;

		if(!this->checkToken(Token::LCB))
			return nullptr;

		while(this->token().type != Token::RCB) {
			if(this->token().type == Token::FUNC) {
				auto* method = this->parseFuncDef(node, true);
				if(method == nullptr)
					return nullptr;
				node->methods.push_back(dynamic_cast<AstNodeFuncDef*>(method));
			} else {
				if(!this->parseStmtClassMember(node))
					return nullptr;
				if(!this->checkToken(Token::SEMICOLON))
					return nullptr;
			}
		}

		if(!this->checkToken(Token::RCB))
			return nullptr;

		return node;
	}

	bool Parser::parseStmtClassMember(AstNodeClassDef* p) {
		bool isConst = false;
		switch(this->token().type) {
			case Token::VAL:
				isConst = true;
				this->nextToken();
			break;
			case Token::VAR:
				isConst = false;
				this->nextToken();
			break;
			default:
				return false;
		}

		if(!this->checkToken(Token::ID, true, false))
			return false;

		const String& name = this->token().value;
		auto* node = p->addMember(name);
		if(node == nullptr) {
			this->errorTokenUnexpected();
			return false;
		}
		this->nextToken();

		if(!this->checkToken(Token::COLON))
			return false;

		node->type = this->parseType(p);
		if(node->type == nullptr)
			return false;

		node->isConst = isConst;

		if(this->checkToken(Token::ASSIGN, false)) {
			node->value = this->parseExpr(p);
			if(node->value == nullptr)
				return false;
		}

		return true;
	}

	AstNodeEnumDef* Parser::parseStmtEnumDef(AstNode* p) {
		if(!this->checkToken(Token::ENUM))
			return nullptr;

		auto* node = createAst<AstNodeEnumDef>(p);

		if(!this->checkToken(Token::ID, true, false))
			return nullptr;
		node->name = this->token().value;
		this->nextToken();

		if(!this->checkToken(Token::LCB))
			return nullptr;

		int index = 0;
		do {
			if(this->token().type == Token::RCB)
				break;

			if(!this->checkToken(Token::ID, true, false))
				return nullptr;

			const String memName = this->token().value;
			if(node->members.find(memName) != node->members.end()) {
				this->errorTokenUnexpected();
				return nullptr;
			}
			this->nextToken();

			i32_t memValue = index;
			if(this->checkToken(Token::ASSIGN, false)) {
				auto memExpr = this->parseLiteralInt(node);
				if(memExpr == nullptr)
					return nullptr;
				auto memIntExpr = dynamic_cast<AstNodeLiteralInt*>(memExpr);
				memValue = static_cast<i32_t>(memIntExpr->value);
				index = memValue;
			}

			node->members[memName] = memValue;
			index += 1;
		} while(this->checkToken(Token::COMMA, false));

		if(!this->checkToken(Token::RCB))
			return nullptr;

		return node;
	}

	AstNodeSchemaDef* Parser::parseStmtSchemaDef(AstNode* p) {
		if(!this->checkToken(Token::SCHEMA))
			return nullptr;

		auto* node = createAst<AstNodeSchemaDef>(p);

		if(!this->checkToken(Token::ID, true, false))
			return nullptr;
		node->name = this->token().value;
		this->nextToken();

		if(!this->parseGenericDefs(p, node->genericDefs))
			return nullptr;

		if(!this->parseSchemaClause(p, node->bases))
			return nullptr;

		if(!this->checkToken(Token::LCB))
			return nullptr;

		while(this->token().type != Token::RCB) {
			if(!this->parseStmtSchemaMember(node))
				return nullptr;
		}

		if(!this->checkToken(Token::RCB))
			return nullptr;

		return node;
	}

	bool Parser::parseStmtSchemaMember(AstNodeSchemaDef* p) {
		if(!this->checkToken(Token::FUNC, false, false)) {
			this->errorTokenUnexpected();
			return false;
		}
		auto* method = this->parseFuncDef(p, false);
		if(method == nullptr)
			return false;
		auto* fn = dynamic_cast<AstNodeFuncDef*>(method);
		if(fn->funcBody.empty()) {
			if(!this->checkToken(Token::SEMICOLON))
				return false;
		}
		p->methods.push_back(fn);
		return true;
	}

	AstNodeMetaDef* Parser::parseStmtMetaDef(AstNode* p) {
		if(!this->checkToken(Token::META))
			return nullptr;

		auto* node = createAst<AstNodeMetaDef>(p);

		if(!this->checkToken(Token::ID, true, false))
			return nullptr;
		node->name = this->token().value;
		this->nextToken();

		if(!this->checkToken(Token::LCB))
			return nullptr;

		while(this->token().type != Token::RCB) {
			if(!this->parseStmtMetaField(node))
				return nullptr;
			if(!this->checkToken(Token::SEMICOLON))
				return nullptr;
		}

		if(!this->checkToken(Token::RCB))
			return nullptr;

		return node;
	}

	bool Parser::parseStmtMetaField(AstNodeMetaDef* p) {
		if(!this->checkToken(Token::VAR))
			return false;

		if(!this->checkToken(Token::ID, true, false))
			return false;

		const String& name = this->token().value;
		auto* node = p->addField(name);
		if(node == nullptr) {
			this->errorTokenUnexpected();
			return false;
		}
		this->nextToken();

		if(!this->checkToken(Token::COLON))
			return false;

		node->type = this->parseType(p);
		if(node->type == nullptr)
			return false;

		if(this->checkToken(Token::ASSIGN, false)) {
			node->value = this->parseExpr(p);
			if(node->value == nullptr)
				return false;
		}

		return true;
	}

	AstNodeSymbolDef* Parser::parseStmtSymbolDef(AstNode* p) {
		if(!this->checkToken(Token::VAR, false, false) && !this->checkToken(Token::VAL, false, false))
			return nullptr;

		auto* node = createAst<AstNodeSymbolDef>(p);
		node->variable = this->token().type == Token::VAR;
		this->nextToken();

		if(!this->checkToken(Token::ID, true, false))
			return nullptr;
		node->name = this->token().value;
		this->nextToken();

		if(this->checkToken(Token::COLON, false)) {
			node->type = this->parseType(p);
			if(node->type == nullptr)
				return nullptr;
		}

		if(this->checkToken(Token::ASSIGN, false)) {
			node->value = this->parseExpr(node);
			if(node->value == nullptr)
				return nullptr;
		}

		if(node->type == nullptr && node->value == nullptr) {
			this->error("'%s' needs an explicit type or an initializer.", node->name.cstr());
			return nullptr;
		}

		return node;
	}

	AstNodeContinue* Parser::parseStmtContinue(AstNode* p) {
		if(!this->checkToken(Token::CONTINUE))
			return nullptr;
		return createAst<AstNodeContinue>(p);
	}

	AstNodeBreak* Parser::parseStmtBreak(AstNode* p) {
		if(!this->checkToken(Token::BREAK))
			return nullptr;
		return createAst<AstNodeBreak>(p);
	}

	AstNodeReturn* Parser::parseStmtReturn(AstNode* p) {
		if(!this->checkToken(Token::RETURN))
			return nullptr;

		auto* node = createAst<AstNodeReturn>(p);
		if(this->checkToken(Token::SEMICOLON, false, false))
			return node;

		node->value = this->parseExpr(node);
		if(node->value == nullptr)
			return nullptr;

		return node;
	}

	AstNodeIf* Parser::parseStmtIf(AstNode* p) {
		if(!this->checkToken(Token::IF))
			return nullptr;

		auto* node = createAst<AstNodeIf>(p);

		if(!this->checkToken(Token::LRB))
			return nullptr;

		node->cond = this->parseExpr(node);
		if(node->cond == nullptr)
			return nullptr;

		if(!this->checkToken(Token::RRB))
			return nullptr;

		node->branchTrue = this->parseStmt(node);
		if(node->branchTrue == nullptr)
			return nullptr;

		if(this->checkToken(Token::ELSE, false)) {
			node->branchFalse = this->parseStmt(node);
			if(node->branchFalse == nullptr)
				return nullptr;
		}

		return node;
	}

	AstNodeFor* Parser::parseStmtFor(AstNode* p) {
		if(!this->checkToken(Token::FOR))
			return nullptr;

		auto* node = createAst<AstNodeFor>(p);

		if(!this->checkToken(Token::LRB))
			return nullptr;

		node->init = this->parseStmtSymbolDef(node);
		if(node->init == nullptr)
			return nullptr;
		if(!this->checkToken(Token::SEMICOLON))
			return nullptr;

		node->cond = this->parseExpr(node);
		if(node->cond == nullptr)
			return nullptr;
		if(!this->checkToken(Token::SEMICOLON))
			return nullptr;

		switch(this->token().type) {
			case Token::VAR:
			case Token::VAL:
				node->step = this->parseStmtSymbolDef(node);
			break;
			default:
				node->step = this->parseStmtAssignOrCall(node);
			break;
		}
		if(node->step == nullptr)
			return nullptr;

		if(!this->checkToken(Token::RRB))
			return nullptr;

		node->body = this->parseStmt(node);
		if(node->body == nullptr)
			return nullptr;

		return node;
	}

	AstNodeWhile* Parser::parseStmtWhile(AstNode* p) {
		if(!this->checkToken(Token::WHILE))
			return nullptr;

		auto* node = createAst<AstNodeWhile>(p);

		if(!this->checkToken(Token::LRB))
			return nullptr;

		node->cond = this->parseExpr(node);
		if(node->cond == nullptr)
			return nullptr;

		if(!this->checkToken(Token::RRB))
			return nullptr;

		node->body = this->parseStmt(node);
		if(node->body == nullptr)
			return nullptr;

		return node;
	}

	AstNodeSwitch* Parser::parseStmtSwitch(AstNode* p) {
		if(!this->checkToken(Token::SWITCH))
			return nullptr;

		auto* node = createAst<AstNodeSwitch>(p);

		if(!this->checkToken(Token::LRB))
			return nullptr;

		node->expr = this->parseExpr(node);
		if(node->expr == nullptr)
			return nullptr;

		if(!this->checkToken(Token::RRB))
			return nullptr;

		if(!this->checkToken(Token::LCB))
			return nullptr;

		bool hasDefault = false;
		while(!this->checkToken(Token::RCB, false, false)) {
			if(this->checkToken(Token::CASE, false)) {
				AstNodeSwitch::Case switchCase;
				switchCase.value = this->parseExpr(node);
				if(switchCase.value == nullptr)
					return nullptr;

				if(!this->checkToken(Token::COLON))
					return nullptr;

				while(this->token().type != Token::CASE
					&& this->token().type != Token::DEFAULT
					&& this->token().type != Token::RCB) {
					auto* stmt = this->parseStmt(node);
					if(stmt == nullptr)
						return nullptr;
					switchCase.body.push_back(stmt);
				}

				node->cases.push_back(switchCase);
			} else if(this->checkToken(Token::DEFAULT, false)) {
				if(hasDefault) {
					this->error("duplicate default in switch.");
					return nullptr;
				}
				hasDefault = true;
				if(!this->checkToken(Token::COLON))
					return nullptr;

				while(this->token().type != Token::CASE
					&& this->token().type != Token::DEFAULT
					&& this->token().type != Token::RCB) {
					auto* stmt = this->parseStmt(node);
					if(stmt == nullptr)
						return nullptr;
					node->defaultBody.push_back(stmt);
				}
			} else {
				this->errorTokenUnexpected();
				return nullptr;
			}
		}

		if(!this->checkToken(Token::RCB))
			return nullptr;

		return node;
	}

	AstNodeBlock* Parser::parseStmtBlock(AstNode* p) {
		if(!this->checkToken(Token::LCB))
			return nullptr;

		auto* node = createAst<AstNodeBlock>(p);

		while(!this->checkToken(Token::RCB, false, false)) {
			auto* stmt = this->parseStmt(node);
			if(stmt == nullptr)
				return nullptr;
			node->stmts.push_back(stmt);
			this->checkToken(Token::SEMICOLON, false);
		}

		if(!this->checkToken(Token::RCB))
			return nullptr;

		return node;
	}

	AstNodeExpr* Parser::parseMakeExpr(AstNode* p) {
		if(!this->checkToken(Token::MAKE))
			return nullptr;

		auto* node = createAst<AstNodeMakeExpr>(p);
		node->elementType = this->parseType(node);
		if(node->elementType == nullptr)
			return nullptr;

		if(this->checkToken(Token::LSB, false)) {
			node->count = this->parseExpr(node);
			if(node->count == nullptr)
				return nullptr;
			if(!this->checkToken(Token::RSB))
				return nullptr;
		}

		if(!this->parseMakeInitList(node))
			return nullptr;

		return node;
	}

	bool Parser::parseMakeInitList(AstNodeMakeExpr* node) {
		if(node == nullptr || !this->checkToken(Token::LCB))
			return false;

		while(!this->checkToken(Token::RCB, false, false)) {
			if(!node->inits.empty() && !this->checkToken(Token::COMMA))
				return false;

			AstNodeExpr* elem = this->parseExpr(node);
			if(elem == nullptr)
				return false;
			node->inits.push_back(elem);
		}

		return this->checkToken(Token::RCB);
	}

	AstNodeDropStmt* Parser::parseStmtDrop(AstNode* p) {
		if(!this->checkToken(Token::DROP))
			return nullptr;

		auto* node = createAst<AstNodeDropStmt>(p);
		node->target = this->parseExprSuffixed(node);
		if(node->target == nullptr)
			return nullptr;

		return node;
	}

	AstNodeStmt* Parser::parseStmtAssignOrCall(AstNode* p) {
		AstNodeExpr* left = this->parseExprSuffixed(p);
		if(left == nullptr)
			return nullptr;

		if(this->checkToken(Token::ASSIGN, false)) {
			auto* node = createAst<AstNodeAssign>(p);
			node->left = left;
			left->parent = node;
			node->right = this->parseExpr(node);
			if(node->right == nullptr)
				return nullptr;
			return node;
		}

		if(left->category == AstCategory::FUNC_REF) {
			auto* node = createAst<AstNodeInvoke>(p);
			node->expr = dynamic_cast<AstNodeFuncRef*>(left);
			left->parent = node;
			return node;
		}

		this->errorTokenUnexpected();
		return nullptr;
	}

	void Parser::nextToken() {
		scanner->nextToken();
	}

	Token& Parser::token() {
		return scanner->token();
	}

	Token& Parser::lookAheadToken() {
		return scanner->lookAheadToken();
	}

	bool Parser::checkToken(const Token::TokenType& tokenType, bool required, bool moveNext) {
		if(scanner->token().type != tokenType) {
			if(required)
				this->errorTokenUnexpected();
			return false;
		}
		if(moveNext)
			scanner->nextToken();
		return true;
	}

	AstUnaryOper Parser::checkUnaryOper(bool required, bool moveNext) {
		AstUnaryOper oper = AstUnaryOper::UNKNOWN;
		switch(scanner->token().type) {
			case Token::ADD:
				oper = AstUnaryOper::POS;
			break;
			case Token::SUB:
				oper = AstUnaryOper::NEG;
			break;
			case Token::NOT:
				oper = AstUnaryOper::NOT;
			break;
			case Token::FLIP:
				oper = AstUnaryOper::FLIP;
			break;
			default:
				break;
		}
		if(oper == AstUnaryOper::UNKNOWN) {
			if(required)
				this->errorTokenUnexpected();
			return oper;
		}
		if(moveNext)
			scanner->nextToken();
		return oper;
	}

	AstBinaryOper Parser::checkBinaryOper(int priority, bool required, bool moveNext) {
		AstBinaryOper oper = AstBinaryOper::UNKNOWN;
		switch(scanner->token().type) {
			case Token::OR2:
				oper = AstBinaryOper::OR;
			break;
			case Token::AND2:
				oper = AstBinaryOper::AND;
			break;
			case Token::EQ:
				oper = AstBinaryOper::EQ;
			break;
			case Token::GT:
				oper = AstBinaryOper::GT;
			break;
			case Token::LT:
				oper = AstBinaryOper::LT;
			break;
			case Token::GE:
				oper = AstBinaryOper::GE;
			break;
			case Token::LE:
				oper = AstBinaryOper::LE;
			break;
			case Token::NE:
				oper = AstBinaryOper::NE;
			break;
			case Token::ADD:
				oper = AstBinaryOper::ADD;
			break;
			case Token::SUB:
				oper = AstBinaryOper::SUB;
			break;
			case Token::MUL:
				oper = AstBinaryOper::MUL;
			break;
			case Token::DIV:
				oper = AstBinaryOper::DIV;
			break;
			case Token::MOD:
				oper = AstBinaryOper::MOD;
			break;
			case Token::AND:
				oper = AstBinaryOper::BIT_AND;
			break;
			case Token::OR:
				oper = AstBinaryOper::BIT_OR;
			break;
			case Token::XOR:
				oper = AstBinaryOper::BIT_XOR;
			break;
			case Token::SHIFT_L:
				oper = AstBinaryOper::SHIFT_L;
			break;
			case Token::SHIFT_R:
				oper = AstBinaryOper::SHIFT_R;
			break;
			default:
				break;
		}
		if((int) oper / 100 != priority)
			oper = AstBinaryOper::UNKNOWN;
		if(oper == AstBinaryOper::UNKNOWN) {
			if(required)
				this->errorTokenUnexpected();
			return oper;
		}
		if(moveNext)
			scanner->nextToken();
		return oper;
	}

	void Parser::error(const char* fmt, ...) {
		String message;
		_FormatVA(message, fmt);
		this->parseDiags.error(this->tokenSourceMap(), "%s", message.cstr());
		this->errorMsg = this->parseDiags.dump();
	}

	void Parser::errorTokenUnexpected() {
		Token& token = scanner->token();
		const char* value = token.value.cstr();
		if(token.type == Token::EOS)
			this->error("Unexpected eos");
		else if(token.type == Token::UNKNOWN)
			this->error("Lexical error '%s'", value);
		else
			this->error("Unexpected token '%s'", value);
	}

	void Parser::errorImportExists(const String& entry) {
		this->error("The import entry '%s' is already existed.", entry.cstr());
	}

	void Parser::errorExportExists(const String& entry) {
		this->error("The export entry '%s' is already existed.", entry.cstr());
	}

	const String& Parser::error() const {
		return errorMsg;
	}
}
