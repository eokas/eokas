#include "./CppBackend.h"
#include "../sema/SemaSatisfaction.h"

namespace eokas
{
    /*
    ============================================================================
    ==== output helpers
    ============================================================================
    */
    String CppBackend::indent() const
    {
        return String(' ', (size_t) mIndent * 4);
    }

    void CppBackend::line(const String& s)
    {
        if (s.isEmpty())
        {
            mOut << "\n";
            return;
        }
        mOut << this->indent().cstr() << s.cstr() << "\n";
    }

    void CppBackend::raw(const String& s)
    {
        mOut << s.cstr();
    }

    /*
    ============================================================================
    ==== entry
    ============================================================================
    */
    void CppBackend::emitPreamble()
    {
        this->line("// Target standard: C++20 (sema-driven backend)");
        this->line("#include <cstdint>");
        this->line("#include <string>");
        this->line("#include <vector>");
        this->line("#include <functional>");
        this->line("#include <utility>");
        this->line("#include <memory>");
        this->line("#include <iostream>");
        this->line("");
    }

    void CppBackend::emitRuntimeBegin()
    {
        this->line("namespace eokas_rt {");
        this->line("");
        mIndent++;
    }

    void CppBackend::emitRuntimeEnd()
    {
        mIndent--;
        this->line("} // namespace eokas_rt");
        this->line("");
    }

    void CppBackend::emitHostMain()
    {
        this->line("int main(int argc, char** argv) {");
        mIndent++;
        this->line("std::vector<std::string> args;");
        this->line("for (int i = 1; i < argc; ++i)");
        this->line("    args.emplace_back(argv[i]);");
        this->line("return static_cast<int>(eokas_rt::eokas_entry(args));");
        mIndent--;
        this->line("}");
        this->line("");
    }

    bool CppBackend::emitCPrototype(SemaFunc* func)
    {
        if (func == nullptr)
            return true;

        String ret = this->genCType(func->ret);
        String params;
        for (size_t i = 0; i < func->params.size(); i++)
        {
            if (i > 0)
                params += ", ";
            params += this->genCType(func->params[i].type);
            params += " ";
            params += func->params[i].name;
        }
        if (func->type != nullptr && func->type->varg)
        {
            if (!params.isEmpty())
                params += ", ";
            params += "...";
        }
        String proto = String::format("%s %s(%s);", ret.cstr(), func->name.cstr(), params.cstr());
        if (func->externC)
            proto = String("extern \"C\" ") + proto;
        this->line(proto);
        return true;
    }

    bool CppBackend::emitCPrototypes(const std::vector<SemaModule*>& modules)
    {
        bool any = false;
        for (SemaModule* module : modules)
        {
            if (module == nullptr || !module->isC)
                continue;
            if (!any)
                any = true;
            this->line(String::format("// C++ module: %s", module->getName().cstr()));
            for (SemaDecl* decl : module->toplevels())
            {
                if (decl == nullptr || decl->kind != SemaDeclKind::FUNC)
                    continue;
                if (!this->emitCPrototype(decl->func))
                    return false;
            }
        }
        if (any)
            this->line("");
        return true;
    }

    bool CppBackend::emitModule(SemaModule* module)
    {
        if (module == nullptr)
        {
            mError = "module is null.";
            return false;
        }
        if (module->isC)
            return true;

        mModule = module;
        this->line(String::format("// Generated from eokas module: %s", module->getName().cstr()));
        for (SemaDecl* decl : module->toplevels())
        {
            if (!this->genDecl(decl))
                return false;
        }
        this->line("");
        return true;
    }

    String CppBackend::generate(SemaModule* module)
    {
        mOut.str("");
        mOut.clear();
        mIndent = 0;
        mError.clear();
        mHasEntry = false;

        if (module == nullptr)
        {
            mError = "module is null.";
            return "";
        }

        this->emitPreamble();
        this->emitRuntimeBegin();
        if (!this->emitModule(module))
            return "";
        this->emitRuntimeEnd();
        if (mHasEntry)
            this->emitHostMain();
        return String(mOut.str());
    }

