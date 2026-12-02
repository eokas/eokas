#include "CHeaderBinder.h"
#include "../sema/SemaModule.h"
#include "../sema/SemaBuiltins.h"
#include "Base/IO.h"

#include <cctype>

namespace eokas
{
    namespace
    {
        struct c_param_t
        {
            String name = "";
            sema_type_t* type = nullptr;
        };

        struct c_func_decl_t
        {
            String name = "";
            sema_type_t* ret = nullptr;
            std::vector<c_param_t> params = {};
            bool varg = false;
        };

        class c_header_parser_t
        {
        public:
            c_header_parser_t(sema_program_t* program, const String& source)
                : program(program), src(source.cstr()), len(source.length())
            {}

            bool parse(std::vector<c_func_decl_t>& out, String& error)
            {
                skip();
                while (pos < len)
                {
                    if (src[pos] == '#')
                    {
                        skip_preprocessor();
                        skip();
                        continue;
                    }

                    if (match_ident("extern") || match_ident("static") || match_ident("inline"))
                    {
                        skip();
                        continue;
                    }

                    sema_type_t* ret = nullptr;
                    if (!parse_type(ret, error))
                        return false;

                    String name;
                    if (!parse_ident(name))
                    {
                        error = String::format("expected function name in C header at byte %d.", (int) pos);
                        return false;
                    }

                    skip();
                    if (!match_char('('))
                    {
                        error = String::format("expected '(' after '%s' in C header.", name.cstr());
                        return false;
                    }

                    c_func_decl_t fn;
                    fn.name = name;
                    fn.ret = ret;
                    skip();
                    if (!match_char(')'))
                    {
                        if (!parse_params(fn, error))
                            return false;
                        skip();
                        if (!match_char(')'))
                        {
                            error = String::format("expected ')' in declaration of '%s'.", name.cstr());
                            return false;
                        }
                    }

                    skip();
                    if (!match_char(';'))
                    {
                        error = String::format("expected ';' after declaration of '%s'.", name.cstr());
                        return false;
                    }

                    out.push_back(fn);
                    skip();
                }
                return true;
            }

        private:
            void skip_whitespace()
            {
                while (pos < len && std::isspace((unsigned char) src[pos]))
                    pos++;
            }

            void skip_line()
            {
                while (pos < len && src[pos] != '\n')
                    pos++;
                if (pos < len)
                    pos++;
            }

            bool skip_comment()
            {
                if (pos + 1 >= len)
                    return false;
                if (src[pos] == '/' && src[pos + 1] == '/')
                {
                    skip_line();
                    return true;
                }
                if (src[pos] == '/' && src[pos + 1] == '*')
                {
                    pos += 2;
                    while (pos + 1 < len && !(src[pos] == '*' && src[pos + 1] == '/'))
                        pos++;
                    if (pos + 1 < len)
                        pos += 2;
                    return true;
                }
                return false;
            }

            void skip()
            {
                while (pos < len)
                {
                    skip_whitespace();
                    if (!skip_comment())
                        break;
                }
            }

            void skip_preprocessor()
            {
                bool cont = true;
                while (pos < len && cont)
                {
                    cont = false;
                    while (pos < len && src[pos] != '\n')
                    {
                        if (src[pos] == '\\' && pos + 1 < len && src[pos + 1] == '\n')
                        {
                            pos += 2;
                            cont = true;
                            break;
                        }
                        pos++;
                    }
                    if (pos < len && src[pos] == '\n')
                        pos++;
                }
            }

            bool match_char(char c)
            {
                skip();
                if (pos < len && src[pos] == c)
                {
                    pos++;
                    return true;
                }
                return false;
            }

            bool parse_ident(String& out)
            {
                skip();
                if (pos >= len)
                    return false;
                unsigned char first = (unsigned char) src[pos];
                if (!(std::isalpha(first) || first == '_'))
                    return false;
                size_t begin = pos;
                pos++;
                while (pos < len)
                {
                    unsigned char ch = (unsigned char) src[pos];
                    if (!(std::isalnum(ch) || ch == '_'))
                        break;
                    pos++;
                }
                out = String(src + begin, pos - begin);
                return true;
            }

            bool match_ident(const char* word)
            {
                size_t saved = pos;
                String ident;
                if (!parse_ident(ident) || ident != word)
                {
                    pos = saved;
                    return false;
                }
                return true;
            }

            bool skip_cv(bool& isConst)
            {
                bool any = false;
                while (true)
                {
                    size_t before = pos;
                    if (match_ident("const"))
                    {
                        isConst = true;
                        any = true;
                        skip();
                        continue;
                    }
                    pos = before;
                    if (match_ident("volatile"))
                    {
                        any = true;
                        skip();
                        continue;
                    }
                    pos = before;
                    return any;
                }
            }

