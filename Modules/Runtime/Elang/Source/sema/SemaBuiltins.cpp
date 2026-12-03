#include "SemaBuiltins.h"
#include "SemaModule.h"

namespace eokas
{
    SemaBuiltins::SemaBuiltins(SemaTypeRegistry* registry)
        : registry(registry)
    {
        // Operator capability schemas (eokas.kernel). Generic over <T> (or
        // <Index, Item> / <T, C>); members are not needed for code generation,
        // only the schema identity is used for operator dispatch & constraints.
        declareSchema("Add", {"T"});
        declareSchema("Sub", {"T"});
        declareSchema("Mul", {"T"});
        declareSchema("Div", {"T"});
        declareSchema("Mod", {"T"});
        declareSchema("Neg", {"T"});
        declareSchema("Equals", {"T"});
        declareSchema("Compare", {"T"});
        declareSchema("Assign", {"T"});
        declareSchema("Predicate", {"T"});
        declareSchema("BitOp", {"T"});
        declareSchema("IndexOp", {"Index", "Item"});
        declareSchema("Enumerable", {"T", "C"});
    }

    SemaBuiltins::~SemaBuiltins()
    {
        _DeleteList(types);
        _DeleteList(ownedTypes);
        schemas.clear();
    }

    SemaTypeSchema* SemaBuiltins::declareSchema(const String& name, const std::vector<String>& typeParams)
    {
        auto* s = new SemaTypeSchema(name);
        s->typeParams = typeParams;
        ownedTypes.push_back(s);
        schemas.insert(std::make_pair(name, s));
        return s;
    }

    SemaTypeSchema* SemaBuiltins::getSchema(const String& name) const
    {
        auto iter = schemas.find(name);
        return iter != schemas.end() ? iter->second : nullptr;
    }

    void SemaBuiltins::inject(SemaModule* module)
    {
        SemaScope* root = module->getRoot();

        // primitive type names
        const char* PRIMS[] = {
            "void", "Bool", "String",
            "I8", "I16", "I32", "I64",
            "U8", "U16", "U32", "U64",
            "F32", "F64",
        };
        for (const char* p : PRIMS)
        {
            String name(p);
            auto* sym = new SemaTypeSymbol();
            sym->name = name;
            sym->type = registry->getPrimitive(name);
            sym->isBuiltin = true;
            types.push_back(sym);
            root->addType(sym);
        }

        // schema names
        for (auto& pair : schemas)
        {
            auto* sym = new SemaTypeSymbol();
            sym->name = pair.first;
            sym->type = pair.second;
            sym->isBuiltin = true;
            types.push_back(sym);
            root->addType(sym);
        }
    }

    String SemaBuiltins::binaryOpSchema(AstBinaryOper op)
    {
        switch (op)
        {
            case AstBinaryOper::ADD: return "Add";
            case AstBinaryOper::SUB: return "Sub";
            case AstBinaryOper::MUL: return "Mul";
            case AstBinaryOper::DIV: return "Div";
            case AstBinaryOper::MOD: return "Mod";
            case AstBinaryOper::EQ:
            case AstBinaryOper::NE: return "Equals";
            case AstBinaryOper::LT:
            case AstBinaryOper::GT:
            case AstBinaryOper::LE:
            case AstBinaryOper::GE: return "Compare";
            case AstBinaryOper::AND:
            case AstBinaryOper::OR: return "Predicate";
            case AstBinaryOper::BIT_AND:
            case AstBinaryOper::BIT_OR:
            case AstBinaryOper::BIT_XOR:
            case AstBinaryOper::SHIFT_L:
            case AstBinaryOper::SHIFT_R: return "BitOp";
            default: return "";
        }
    }

    String SemaBuiltins::binaryOpMethod(AstBinaryOper op)
    {
        switch (op)
        {
            case AstBinaryOper::ADD: return "add";
            case AstBinaryOper::SUB: return "sub";
            case AstBinaryOper::MUL: return "mul";
            case AstBinaryOper::DIV: return "div";
            case AstBinaryOper::MOD: return "mod";
            case AstBinaryOper::EQ: return "equals";
            case AstBinaryOper::NE: return "equals";
            case AstBinaryOper::LT:
            case AstBinaryOper::GT:
            case AstBinaryOper::LE:
            case AstBinaryOper::GE: return "compare";
            case AstBinaryOper::AND: return "and";
            case AstBinaryOper::OR: return "or";
            case AstBinaryOper::BIT_AND: return "bitAnd";
            case AstBinaryOper::BIT_OR: return "bitOr";
            case AstBinaryOper::BIT_XOR: return "bitXor";
            case AstBinaryOper::SHIFT_L: return "bitShl";
            case AstBinaryOper::SHIFT_R: return "bitShr";
            default: return "";
        }
    }

    String SemaBuiltins::unaryOpSchema(AstUnaryOper op)
    {
        switch (op)
        {
            case AstUnaryOper::NEG: return "Neg";
            case AstUnaryOper::NOT: return "Predicate";
            case AstUnaryOper::FLIP: return "BitOp";
            default: return "";
        }
    }

    String SemaBuiltins::unaryOpMethod(AstUnaryOper op)
    {
        switch (op)
        {
            case AstUnaryOper::NEG: return "neg";
            case AstUnaryOper::NOT: return "not";
            case AstUnaryOper::FLIP: return "bitFlip";
            default: return "";
        }
    }
}