    String CppBackend::generateProgram(const std::vector<SemaModule*>& modules)
    {
        mOut.str("");
        mOut.clear();
        mIndent = 0;
        mError.clear();
        mHasEntry = false;

        if (modules.empty())
        {
            mError = "no modules to generate.";
            return "";
        }

        this->emitPreamble();
        if (!this->emitCPrototypes(modules))
            return "";
        this->emitRuntimeBegin();
        for (SemaModule* module : modules)
        {
            if (!this->emitModule(module))
                return "";
        }
        this->emitRuntimeEnd();
        if (mHasEntry)
            this->emitHostMain();
        return String(mOut.str());
    }

    /*
    ============================================================================
    ==== declarations
    ============================================================================
    */
    bool CppBackend::genDecl(SemaDecl* decl)
    {
        if (decl == nullptr)
            return true;

        switch (decl->kind)
        {
            case SemaDeclKind::STRUCT:
                return this->genStruct(static_cast<SemaTypeStruct*>(decl->type));
            case SemaDeclKind::ENUM:
                return this->genEnum(static_cast<SemaTypeEnum*>(decl->type));
            case SemaDeclKind::SCHEMA:
                return this->genSchema(static_cast<SemaTypeSchema*>(decl->type));
            case SemaDeclKind::META:
                return this->genMeta(decl->meta);
            case SemaDeclKind::FUNC:
                return this->genFunc(decl->func);
            case SemaDeclKind::SYMBOL:
                return this->genGlobal(decl->symbol);
            default:
                return true;
        }
    }

