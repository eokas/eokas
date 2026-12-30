
#include "./CppCoder.h"

namespace eokas
{
    /*
    ============================================================================
    ==== output helpers
    ============================================================================
    */
    String CppCoder::indent() const
    {
        return String(' ', (size_t) mIndent * 4);
    }

    void CppCoder::line(const String& s)
    {
        if (s.isEmpty())
        {
            mOut << "\n";
            return;
        }
        mOut << this->indent().cstr() << s.cstr() << "\n";
    }

    void CppCoder::raw(const String& s)
    {
        mOut << s.cstr();
    }

    /*
    ============================================================================
    ==== entry
    ============================================================================
    */
    String CppCoder::generate(AstNodeModule* node)
    {
        mOut.str("");
        mOut.clear();
        mIndent = 0;
        mError.clear();

        if (node == nullptr)
        {
            mError = "module node is null.";
            return "";
        }

        // File header.
        this->line(String::format("// Generated from eokas module: %s", node->name.isEmpty() ? "<main>" : node->name.cstr()));
        this->line("// Target standard: C++20");
        this->line("#include <cstdint>");
        this->line("#include <string>");
        this->line("#include <vector>");
        this->line("#include <functional>");
        this->line("#include <utility>");
        this->line("#include <iostream>");
        this->line("");

        for (AstNode* stmt : node->items)
        {
            if (!this->genToplevel(stmt))
                return "";
        }

        return String(mOut.str());
    }

    /*
    ============================================================================
    ==== top-level
    ============================================================================
    */
    bool CppCoder::genToplevel(AstNode* node)
    {
        if (node == nullptr)
        {
            mError = "top-level node is null.";
            return false;
        }

        switch (node->category)
        {
            case AstCategory::STRUCT_DEF:
                return this->genStruct(reinterpret_cast<AstNodeStructDef*>(node));
            case AstCategory::CLASS_DEF:
                return this->genClass(reinterpret_cast<AstNodeClassDef*>(node));
            case AstCategory::ENUM_DEF:
                return this->genEnum(reinterpret_cast<AstNodeEnumDef*>(node));
            case AstCategory::SCHEMA_DEF:
                return this->genSchema(reinterpret_cast<AstNodeSchemaDef*>(node));
            case AstCategory::META_DEF:
                return this->genMeta(reinterpret_cast<AstNodeMetaDef*>(node));
            case AstCategory::PROC_DEF:
            {
                auto* pd = reinterpret_cast<AstNodeProcDef*>(node);
                this->line(String::format("// proc %s", pd->name.cstr()));
                return true;
            }
            case AstCategory::FUNC_DEF:
            {
                auto* fn = reinterpret_cast<AstNodeFuncDef*>(node);
                return this->genNamedFunc(fn->name, fn, fn->name == "main");
            }
            case AstCategory::SYMBOL_DEF:
            {
                auto* sym = reinterpret_cast<AstNodeSymbolDef*>(node);
                if (sym->value != nullptr && sym->value->category == AstCategory::FUNC_DEF)
                {
                    auto* fn = reinterpret_cast<AstNodeFuncDef*>(sym->value);
                    return this->genNamedFunc(sym->name, fn, sym->name == "main");
                }
                return this->genGlobalSymbol(sym);
            }
            default:
                // Any other free-standing top-level statement is unusual; emit
                // it verbatim as a best-effort global statement comment.
                this->line(String::format("// [cpp-coder] skipped unsupported top-level node (category=%d)", (int) node->category));
                return true;
        }
    }

