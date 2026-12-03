#ifndef _EOKAS_AST_OBJECT_H_
#define _EOKAS_AST_OBJECT_H_

#include "Header.h"
#include "Nodes.h"

namespace eokas
{
	class AstScope
	{
		AstNodeFuncDef* func;
		AstScope* parent;
		std::list<AstScope*> children;
		std::map<String, AstNodeSymbolDef*> symbols;

	public:
		AstScope(AstNodeFuncDef* func, AstScope* parent)
			: func(func), parent(parent), children(), symbols()
		{ }

		virtual ~AstScope()
		{
			this->func = nullptr;
			this->parent = nullptr;
			_DeleteList(this->children);
			this->symbols.clear();
		}
		
		AstScope* addChild(AstNodeFuncDef* func = nullptr)
		{
			func = func != nullptr ? func : this->func;
			auto* child = new AstScope(func, this);
			this->children.push_back(child);
			return child;
		}
		
		AstNodeSymbolDef* getSymbol(const String& name, bool lookup = true)
		{
			if(!lookup)
			{
				auto iter = this->symbols.find(name);
				if(iter != this->symbols.end())
					return iter->second;
				return nullptr;
			}

			for (auto scope = this; scope != nullptr; scope = scope->parent)
			{
				auto iter = scope->symbols.find(name);
				if(iter != scope->symbols.end())
					return iter->second;
			}

			return nullptr;
		}

		void setSymbol(const String& name, AstNodeSymbolDef* symbol)
		{
			this->symbols.insert(std::make_pair(name, symbol));
		}
	};
}

#endif //_EOKAS_AST_OBJECT_H_
