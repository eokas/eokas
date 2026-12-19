#include "SemaBuiltins.h"
#include "SemaModule.h"
#include "SemaTypeBuiltin.h"
#include "SemaScope.h"

namespace eokas
{
    SemaBuiltins::SemaBuiltins(SemaTypeRegistry* registry)
        : registry(registry)
    {
    }

    SemaBuiltins::~SemaBuiltins()
    {
        _DeleteList(types);
        schemas.clear();
    }

    bool SemaBuiltins::bindFromKernel(SemaModule* kernel, String& error)
    {
        error = "";
        schemas.clear();
        closedSchemas.clear();
        kernelModule = nullptr;
        if (kernel == nullptr)
        {
            error = "eokas.kernel module was not analyzed.";
            return false;
        }

        for (auto& pair : kernel->exportedTypes)
        {
            SemaTypeSymbol* sym = pair.second;
            if (sym == nullptr || sym->type == nullptr || !sym->type->isSchema())
                continue;
            auto* sc = static_cast<SemaTypeSchema*>(sym->type);
            sc->isKernel = true;
            schemas[pair.first] = sc;
        }

        if (schemas.empty())
        {
            error = "eokas.kernel does not export any schema types.";
            return false;
        }
        kernelModule = kernel;
        return true;
    }

    static SemaType* kernelGenericT(SemaModule* kernel, SemaScope* scope)
    {
        auto* tSym = kernel->newTypeSymbol();
        tSym->name = "T";
        tSym->type = kernel->newType<SemaTypeGenericParam>("T");
        scope->addType(tSym);
        return tSym->type;
    }

    static void installKernelHeapFunc(SemaModule* kernel, SemaTypeRegistry* registry, const String& name, bool isMake)
    {
        auto* func = kernel->newFunc();
        func->name = name;
        func->isIntrinsic = true;
        func->typeParams.push_back("T");

        SemaScope* scope = kernel->newScope(SemaScopeKind::FUNCTION, kernel->getRoot());
        func->scope = scope;
        SemaType* tParam = kernelGenericT(kernel, scope);
        SemaType* heapT = kernel->newType<SemaTypeHeap>(tParam);

        auto* ft = kernel->newType<SemaTypeFunc>("func");
        ft->typeParams = func->typeParams;
        ft->typeParamConstrains.push_back({});

        SemaFunc::Param p;
        p.variable = false;
        if (isMake)
        {
            p.name = "count";
            p.type = registry->typeU64();
            func->ret = heapT;
        }
        else
        {
            p.name = "heap";
            p.type = heapT;
            func->ret = registry->typeVoid();
        }
        func->params.push_back(p);
        ft->params.push_back(p.type);
        ft->paramVariable.push_back(false);
        ft->ret = func->ret;
        func->type = ft;

        auto* psym = kernel->newValueSymbol();
        psym->name = p.name;
        psym->type = p.type;
        psym->scope = scope;
        scope->addValue(psym);

        auto* sym = kernel->newValueSymbol();
        sym->name = name;
        sym->type = ft;
        sym->func = func;
        sym->exported = true;
        sym->scope = kernel->getRoot();
        kernel->getRoot()->addValue(sym);
        kernel->exportedValues[name] = sym;

        auto* d = kernel->newDecl(SemaDeclKind::FUNC);
        d->func = func;
        kernel->toplevels().push_back(d);
    }

    void SemaBuiltins::installKernelHeapExports(SemaModule* kernel)
    {
        if (kernel == nullptr || kernel->getName() != "eokas.kernel")
            return;
        if (kernel->exportedValues.find("make") != kernel->exportedValues.end())
            return;
        installKernelHeapFunc(kernel, registry, "make", true);
        installKernelHeapFunc(kernel, registry, "drop", false);
    }

    SemaTypeSchema* SemaBuiltins::getSchema(const String& name) const
    {
        auto iter = schemas.find(name);
        return iter != schemas.end() ? iter->second : nullptr;
    }

    SemaTypeSchema* SemaBuiltins::closedSchema(const String& name, SemaType* arg)
    {
        SemaTypeSchema* tpl = this->getSchema(name);
        if (tpl == nullptr || arg == nullptr)
            return nullptr;
        if (tpl->typeParams.empty())
            return tpl;
        if (kernelModule == nullptr)
            return nullptr;

        String key = name + "<" + SemaTypeRegistry::describe(arg) + ">";
        auto cached = closedSchemas.find(key);
        if (cached != closedSchemas.end())
            return cached->second;

        auto subst = [arg](SemaType* t) -> SemaType*
        {
            if (t != nullptr && t->isGenericParam())
                return arg;
            return t;
        };

        auto* inst = kernelModule->newType<SemaTypeSchema>(tpl->getName());
        inst->typeArgs.push_back(arg);
        inst->origin = tpl;
        inst->isKernel = true;
        inst->node = tpl->node;
        for (const auto& m : tpl->methods)
        {
            SemaTypeSchema::Method mm;
            mm.name = m.name;
            if (m.type != nullptr)
            {
                auto* ft = kernelModule->newType<SemaTypeFunc>("func");
                ft->ret = subst(m.type->ret);
                for (auto* p : m.type->params)
                    ft->params.push_back(subst(p));
                ft->paramVariable = m.type->paramVariable;
                mm.type = ft;
            }
            inst->methods.push_back(mm);
            inst->effective.push_back(mm);

            SemaTypeSchema::Member sm;
            sm.name = mm.name;
            sm.type = mm.type;
            sm.isFunc = true;
            inst->members.push_back(sm);
        }
        inst->effectiveReady = true;
        closedSchemas[key] = inst;
        return inst;
    }

    bool SemaBuiltins::isKernelSchema(SemaTypeSchema* schema) const
    {
        if (schema == nullptr)
            return false;
        if (schema->isKernel)
            return true;
        if (schema->origin != nullptr && schema->origin->isKernel)
            return true;
        return getSchema(schema->getName()) != nullptr;
    }

    void SemaBuiltins::inject(SemaModule* module)
    {
        SemaScope* root = module->getRoot();

        for (SemaTypePrimitive* prim : registry->primitives())
        {
            auto* sym = new SemaTypeSymbol();
            sym->name = prim->getName();
            sym->type = prim;
            sym->isBuiltin = true;
            types.push_back(sym);
            root->addType(sym);
        }

        // schema names (present only after bindFromKernel)
        for (auto& pair : schemas)
        {
            auto* sym = new SemaTypeSymbol();
            sym->name = pair.first;
            sym->type = pair.second;
            sym->isBuiltin = true;
            types.push_back(sym);
            root->addType(sym);
        }

        if (kernelModule != nullptr)
        {
            for (auto& pair : kernelModule->exportedTypes)
            {
                SemaTypeSymbol* src = pair.second;
                if (src == nullptr || src->type == nullptr || src->type->isSchema())
                    continue;
                auto* sym = new SemaTypeSymbol();
                sym->name = pair.first;
                sym->type = src->type;
                sym->isBuiltin = true;
                types.push_back(sym);
                root->addType(sym);
            }
            // make / drop stay in eokas.kernel exports; callers must import eokas.kernel.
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