    bool CppBackend::genStruct(SemaTypeStruct* type)
    {
        if (type == nullptr)
            return false;

        if (!type->typeParams.empty())
        {
            String tps;
            for (size_t i = 0; i < type->typeParams.size(); i++)
            {
                if (i > 0) tps += ", ";
                tps += "typename ";
                tps += type->typeParams[i];
            }
            this->line(String::format("template<%s>", tps.cstr()));
        }

        String head = String::format("struct %s", type->getName().cstr());
        if (!type->schemas.empty())
        {
            head += " : ";
            for (size_t i = 0; i < type->schemas.size(); i++)
            {
                if (i > 0) head += ", ";
                head += "public ";
                head += this->genSchemaIfaceName(type->schemas[i]);
            }
        }
        head += " {";
        this->line(head);
        mIndent++;

        for (auto& f : type->fields)
        {
            String decl;
            if (f.isConst)
                decl += "const ";
            decl += this->genType(f.type);
            decl += " ";
            decl += f.name;
            if (f.value != nullptr)
            {
                decl += " = ";
                decl += this->coerceExpr(f.value, f.type);
            }
            decl += ";";
            this->line(decl);
        }

        this->line(String::format("%s() = default;", type->getName().cstr()));
        if (!type->fields.empty())
        {
            String ctorParams;
            String ctorInits;
            for (size_t i = 0; i < type->fields.size(); i++)
            {
                if (i > 0)
                {
                    ctorParams += ", ";
                    ctorInits += ", ";
                }
                ctorParams += this->genType(type->fields[i].type);
                ctorParams += " ";
                ctorParams += type->fields[i].name;
                ctorParams += "_";
                ctorInits += type->fields[i].name;
                ctorInits += "(";
                ctorInits += type->fields[i].name;
                ctorInits += "_)";
            }
            this->line(String::format("%s(%s) : %s {}", type->getName().cstr(), ctorParams.cstr(), ctorInits.cstr()));
        }

        for (auto* method : type->methods)
        {
            if (method == nullptr)
                continue;
            bool isOverride = false;
            for (auto* sc : type->schemas)
            {
                if (SemaSatisfaction::findEffective(sc, method->name) != nullptr)
                {
                    isOverride = true;
                    break;
                }
            }
            this->line(this->genFuncSignature(method->name, method, true, isOverride));
            this->genFuncBody(method);
        }

        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppBackend::genEnum(SemaTypeEnum* type)
    {
        if (type == nullptr)
            return false;

        this->line(String::format("enum class %s {", type->getName().cstr()));
        mIndent++;
        for (auto& m : type->members)
        {
            this->line(String::format("%s = %d,", m.first.cstr(), (int) m.second));
        }
        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppBackend::genSchema(SemaTypeSchema* type)
    {
        if (type == nullptr)
            return false;

        this->line(String::format("// schema %s (契约); value type is std::shared_ptr<%s>",
            type->getName().cstr(), type->getName().cstr()));

        if (!type->typeParams.empty())
        {
            String tps;
            for (size_t i = 0; i < type->typeParams.size(); i++)
            {
                if (i > 0) tps += ", ";
                tps += "typename ";
                tps += type->typeParams[i];
            }
            this->line(String::format("template<%s>", tps.cstr()));
        }

        String head = String::format("struct %s", type->getName().cstr());
        if (!type->bases.empty())
        {
            head += " : ";
            for (size_t i = 0; i < type->bases.size(); i++)
            {
                if (i > 0) head += ", ";
                head += "public ";
                head += this->genSchemaIfaceName(type->bases[i]);
            }
        }
        head += " {";
        this->line(head);
        mIndent++;
        this->line(String::format("virtual ~%s() = default;", type->getName().cstr()));

        const auto& methods = !type->effective.empty() ? type->effective : type->methods;
        for (const auto& m : methods)
        {
            if (m.type == nullptr)
                continue;
            bool fromBase = false;
            for (auto* b : type->bases)
            {
                if (SemaSatisfaction::findEffective(b, m.name) != nullptr)
                {
                    fromBase = true;
                    break;
                }
            }
            if (fromBase)
                continue;

            String ret = this->genType(m.type->ret);
            String params;
            for (size_t i = 0; i < m.type->params.size(); i++)
            {
                if (i > 0) params += ", ";
                params += this->genType(m.type->params[i]);
                params += String::format(" a%d", (int) i);
            }
            this->line(String::format("virtual %s %s(%s) = 0;", ret.cstr(), m.name.cstr(), params.cstr()));
        }

        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppBackend::genMeta(SemaMeta* meta)
    {
        if (meta == nullptr)
            return false;

        this->line(String::format("// meta %s", meta->name.cstr()));
        this->line(String::format("struct %s {", meta->name.cstr()));
        mIndent++;
        for (auto& f : meta->fields)
        {
            String decl = this->genType(f.type);
            decl += " ";
            decl += f.name;
            if (f.value != nullptr)
            {
                decl += " = ";
                decl += this->genExpr(f.value);
            }
            decl += ";";
            this->line(decl);
        }
        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppBackend::genGlobal(SemaStmtSymbolDef* sym)
    {
        if (sym == nullptr)
            return false;

        String decl;
        if (!sym->mutability)
            decl += "const ";
        decl += this->genType(sym->type);
        decl += " ";
        decl += sym->name;
            if (sym->value != nullptr)
            {
                decl += " = ";
                decl += this->coerceExpr(sym->value, sym->type);
            }
        decl += ";";
        this->line(decl);
        this->line("");
        return true;
    }

    bool CppBackend::genFunc(SemaFunc* func)
    {
        if (func == nullptr)
            return false;

        if (!func->typeParams.empty())
        {
            String tps;
            for (size_t i = 0; i < func->typeParams.size(); i++)
            {
                if (i > 0) tps += ", ";
                tps += "typename ";
                tps += func->typeParams[i];
            }
            this->line(String::format("template<%s>", tps.cstr()));
        }

        if (func->isMain)
        {
            mHasEntry = true;
            this->line("std::int32_t eokas_entry(const std::vector<std::string>& args) {");
            mIndent++;
            for (auto* stmt : func->body)
            {
                if (!this->genStmt(stmt))
                    return false;
            }
            this->line("return 0;");
            mIndent--;
            this->line("}");
            this->line("");
            return true;
        }

        this->line(this->genFuncSignature(func->name, func));
        if (!this->genFuncBody(func))
            return false;
        this->line("");
        return true;
    }

    /*
    ============================================================================
    ==== types
    ============================================================================
    */
    String CppBackend::genType(SemaType* type)
    {
        if (type == nullptr)
            return "void";

        switch (type->getKind())
        {
            case SemaTypeKind::PRIMITIVE:
            {
                auto p = static_cast<SemaTypePrimitive*>(type)->prim;
                switch (p)
                {
                    case SemaPrimitiveKind::PRIM_VOID: return "void";
                    case SemaPrimitiveKind::PRIM_BOOL: return "bool";
                    case SemaPrimitiveKind::PRIM_STRING: return "std::string";
                    case SemaPrimitiveKind::PRIM_I8: return "std::int8_t";
                    case SemaPrimitiveKind::PRIM_I16: return "std::int16_t";
                    case SemaPrimitiveKind::PRIM_I32: return "std::int32_t";
                    case SemaPrimitiveKind::PRIM_I64: return "std::int64_t";
                    case SemaPrimitiveKind::PRIM_U8: return "std::uint8_t";
                    case SemaPrimitiveKind::PRIM_U16: return "std::uint16_t";
                    case SemaPrimitiveKind::PRIM_U32: return "std::uint32_t";
                    case SemaPrimitiveKind::PRIM_U64: return "std::uint64_t";
                    case SemaPrimitiveKind::PRIM_F32: return "float";
                    case SemaPrimitiveKind::PRIM_F64: return "double";
                }
                return "void";
            }
            case SemaTypeKind::FUNC:
            {
                auto f = static_cast<SemaTypeFunc*>(type);
                String ret = this->genType(f->ret);
                String params;
                for (size_t i = 0; i < f->params.size(); i++)
                {
                    if (i > 0) params += ", ";
                    params += this->genType(f->params[i]);
                }
                return String::format("std::function<%s(%s)>", ret.cstr(), params.cstr());
            }
            case SemaTypeKind::ARRAY:
            {
                auto h = static_cast<SemaTypeHandle*>(type);
                return String::format("std::vector<%s>", this->genType(h->element).cstr());
            }
            case SemaTypeKind::REF:
            {
                auto h = static_cast<SemaTypeHandle*>(type);
                return this->genType(h->element) + "*";
            }
            case SemaTypeKind::STRUCT:
            {
                auto s = static_cast<SemaTypeStruct*>(type);
                if (s->typeArgs.empty())
                    return s->getName();
                String r = s->getName();
                r += "<";
                for (size_t i = 0; i < s->typeArgs.size(); i++)
                {
                    if (i > 0) r += ", ";
                    r += this->genType(s->typeArgs[i]);
                }
                r += ">";
                return r;
            }
            case SemaTypeKind::SCHEMA:
                return String::format("std::shared_ptr<%s>", this->genSchemaIfaceName(static_cast<SemaTypeSchema*>(type)).cstr());
            case SemaTypeKind::ENUM:
            case SemaTypeKind::GENERIC_PARAM:
                return type->getName();
            case SemaTypeKind::ERROR_TYPE:
                return "/*error*/ void";
            default:
                return "void";
        }
    }

    String CppBackend::genCType(SemaType* type)
    {
        if (type == nullptr)
            return "void";
        if (type->isString())
            return "const char*";
        return this->genType(type);
    }

    bool CppBackend::isExternCCallee(SemaExpr* callee)
    {
        if (callee == nullptr || callee->kind != SemaExprKind::SYMBOL_REF)
            return false;
        auto* ref = static_cast<SemaExprSymbolRef*>(callee);
        return ref->symbol != nullptr && (ref->symbol->nativeImport || ref->symbol->externC);
    }

    String CppBackend::genSchemaIfaceName(SemaTypeSchema* type)
    {
        if (type == nullptr)
            return "void";
        if (type->typeArgs.empty())
            return type->getName();
        String r = type->getName();
        r += "<";
        for (size_t i = 0; i < type->typeArgs.size(); i++)
        {
            if (i > 0) r += ", ";
            r += this->genType(type->typeArgs[i]);
        }
        r += ">";
        return r;
    }

    String CppBackend::coerceExpr(SemaExpr* expr, SemaType* dest)
    {
        String e = this->genExpr(expr);
        if (expr == nullptr || dest == nullptr || expr->type == nullptr)
            return e;
        if (dest->isSchema() && expr->type->isStruct())
        {
            auto* sc = static_cast<SemaTypeSchema*>(dest);
            String iface = this->genSchemaIfaceName(sc);
            String concrete = this->genType(expr->type);
            return String::format("std::static_pointer_cast<%s>(std::make_shared<%s>(%s))",
                iface.cstr(), concrete.cstr(), e.cstr());
        }
        return e;
    }

    String CppBackend::genFuncSignature(const String& name, SemaFunc* func, bool isMethod, bool isOverride)
    {
        String ret = this->genType(func->ret);
        String params;
        for (size_t i = 0; i < func->params.size(); i++)
        {
            if (i > 0) params += ", ";
            params += this->genType(func->params[i].type);
            params += " ";
            params += func->params[i].name;
        }
        if (isMethod && isOverride)
            return String::format("%s %s(%s) override {", ret.cstr(), name.cstr(), params.cstr());
        if (isMethod)
            return String::format("%s %s(%s) {", ret.cstr(), name.cstr(), params.cstr());
        return String::format("%s %s(%s) {", ret.cstr(), name.cstr(), params.cstr());
    }

    bool CppBackend::genFuncBody(SemaFunc* func)
    {
        mIndent++;
        for (auto* stmt : func->body)
        {
            if (!this->genStmt(stmt))
                return false;
        }
        mIndent--;
        this->line("}");
        return true;
    }

    /*
    ============================================================================
    ==== statements
    ============================================================================
    */
    bool CppBackend::genStmt(SemaStmt* stmt)
    {
        if (stmt == nullptr)
            return true;

        switch (stmt->kind)
        {
            case SemaStmtKind::BLOCK: return this->genBlock(static_cast<SemaStmtBlock*>(stmt));
            case SemaStmtKind::SYMBOL_DEF: return this->genSymbolDef(static_cast<SemaStmtSymbolDef*>(stmt));
            case SemaStmtKind::ASSIGN: return this->genAssign(static_cast<SemaStmtAssign*>(stmt));
            case SemaStmtKind::RETURN: return this->genReturn(static_cast<SemaStmtReturn*>(stmt));
            case SemaStmtKind::IF: return this->genIf(static_cast<SemaStmtIf*>(stmt));
            case SemaStmtKind::FOR: return this->genFor(static_cast<SemaStmtFor*>(stmt));
            case SemaStmtKind::WHILE: return this->genWhile(static_cast<SemaStmtWhile*>(stmt));
            case SemaStmtKind::SWITCH: return this->genSwitch(static_cast<SemaStmtSwitch*>(stmt));
            case SemaStmtKind::BREAK: this->line("break;"); return true;
            case SemaStmtKind::CONTINUE: this->line("continue;"); return true;
            case SemaStmtKind::INVOKE: return this->genInvoke(static_cast<SemaStmtInvoke*>(stmt));
            default: return true;
        }
    }

    bool CppBackend::genBlock(SemaStmtBlock* stmt)
    {
        this->line("{");
        mIndent++;
        for (auto* s : stmt->stmts)
        {
            if (!this->genStmt(s))
                return false;
        }
        mIndent--;
        this->line("}");
        return true;
    }

    bool CppBackend::genSymbolDef(SemaStmtSymbolDef* stmt)
    {
        this->line(this->genStmtInline(stmt) + ";");
        return true;
    }

    bool CppBackend::genAssign(SemaStmtAssign* stmt)
    {
        this->line(this->genStmtInline(stmt) + ";");
        return true;
    }

    bool CppBackend::genReturn(SemaStmtReturn* stmt)
    {
        if (stmt->value != nullptr)
            this->line(String::format("return %s;", this->coerceExpr(stmt->value, stmt->expectedType).cstr()));
        else
            this->line("return;");
        return true;
    }

    bool CppBackend::genIf(SemaStmtIf* stmt)
    {
        this->line(String::format("if (%s)", this->genExpr(stmt->cond).cstr()));
        if (stmt->branchTrue != nullptr)
        {
            bool brace = stmt->branchTrue->kind == SemaStmtKind::BLOCK;
            if (!brace) mIndent++;
            if (!this->genStmt(stmt->branchTrue)) return false;
            if (!brace) mIndent--;
        }
        else
        {
            this->line("{}");
        }

        if (stmt->branchFalse != nullptr)
        {
            this->line("else");
            bool brace = stmt->branchFalse->kind == SemaStmtKind::BLOCK;
            if (!brace) mIndent++;
            if (!this->genStmt(stmt->branchFalse)) return false;
            if (!brace) mIndent--;
        }
        return true;
    }

    bool CppBackend::genFor(SemaStmtFor* stmt)
    {
        String init = stmt->init != nullptr ? this->genStmtInline(stmt->init) : String("");
        String cond = stmt->cond != nullptr ? this->genExpr(stmt->cond) : String("");
        String step = stmt->step != nullptr ? this->genStmtInline(stmt->step) : String("");

        this->line(String::format("for (%s; %s; %s)", init.cstr(), cond.cstr(), step.cstr()));
        if (stmt->body != nullptr)
        {
            bool brace = stmt->body->kind == SemaStmtKind::BLOCK;
            if (!brace) mIndent++;
            if (!this->genStmt(stmt->body)) return false;
            if (!brace) mIndent--;
        }
        else
        {
            this->line("{}");
        }
        return true;
    }

    bool CppBackend::genWhile(SemaStmtWhile* stmt)
    {
        this->line(String::format("while (%s)", this->genExpr(stmt->cond).cstr()));
        if (stmt->body != nullptr)
        {
            bool brace = stmt->body->kind == SemaStmtKind::BLOCK;
            if (!brace) mIndent++;
            if (!this->genStmt(stmt->body)) return false;
            if (!brace) mIndent--;
        }
        else
        {
            this->line("{}");
        }
        return true;
    }

    bool CppBackend::genSwitch(SemaStmtSwitch* stmt)
    {
        this->line(String::format("switch (%s) {", this->genExpr(stmt->expr).cstr()));
        mIndent++;
        for (auto& c : stmt->cases)
        {
            this->line(String::format("case %s: {", this->genExpr(c.value).cstr()));
            mIndent++;
            for (auto* s : c.body)
            {
                if (!this->genStmt(s)) return false;
            }
            this->line("break;");
            mIndent--;
            this->line("}");
        }
        if (!stmt->defaultBody.empty())
        {
            this->line("default: {");
            mIndent++;
            for (auto* s : stmt->defaultBody)
            {
                if (!this->genStmt(s)) return false;
            }
            this->line("break;");
            mIndent--;
            this->line("}");
        }
        mIndent--;
        this->line("}");
        return true;
    }

    bool CppBackend::genInvoke(SemaStmtInvoke* stmt)
    {
        if (stmt->expr == nullptr)
            return true;
        this->line(this->genFuncRef(stmt->expr) + ";");
        return true;
    }

    String CppBackend::genStmtInline(SemaStmt* stmt)
    {
        if (stmt == nullptr)
            return "";

        switch (stmt->kind)
        {
            case SemaStmtKind::SYMBOL_DEF:
            {
                auto* s = static_cast<SemaStmtSymbolDef*>(stmt);
                String decl;
                if (!s->mutability)
                    decl += "const ";
                decl += this->genType(s->type);
                decl += " ";
                decl += s->name;
                if (s->value != nullptr)
                {
                    decl += " = ";
                    decl += this->coerceExpr(s->value, s->type);
                }
                return decl;
            }
            case SemaStmtKind::ASSIGN:
            {
                auto* s = static_cast<SemaStmtAssign*>(stmt);
                SemaType* dest = s->left != nullptr ? s->left->type : nullptr;
                return String::format("%s = %s", this->genExpr(s->left).cstr(), this->coerceExpr(s->right, dest).cstr());
            }
            case SemaStmtKind::INVOKE:
            {
                auto* s = static_cast<SemaStmtInvoke*>(stmt);
                return this->genFuncRef(s->expr);
            }
            default:
                return "";
        }
    }

    /*
    ============================================================================
    ==== expressions
    ============================================================================
    */
    String CppBackend::genExpr(SemaExpr* expr)
    {
        if (expr == nullptr)
            return "";

        switch (expr->kind)
        {
            case SemaExprKind::TRINARY:
            {
                auto* n = static_cast<SemaExprTrinary*>(expr);
                return String::format("(%s ? %s : %s)",
                    this->genExpr(n->cond).cstr(),
                    this->genExpr(n->branchTrue).cstr(),
                    this->genExpr(n->branchFalse).cstr());
            }
            case SemaExprKind::BINARY:
            {
                auto* n = static_cast<SemaExprBinary*>(expr);
                if (n->dispatch == SemaOperDispatch::SCHEMA_METHOD)
                {
                    return String::format("(%s).%s(%s)",
                        this->genExpr(n->left).cstr(),
                        n->schemaMethod.cstr(),
                        this->genExpr(n->right).cstr());
                }
                return String::format("(%s %s %s)",
                    this->genExpr(n->left).cstr(),
                    mapBinary(n->op).cstr(),
                    this->genExpr(n->right).cstr());
            }
            case SemaExprKind::UNARY:
            {
                auto* n = static_cast<SemaExprUnary*>(expr);
                if (n->dispatch == SemaOperDispatch::SCHEMA_METHOD)
                {
                    return String::format("(%s).%s()",
                        this->genExpr(n->operand).cstr(),
                        n->schemaMethod.cstr());
                }
                return String::format("(%s%s)",
                    mapUnary(n->op).cstr(),
                    this->genExpr(n->operand).cstr());
            }
            case SemaExprKind::LITERAL_INT:
                return String::format("%lldLL", (long long) static_cast<SemaExprLiteralInt*>(expr)->value);
            case SemaExprKind::LITERAL_FLOAT:
                return String::valueToString(static_cast<SemaExprLiteralFloat*>(expr)->value);
            case SemaExprKind::LITERAL_BOOL:
                return static_cast<SemaExprLiteralBool*>(expr)->value ? String("true") : String("false");
            case SemaExprKind::LITERAL_STRING:
                return this->genLiteralString(static_cast<SemaExprLiteralString*>(expr)->value);
            case SemaExprKind::SYMBOL_REF:
            {
                auto* n = static_cast<SemaExprSymbolRef*>(expr);
                if (n->name == "this")
                    return "(*this)";
                return n->name;
            }
            case SemaExprKind::FUNC_REF:
                return this->genFuncRef(static_cast<SemaExprFuncRef*>(expr));
            case SemaExprKind::FUNC_DEF:
                return this->genFuncLambda(static_cast<SemaExprFuncDef*>(expr)->func);
            case SemaExprKind::ARRAY_VALUE:
            {
                auto* n = static_cast<SemaExprArrayValue*>(expr);
                String inner = "void";
                if (n->type != nullptr && n->type->isArray())
                    inner = this->genType(static_cast<SemaTypeHandle*>(n->type)->element);
                else if (n->type != nullptr)
                    inner = this->genType(n->type);
                String elems;
                for (size_t i = 0; i < n->elements.size(); i++)
                {
                    if (i > 0) elems += ", ";
                    elems += this->genExpr(n->elements[i]);
                }
                return String::format("std::vector<%s>{%s}", inner.cstr(), elems.cstr());
            }
            case SemaExprKind::ARRAY_REF:
            {
                auto* n = static_cast<SemaExprArrayRef*>(expr);
                return String::format("%s[%s]",
                    this->genExpr(n->obj).cstr(),
                    this->genExpr(n->key).cstr());
            }
            case SemaExprKind::OBJECT_VALUE:
                return this->genObjectValue(static_cast<SemaExprObjectValue*>(expr));
            case SemaExprKind::OBJECT_REF:
            {
                auto* n = static_cast<SemaExprObjectRef*>(expr);
                // enum member access -> EnumName::VARIANT
                if (n->obj != nullptr && n->obj->type != nullptr && n->obj->type->isEnum())
                    return String::format("%s::%s", n->obj->type->getName().cstr(), n->key.cstr());
                if (n->obj != nullptr && n->obj->type != nullptr && n->obj->type->isSchema())
                    return String::format("(%s)->%s", this->genExpr(n->obj).cstr(), n->key.cstr());
                return String::format("%s.%s", this->genExpr(n->obj).cstr(), n->key.cstr());
            }
            default:
                return "/* unsupported expr */";
        }
    }

    String CppBackend::genFuncLambda(SemaFunc* func)
    {
        if (func == nullptr)
            return "";

        String params;
        for (size_t i = 0; i < func->params.size(); i++)
        {
            if (i > 0) params += ", ";
            params += this->genType(func->params[i].type);
            params += " ";
            params += func->params[i].name;
        }

        String ret = this->genType(func->ret);
        String head = String::format("[=](%s) -> %s {", params.cstr(), ret.cstr());

        std::stringstream scratch;
        mOut.swap(scratch);
        mOut << head.cstr() << "\n";
        mIndent++;
        for (auto* stmt : func->body)
        {
            this->genStmt(stmt);
        }
        mIndent--;
        mOut << this->indent().cstr() << "}";

        String lambda(mOut.str());
        mOut.swap(scratch);
        return lambda;
    }

    String CppBackend::genFuncRef(SemaExprFuncRef* expr)
    {
        if (expr == nullptr)
            return "";

        String callee = this->genExpr(expr->callee);

        String targs;
        if (!expr->typeArgs.empty())
        {
            targs += "<";
            for (size_t i = 0; i < expr->typeArgs.size(); i++)
            {
                if (i > 0) targs += ", ";
                targs += this->genType(expr->typeArgs[i]);
            }
            targs += ">";
        }

        bool externC = isExternCCallee(expr->callee);
        SemaTypeFunc* ft = nullptr;
        if (expr->callee != nullptr && expr->callee->type != nullptr && expr->callee->type->isFunc())
            ft = static_cast<SemaTypeFunc*>(expr->callee->type);

        String args;
        for (size_t i = 0; i < expr->args.size(); i++)
        {
            if (i > 0) args += ", ";
            SemaType* expected = (ft != nullptr && i < ft->params.size()) ? ft->params[i] : nullptr;
            String a = this->coerceExpr(expr->args[i], expected);
            if (externC && expr->args[i] != nullptr && expr->args[i]->type != nullptr && expr->args[i]->type->isString())
                a += ".c_str()";
            args += a;
        }

        return String::format("%s%s(%s)", callee.cstr(), targs.cstr(), args.cstr());
    }

    String CppBackend::genObjectValue(SemaExprObjectValue* expr)
    {
        if (expr == nullptr)
            return "";

        String typeName = this->genType(expr->type);
        if (expr->type == nullptr || !expr->type->isStruct())
            return String::format("%s{}", typeName.cstr());

        auto* st = static_cast<SemaTypeStruct*>(expr->type);
        String args;
        for (size_t i = 0; i < st->fields.size(); i++)
        {
            if (i > 0) args += ", ";
            SemaExpr* provided = nullptr;
            for (auto& m : expr->members)
            {
                if (m.first == st->fields[i].name)
                {
                    provided = m.second;
                    break;
                }
            }
            if (provided != nullptr)
                args += this->coerceExpr(provided, st->fields[i].type);
            else if (st->fields[i].value != nullptr)
                args += this->coerceExpr(st->fields[i].value, st->fields[i].type);
            else
                args += "{}";
        }
        return String::format("%s(%s)", typeName.cstr(), args.cstr());
    }

    String CppBackend::genLiteralString(const String& raw)
    {
        String escaped;
        for (size_t i = 0; i < raw.length(); i++)
        {
            char c = raw.at(i);
            switch (c)
            {
                case '\\': escaped += "\\\\"; break;
                case '\"': escaped += "\\\""; break;
                case '\n': escaped += "\\n"; break;
                case '\r': escaped += "\\r"; break;
                case '\t': escaped += "\\t"; break;
                default: escaped += String(c, 1); break;
            }
        }
        return String::format("std::string(\"%s\")", escaped.cstr());
    }

    /*
    ============================================================================
    ==== operators
    ============================================================================
    */
    String CppBackend::mapBinary(AstBinaryOper op)
    {
        switch (op)
        {
            case AstBinaryOper::OR: return "||";
            case AstBinaryOper::AND: return "&&";
            case AstBinaryOper::EQ: return "==";
            case AstBinaryOper::NE: return "!=";
            case AstBinaryOper::LE: return "<=";
            case AstBinaryOper::GE: return ">=";
            case AstBinaryOper::LT: return "<";
            case AstBinaryOper::GT: return ">";
            case AstBinaryOper::ADD: return "+";
            case AstBinaryOper::SUB: return "-";
            case AstBinaryOper::MUL: return "*";
            case AstBinaryOper::DIV: return "/";
            case AstBinaryOper::MOD: return "%";
            case AstBinaryOper::BIT_AND: return "&";
            case AstBinaryOper::BIT_OR: return "|";
            case AstBinaryOper::BIT_XOR: return "^";
            case AstBinaryOper::SHIFT_L: return "<<";
            case AstBinaryOper::SHIFT_R: return ">>";
            default: return "/*?op*/";
        }
    }

    String CppBackend::mapUnary(AstUnaryOper op)
    {
        switch (op)
        {
            case AstUnaryOper::POS: return "+";
            case AstUnaryOper::NEG: return "-";
            case AstUnaryOper::FLIP: return "~";
            case AstUnaryOper::NOT: return "!";
            default: return "/*?op*/";
        }
    }
}
