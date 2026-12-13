#ifndef _EOKAS_AST_FACTORY_H_
#define _EOKAS_AST_FACTORY_H_

#include "Header.h"
#include "Nodes.h"

#include <concepts>

namespace eokas
{
#if __cplusplus >= 202002L
	template<typename T>
	concept AstConceptNode = std::is_base_of<AstNode, T>::value;
#else
#define AstConceptNode typename
#endif
	
	class AstFactory
	{
		std::vector<AstNode*> nodes = {};

	public:
		virtual ~AstFactory()
		{
			this->clear();
		}
		
		void clear()
		{
			_DeleteList(nodes);
		}
		
		template<AstConceptNode Node>
		Node* create(AstNode* parent)
		{
			auto* node = new Node(parent);
			this->nodes.push_back(node);
			return node;
		}
	};
}

#endif //_EOKAS_AST_FACTORY_H_