    bool CppCoder::genStruct(AstNodeStructDef* node)
    {
        if (node == nullptr)
            return false;

        if (!node->genericDefs.empty())
        {
            String tps;
            for (size_t i = 0; i < node->genericDefs.size(); i++)
            {
                if (i > 0) tps += ", ";
                tps += "typename ";
                tps += node->genericDefs[i]->name;
            }
            this->line(String::format("template<%s>", tps.cstr()));
        }

        this->line(String::format("struct %s {", node->name.cstr()));
        mIndent++;

        for (auto& m : node->members)
        {
            String type = m.type != nullptr ? this->genType(m.type) : "auto";
            String decl;
            if (m.isConst)
                decl += "const ";
            decl += type;
            decl += " ";
            decl += m.name;
            if (m.value != nullptr)
            {
                decl += " = ";
                decl += this->genExpr(m.value);
            }
            decl += ";";
            this->line(decl);
        }

        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppCoder::genClass(AstNodeClassDef* node)
    {
        if (node == nullptr)
            return false;

        if (!node->genericDefs.empty())
        {
            String tps;
            for (size_t i = 0; i < node->genericDefs.size(); i++)
            {
                if (i > 0) tps += ", ";
                tps += "typename ";
                tps += node->genericDefs[i]->name;
            }
            this->line(String::format("template<%s>", tps.cstr()));
        }

        String head = String::format("struct %s", node->name.cstr());
        if (!node->schemas.empty())
        {
            head += " : ";
            for (size_t i = 0; i < node->schemas.size(); i++)
            {
                if (i > 0) head += ", ";
                head += "public ";
                head += this->genType(node->schemas[i]);
            }
        }
        head += " {";
        this->line(head);
        mIndent++;

        for (auto& m : node->members)
        {
            String type = m.type != nullptr ? this->genType(m.type) : "auto";
            String decl;
            if (m.isConst)
                decl += "const ";
            decl += type;
            decl += " ";
            decl += m.name;
            if (m.value != nullptr)
            {
                decl += " = ";
                decl += this->genExpr(m.value);
            }
            decl += ";";
            this->line(decl);
        }

        for (auto* method : node->methods)
        {
            if (method == nullptr)
                continue;
            this->line(this->genFuncSignature(method->name, method));
            this->genFuncBody(method);
        }

        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppCoder::genEnum(AstNodeEnumDef* node)
    {
        if (node == nullptr)
            return false;

        this->line(String::format("enum class %s {", node->name.cstr()));
        mIndent++;
        for (auto& m : node->members)
        {
            this->line(String::format("%s = %d,", m.first.cstr(), m.second));
        }
        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppCoder::genSchema(AstNodeSchemaDef* node)
    {
        if (node == nullptr)
            return false;

        // Eokas schema is a compile-time contract -> map to a C++20 concept
        // (best-effort). The type parameter defaults to `T` when the schema
        // declares none.
        String tparam = node->genericDefs.empty() ? String("T") : node->genericDefs[0]->name;

        this->line(String::format("// schema %s -> C++20 concept (best-effort)", node->name.cstr()));
        this->line(String::format("template<typename %s>", tparam.cstr()));
        this->line(String::format("concept %s = requires(%s self) {", node->name.cstr(), tparam.cstr()));
        mIndent++;
        for (auto* method : node->methods)
        {
            if (method == nullptr)
                continue;
            String call = String::format("self.%s(", method->name.cstr());
            for (size_t i = 0; i < method->funcArgs.size(); i++)
            {
                if (i > 0) call += ", ";
                auto* arg = method->funcArgs[i];
                call += String::format("std::declval<%s>()",
                    arg != nullptr && arg->type != nullptr ? this->genType(arg->type).cstr() : "auto");
            }
            call += ")";
            this->line(String::format("{ %s };", call.cstr()));
        }
        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppCoder::genMeta(AstNodeMetaDef* node)
    {
        if (node == nullptr)
            return false;

        // Meta is compile-time metadata; emit as a plain struct of fields.
        this->line(String::format("// meta %s", node->name.cstr()));
        this->line(String::format("struct %s {", node->name.cstr()));
        mIndent++;
        for (auto& f : node->fields)
        {
            String type = f.type != nullptr ? this->genType(f.type) : "auto";
            String decl = type;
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

    bool CppCoder::genGlobalSymbol(AstNodeSymbolDef* node)
    {
        if (node == nullptr)
            return false;

        String type = node->type != nullptr ? this->genType(node->type) : "auto";
        String decl;
        if (!node->variable)
            decl += "const ";
        decl += type;
        decl += " ";
        decl += node->name;
        if (node->value != nullptr)
        {
            decl += " = ";
            decl += this->genExpr(node->value);
        }
        decl += ";";
        this->line(decl);
        this->line("");
        return true;
    }

    bool CppCoder::genNamedFunc(const String& name, AstNodeFuncDef* fn, bool asMain)
    {
        if (fn == nullptr)
            return false;

        if (asMain)
        {
            this->line("int main(int argc, char** argv) {");
            mIndent++;
            for (auto* stmt : fn->funcBody)
            {
                if (!this->genStmt(stmt))
                    return false;
            }
            mIndent--;
            this->line("}");
            this->line("");
            return true;
        }

        this->line(this->genFuncSignature(name, fn));
        if (!this->genFuncBody(fn))
            return false;
        this->line("");
        return true;
    }

    /*
    ============================================================================
    ==== types and operators
    ============================================================================
    */
    String CppCoder::genType(AstNodeTypeRef* node)
    {
        if (node == nullptr)
            return "void";

        const String& name = node->name;

        if (name == "i8" || name == "I8") return "std::int8_t";
        if (name == "i16" || name == "I16") return "std::int16_t";
        if (name == "i32" || name == "I32") return "std::int32_t";
        if (name == "i64" || name == "I64") return "std::int64_t";
        if (name == "u8" || name == "U8") return "std::uint8_t";
        if (name == "u16" || name == "U16") return "std::uint16_t";
        if (name == "u32" || name == "U32") return "std::uint32_t";
        if (name == "u64" || name == "U64") return "std::uint64_t";
        if (name == "f32" || name == "F32") return "float";
        if (name == "f64" || name == "F64") return "double";
        if (name == "bool" || name == "Bool") return "bool";
        if (name == "char" || name == "Char") return "std::uint32_t";
        if (name == "void") return "void";
        if (name == "string" || name == "String") return "std::string";

        if (name == "array" || name == "Array")
        {
            String inner = node->typeArgs.empty() ? String("void") : this->genType(node->typeArgs[0]);
            return String::format("std::vector<%s>", inner.cstr());
        }

        // User-defined type, possibly generic.
        if (node->typeArgs.empty())
            return name;

        String result = name;
        result += "<";
        for (size_t i = 0; i < node->typeArgs.size(); i++)
        {
            if (i > 0) result += ", ";
            result += this->genType(node->typeArgs[i]);
        }
        result += ">";
        return result;
    }

    String CppCoder::mapBinary(AstBinaryOper op)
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

    String CppCoder::mapUnary(AstUnaryOper op)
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

    /*
    ============================================================================
    ==== function helpers
    ============================================================================
    */
    String CppCoder::genFuncSignature(const String& name, AstNodeFuncDef* fn)
    {
        String ret = fn->funcRet != nullptr ? this->genType(fn->funcRet) : "void";

        String params;
        for (size_t i = 0; i < fn->funcArgs.size(); i++)
        {
            if (i > 0) params += ", ";
            auto* arg = fn->funcArgs[i];
            params += arg != nullptr && arg->type != nullptr ? this->genType(arg->type) : String("auto");
            params += " ";
            params += arg != nullptr ? arg->name : String("");
        }

        return String::format("%s %s(%s) {", ret.cstr(), name.cstr(), params.cstr());
    }

    bool CppCoder::genFuncBody(AstNodeFuncDef* fn)
    {
        mIndent++;
        for (auto* stmt : fn->funcBody)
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
    bool CppCoder::genStmt(AstNodeStmt* node)
    {
        if (node == nullptr)
            return false;

        switch (node->category)
        {
            case AstCategory::BLOCK:
                return this->genBlock(reinterpret_cast<AstNodeBlock*>(node));
            case AstCategory::SYMBOL_DEF:
                return this->genSymbolDef(reinterpret_cast<AstNodeSymbolDef*>(node));
            case AstCategory::ASSIGN:
                return this->genAssign(reinterpret_cast<AstNodeAssign*>(node));
            case AstCategory::RETURN:
                return this->genReturn(reinterpret_cast<AstNodeReturn*>(node));
            case AstCategory::IF:
                return this->genIf(reinterpret_cast<AstNodeIf*>(node));
            case AstCategory::FOR:
                return this->genFor(reinterpret_cast<AstNodeFor*>(node));
            case AstCategory::WHILE:
                return this->genWhile(reinterpret_cast<AstNodeWhile*>(node));
            case AstCategory::SWITCH:
                return this->genSwitch(reinterpret_cast<AstNodeSwitch*>(node));
            case AstCategory::BREAK:
                this->line("break;");
                return true;
            case AstCategory::CONTINUE:
                this->line("continue;");
                return true;
            case AstCategory::INVOKE:
                return this->genInvoke(reinterpret_cast<AstNodeInvoke*>(node));
            // Nested top-level-like declarations may appear within a body.
            case AstCategory::STRUCT_DEF:
                return this->genStruct(reinterpret_cast<AstNodeStructDef*>(node));
            case AstCategory::CLASS_DEF:
                return this->genClass(reinterpret_cast<AstNodeClassDef*>(node));
            case AstCategory::ENUM_DEF:
                return this->genEnum(reinterpret_cast<AstNodeEnumDef*>(node));
            default:
                this->line(String::format("// [cpp-coder] skipped unsupported statement (category=%d)", (int) node->category));
                return true;
        }
    }

    bool CppCoder::genBlock(AstNodeBlock* node)
    {
        if (node == nullptr)
            return false;

        this->line("{");
        mIndent++;
        for (auto* stmt : node->stmts)
        {
            if (!this->genStmt(stmt))
                return false;
        }
        mIndent--;
        this->line("}");
        return true;
    }

    bool CppCoder::genSymbolDef(AstNodeSymbolDef* node)
    {
        if (node == nullptr)
            return false;
        this->line(this->genStmtInline(node) + ";");
        return true;
    }

    bool CppCoder::genAssign(AstNodeAssign* node)
    {
        if (node == nullptr)
            return false;
        this->line(this->genStmtInline(node) + ";");
        return true;
    }

    bool CppCoder::genReturn(AstNodeReturn* node)
    {
        if (node == nullptr)
            return false;
        if (node->value != nullptr)
            this->line(String::format("return %s;", this->genExpr(node->value).cstr()));
        else
            this->line("return;");
        return true;
    }

    bool CppCoder::genIf(AstNodeIf* node)
    {
        if (node == nullptr)
            return false;

        this->line(String::format("if (%s)", this->genExpr(node->cond).cstr()));
        if (node->branchTrue != nullptr)
        {
            if (node->branchTrue->category != AstCategory::BLOCK)
                mIndent++;
            if (!this->genStmt(node->branchTrue))
                return false;
            if (node->branchTrue->category != AstCategory::BLOCK)
                mIndent--;
        }
        else
        {
            this->line("{}");
        }

        if (node->branchFalse != nullptr)
        {
            this->line("else");
            if (node->branchFalse->category != AstCategory::BLOCK)
                mIndent++;
            if (!this->genStmt(node->branchFalse))
                return false;
            if (node->branchFalse->category != AstCategory::BLOCK)
                mIndent--;
        }
        return true;
    }

    bool CppCoder::genFor(AstNodeFor* node)
    {
        if (node == nullptr)
            return false;

        String init = node->init != nullptr ? this->genStmtInline(node->init) : String("");
        String cond = node->cond != nullptr ? this->genExpr(node->cond) : String("");
        String step = node->step != nullptr ? this->genStmtInline(node->step) : String("");

        this->line(String::format("for (%s; %s; %s)", init.cstr(), cond.cstr(), step.cstr()));
        if (node->body != nullptr)
        {
            if (node->body->category != AstCategory::BLOCK)
                mIndent++;
            if (!this->genStmt(node->body))
                return false;
            if (node->body->category != AstCategory::BLOCK)
                mIndent--;
        }
        else
        {
            this->line("{}");
        }
        return true;
    }

    bool CppCoder::genWhile(AstNodeWhile* node)
    {
        if (node == nullptr)
            return false;

        this->line(String::format("while (%s)", this->genExpr(node->cond).cstr()));
        if (node->body != nullptr)
        {
            if (node->body->category != AstCategory::BLOCK)
                mIndent++;
            if (!this->genStmt(node->body))
                return false;
            if (node->body->category != AstCategory::BLOCK)
                mIndent--;
        }
        else
        {
            this->line("{}");
        }
        return true;
    }

    bool CppCoder::genSwitch(AstNodeSwitch* node)
    {
        if (node == nullptr)
            return false;

        this->line(String::format("switch (%s) {", this->genExpr(node->expr).cstr()));
        mIndent++;
        for (auto& c : node->cases)
        {
            if (c.body.empty())
            {
                this->line(String::format("case %s:", this->genExpr(c.value).cstr()));
                continue;
            }
            this->line(String::format("case %s: {", this->genExpr(c.value).cstr()));
            mIndent++;
            for (auto* stmt : c.body)
            {
                if (!this->genStmt(stmt))
                    return false;
            }
            this->line("break;");
            mIndent--;
            this->line("}");
        }
        if (!node->defaultBody.empty())
        {
            this->line("default: {");
            mIndent++;
            for (auto* stmt : node->defaultBody)
            {
                if (!this->genStmt(stmt))
                    return false;
            }
            this->line("break;");
            mIndent--;
            this->line("}");
        }
        mIndent--;
        this->line("}");
        return true;
    }

    bool CppCoder::genInvoke(AstNodeInvoke* node)
    {
        if (node == nullptr || node->expr == nullptr)
            return false;
        this->line(this->genFuncRef(node->expr) + ";");
        return true;
    }

    String CppCoder::genStmtInline(AstNodeStmt* node)
    {
        if (node == nullptr)
            return "";

        switch (node->category)
        {
            case AstCategory::SYMBOL_DEF:
            {
                auto* sym = reinterpret_cast<AstNodeSymbolDef*>(node);
                String type = sym->type != nullptr ? this->genType(sym->type) : String("auto");
                String decl;
                if (!sym->variable)
                    decl += "const ";
                decl += type;
                decl += " ";
                decl += sym->name;
                if (sym->value != nullptr)
                {
                    decl += " = ";
                    decl += this->genExpr(sym->value);
                }
                return decl;
            }
            case AstCategory::ASSIGN:
            {
                auto* a = reinterpret_cast<AstNodeAssign*>(node);
                return String::format("%s = %s", this->genExpr(a->left).cstr(), this->genExpr(a->right).cstr());
            }
            case AstCategory::INVOKE:
            {
                auto* inv = reinterpret_cast<AstNodeInvoke*>(node);
                return this->genFuncRef(inv->expr);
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
    String CppCoder::genExpr(AstNodeExpr* node)
    {
        if (node == nullptr)
            return "";

        switch (node->category)
        {
            case AstCategory::EXPR_TRINARY:
            {
                auto* n = reinterpret_cast<AstNodeExprTrinary*>(node);
                return String::format("(%s ? %s : %s)",
                    this->genExpr(n->cond).cstr(),
                    this->genExpr(n->branchTrue).cstr(),
                    this->genExpr(n->branchFalse).cstr());
            }
            case AstCategory::EXPR_BINARY:
            {
                auto* n = reinterpret_cast<AstNodeExprBinary*>(node);
                return String::format("(%s %s %s)",
                    this->genExpr(n->left).cstr(),
                    this->mapBinary(n->op).cstr(),
                    this->genExpr(n->right).cstr());
            }
            case AstCategory::EXPR_UNARY:
            {
                auto* n = reinterpret_cast<AstNodeExprUnary*>(node);
                return String::format("(%s%s)",
                    this->mapUnary(n->op).cstr(),
                    this->genExpr(n->right).cstr());
            }
            case AstCategory::LITERAL_INT:
            {
                auto* n = reinterpret_cast<AstNodeLiteralInt*>(node);
                return String::format("%lldLL", (long long) n->value);
            }
            case AstCategory::LITERAL_FLOAT:
            {
                auto* n = reinterpret_cast<AstNodeLiteralFloat*>(node);
                return String::valueToString(n->value);
            }
            case AstCategory::LITERAL_BOOL:
            {
                auto* n = reinterpret_cast<AstNodeLiteralBool*>(node);
                return n->value ? String("true") : String("false");
            }
            case AstCategory::LITERAL_CHAR:
            {
                auto* n = reinterpret_cast<AstNodeLiteralChar*>(node);
                return this->genLiteralChar(n->value);
            }
            case AstCategory::LITERAL_STRING:
            {
                auto* n = reinterpret_cast<AstNodeLiteralString*>(node);
                return this->genLiteralString(n->value);
            }
            case AstCategory::SYMBOL_REF:
            {
                auto* n = reinterpret_cast<AstNodeSymbolRef*>(node);
                return n->name;
            }
            case AstCategory::FUNC_REF:
                return this->genFuncRef(reinterpret_cast<AstNodeFuncRef*>(node));
            case AstCategory::FUNC_DEF:
                return this->genFuncLambda(reinterpret_cast<AstNodeFuncDef*>(node));
            case AstCategory::ARRAY_VALUE:
            {
                auto* n = reinterpret_cast<AstNodeArrayValue*>(node);
                String inner = n->type != nullptr && !n->type->typeArgs.empty()
                    ? this->genType(n->type->typeArgs[0]) : String("void");
                String elems;
                for (size_t i = 0; i < n->elements.size(); i++)
                {
                    if (i > 0) elems += ", ";
                    elems += this->genExpr(n->elements[i]);
                }
                return String::format("std::vector<%s>{%s}", inner.cstr(), elems.cstr());
            }
            case AstCategory::ARRAY_REF:
            {
                auto* n = reinterpret_cast<AstNodeArrayRef*>(node);
                return String::format("%s[%s]",
                    this->genExpr(n->obj).cstr(),
                    this->genExpr(n->key).cstr());
            }
            case AstCategory::OBJECT_VALUE:
                return this->genObjectValue(reinterpret_cast<AstNodeObjectValue*>(node));
            case AstCategory::OBJECT_REF:
            {
                auto* n = reinterpret_cast<AstNodeObjectRef*>(node);
                return String::format("%s.%s",
                    this->genExpr(n->obj).cstr(),
                    n->key.cstr());
            }
            default:
                return String::format("/* [cpp-coder] unsupported expr (category=%d) */", (int) node->category);
        }
    }

    String CppCoder::genFuncLambda(AstNodeFuncDef* node)
    {
        if (node == nullptr)
            return "";

        String params;
        for (size_t i = 0; i < node->funcArgs.size(); i++)
        {
            if (i > 0) params += ", ";
            auto* arg = node->funcArgs[i];
            params += arg != nullptr && arg->type != nullptr ? this->genType(arg->type) : String("auto");
            params += " ";
            params += arg != nullptr ? arg->name : String("");
        }

        String ret = node->funcRet != nullptr ? this->genType(node->funcRet) : String("");

        String head = ret.isEmpty()
            ? String::format("[=](%s) {", params.cstr())
            : String::format("[=](%s) -> %s {", params.cstr(), ret.cstr());

        // Render the lambda into a temporary stream so the result can be
        // embedded inside an expression context (e.g. `auto f = <lambda>;`)
        // without disturbing the main output ordering. The first line carries
        // no indent (the caller positions it); nested body lines keep their
        // absolute indentation based on the current depth.
        std::stringstream scratch;
        mOut.swap(scratch); // mOut is now fresh; scratch holds prior output.

        mOut << head.cstr() << "\n";
        mIndent++;
        for (auto* stmt : node->funcBody)
        {
            this->genStmt(stmt);
        }
        mIndent--;
        mOut << this->indent().cstr() << "}";

        String lambda(mOut.str());
        mOut.swap(scratch); // restore the main output stream.
        return lambda;
    }

    String CppCoder::genFuncRef(AstNodeFuncRef* node)
    {
        if (node == nullptr)
            return "";

        String callee = this->genExpr(node->func);

        String targs;
        if (!node->typeArgs.empty())
        {
            targs += "<";
            for (size_t i = 0; i < node->typeArgs.size(); i++)
            {
                if (i > 0) targs += ", ";
                targs += this->genType(node->typeArgs[i]);
            }
            targs += ">";
        }

        String args;
        for (size_t i = 0; i < node->funcArgs.size(); i++)
        {
            if (i > 0) args += ", ";
            args += this->genExpr(node->funcArgs[i]);
        }

        return String::format("%s%s(%s)", callee.cstr(), targs.cstr(), args.cstr());
    }

    String CppCoder::genObjectValue(AstNodeObjectValue* node)
    {
        if (node == nullptr)
            return "";

        String type = node->type != nullptr ? this->genType(node->type) : String("");

        String fields;
        size_t i = 0;
        for (auto& m : node->members)
        {
            if (i > 0) fields += ", ";
            fields += String::format(".%s = %s", m.first.cstr(), this->genExpr(m.second).cstr());
            i++;
        }

        return String::format("%s{%s}", type.cstr(), fields.cstr());
    }

    String CppCoder::genLiteralChar(u32_t raw)
    {
        if (raw > 0xFFu)
            return String::format("std::uint32_t(0x%08Xu)", static_cast<unsigned>(raw));
        unsigned char c = static_cast<unsigned char>(raw);
        switch (c)
        {
            case '\'': return "std::uint32_t('\\'')";
            case '\\': return "std::uint32_t('\\\\')";
            case '\n': return "std::uint32_t('\\n')";
            case '\r': return "std::uint32_t('\\r')";
            case '\t': return "std::uint32_t('\\t')";
            case '\a': return "std::uint32_t('\\a')";
            case '\b': return "std::uint32_t('\\b')";
            case '\f': return "std::uint32_t('\\f')";
            case '\v': return "std::uint32_t('\\v')";
            case '\0': return "std::uint32_t(0)";
            default:
                if (c >= 32 && c < 127)
                    return String::format("std::uint32_t('%c')", static_cast<char>(c));
                return String::format("std::uint32_t(0x%02Xu)", (unsigned) c);
        }
    }

    String CppCoder::genLiteralString(const String& raw)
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
}