            bool parse_type(sema_type_t*& out, String& error)
            {
                skip();
                bool isConst = false;
                skip_cv(isConst);

                String base;
                if (!parse_ident(base))
                {
                    error = String::format("expected a C type at byte %d.", (int) pos);
                    return false;
                }

                skip();
                skip_cv(isConst);

                int stars = 0;
                skip();
                while (match_char('*'))
                {
                    stars++;
                    skip();
                    skip_cv(isConst);
                }

                if (base == "int" || base == "long" || base == "short" ||
                    base == "signed" || base == "unsigned")
                {
                    error = String::format(
                        "C public API must not use unfixed-width type '%s'; use <stdint.h> widths.",
                        base.cstr());
                    return false;
                }

                sema_type_registry_t& reg = program->registry();
                sema_type_t* mapped = nullptr;
                if (base == "void") mapped = reg.type_void();
                else if (base == "int8_t") mapped = reg.type_i8();
                else if (base == "int16_t") mapped = reg.type_i16();
                else if (base == "int32_t") mapped = reg.type_i32();
                else if (base == "int64_t" || base == "intptr_t") mapped = reg.type_i64();
                else if (base == "uint8_t") mapped = reg.type_u8();
                else if (base == "uint16_t") mapped = reg.type_u16();
                else if (base == "uint32_t") mapped = reg.type_u32();
                else if (base == "uint64_t" || base == "size_t" || base == "uintptr_t") mapped = reg.type_u64();
                else if (base == "float") mapped = reg.type_f32();
                else if (base == "double") mapped = reg.type_f64();
                else if (base == "char") mapped = reg.type_i8();
                else if (base == "bool" || base == "_Bool") mapped = reg.type_bool();
                else
                {
                    error = String::format("unsupported C type '%s' in interop header.", base.cstr());
                    return false;
                }

                if (stars == 0)
                {
                    out = mapped;
                    return true;
                }

                if (stars == 1 && base == "char" && isConst)
                {
                    out = reg.type_string();
                    return true;
                }

                error = String::format(
                    "pointer type '%s%s' is not mapped in this toolchain revision (const char* maps to String).",
                    base.cstr(),
                    stars == 1 ? "*" : "**");
                return false;
            }

            bool parse_params(c_func_decl_t& fn, String& error)
            {
                skip();
                if (match_ident("void"))
                {
                    skip();
                    return true;
                }

                while (true)
                {
                    skip();
                    if (match_char('.'))
                    {
                        if (!(match_char('.') && match_char('.')))
                        {
                            error = String::format("expected '...' in declaration of '%s'.", fn.name.cstr());
                            return false;
                        }
                        fn.varg = true;
                        skip();
                        return true;
                    }

                    c_param_t param;
                    if (!parse_type(param.type, error))
                        return false;

                    skip();
                    String pname;
                    if (parse_ident(pname))
                        param.name = pname;
                    else
                        param.name = String::format("arg%d", (int) fn.params.size() + 1);

                    if (param.type != nullptr && param.type->is_void())
                    {
                        error = String::format("parameter '%s' of '%s' cannot have type void.", param.name.cstr(), fn.name.cstr());
                        return false;
                    }

                    fn.params.push_back(param);
                    skip();
                    if (match_char(','))
                    {
                        skip();
                        continue;
                    }
                    return true;
                }
            }

        private:
            sema_program_t* program;
            const char* src;
            size_t len;
            size_t pos = 0;
        };

        bool install_func(sema_module_t* module, const c_func_decl_t& decl, String& error)
        {
            if (module->get_root()->get_value(decl.name, false) != nullptr)
            {
                error = String::format("duplicate C function '%s' in module '%s'.", decl.name.cstr(), module->get_name().cstr());
                return false;
            }

            auto* funcType = module->new_type<sema_type_func_t>(decl.name);
            funcType->ret = decl.ret;
            funcType->varg = decl.varg;
            for (const c_param_t& p : decl.params)
                funcType->params.push_back(p.type);

            sema_func_t* func = module->new_func();
            func->name = decl.name;
            func->type = funcType;
            func->ret = decl.ret;
            func->externC = true;
            for (const c_param_t& p : decl.params)
            {
                sema_func_t::param_t fp;
                fp.name = p.name;
                fp.type = p.type;
                fp.variable = false;
                func->params.push_back(fp);
            }

            auto* sym = module->new_value_symbol();
            sym->name = decl.name;
            sym->type = funcType;
            sym->mutability = false;
            sym->exported = true;
            sym->externC = true;
            sym->scope = module->get_root();
            module->get_root()->add_value(sym);
            module->exportedValues[decl.name] = sym;

            sema_decl_t* d = module->new_decl(sema_decl_kind_t::FUNC);
            d->func = func;
            module->toplevels().push_back(d);
            return true;
        }
    }

    bool c_header_binder_t::bind_file(
        sema_program_t* program,
        const String& modulePath,
        const String& headerPath,
        String& error)
    {
        String source;
        if (!File::readText(headerPath, source))
        {
            error = String::format("failed to read C header '%s'.", headerPath.cstr());
            return false;
        }
        return bind_source(program, modulePath, source, error);
    }

    bool c_header_binder_t::bind_source(
        sema_program_t* program,
        const String& modulePath,
        const String& source,
        String& error)
    {
        error = "";
        if (program == nullptr)
        {
            error = "C header binder requires a program.";
            return false;
        }
        if (modulePath.isEmpty())
        {
            error = "C module path is empty.";
            return false;
        }
        if (program->get_module(modulePath) != nullptr)
        {
            error = String::format("module '%s' is already registered.", modulePath.cstr());
            return false;
        }

        std::vector<c_func_decl_t> decls;
        c_header_parser_t parser(program, source);
        if (!parser.parse(decls, error))
            return false;

        sema_module_t* module = program->create_module(modulePath);
        module->isC = true;
        program->builtins().inject(module);

        for (const c_func_decl_t& decl : decls)
        {
            if (!install_func(module, decl, error))
                return false;
        }
        return true;
    }
}
