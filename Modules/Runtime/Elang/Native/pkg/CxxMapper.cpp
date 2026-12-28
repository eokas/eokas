#include "CxxMapper.h"
#include "../sema/SemaModule.h"
#include "../sema/SemaBuiltins.h"
#include "../sema/SemaTypeBuiltin.h"
#include "Base/IO.h"

#include <cctype>

namespace eokas
{
    namespace
    {
        // ---- C++ syntax model (no sema) ----

        struct CxxType
        {
            String base = "";
            int stars = 0;
            bool typeConst = false;     // const on the named type / pointee
            bool pointerConst = false;  // const after *
            bool isRef = false;
        };

        struct CxxParam
        {
            String name = "";
            CxxType type = {};
        };

        struct CxxFuncDecl
        {
            String name = "";
            CxxType ret = {};
            std::vector<CxxParam> params = {};
            bool varg = false;
            bool externC = false;
        };

        // ---- lexer / parser ----

        class CxxHeaderParser
        {
        public:
            explicit CxxHeaderParser(const String& source)
                : src(source.cstr()), len(source.length())
            {}

            bool parse(std::vector<CxxFuncDecl>& out, String& error)
            {
                int externCDepth = 0;
                bool pendingExternC = false;

                while (true)
                {
                    skip();
                    if (pos >= len)
                        break;

                    if (src[pos] == '#')
                    {
                        skipPreprocessor();
                        continue;
                    }

                    if (src[pos] == '}' && externCDepth > 0)
                    {
                        pos++;
                        externCDepth--;
                        continue;
                    }

                    if (matchIdent("static") || matchIdent("inline"))
                        continue;

                    if (matchIdent("extern"))
                    {
                        String lit;
                        if (parseStringLiteral(lit) && lit == "C")
                        {
                            if (matchChar('{'))
                            {
                                externCDepth++;
                                pendingExternC = false;
                                continue;
                            }
                            pendingExternC = true;
                            continue;
                        }
                        continue;
                    }

                    CxxType ret;
                    if (!parseType(ret, error))
                        return false;

                    String name;
                    if (!parseIdent(name))
                    {
                        error = String::format("expected function name in C++ header at byte %d.", (int) pos);
                        return false;
                    }

                    if (!matchChar('('))
                    {
                        error = String::format("expected '(' after '%s' in C++ header.", name.cstr());
                        return false;
                    }

                    CxxFuncDecl fn;
                    fn.name = name;
                    fn.ret = ret;
                    fn.externC = pendingExternC || externCDepth > 0;
                    pendingExternC = false;
                    if (!matchChar(')'))
                    {
                        if (!parseParams(fn, error))
                            return false;
                        if (!matchChar(')'))
                        {
                            error = String::format("expected ')' in declaration of '%s'.", name.cstr());
                            return false;
                        }
                    }

                    if (!matchChar(';'))
                    {
                        error = String::format("expected ';' after declaration of '%s'.", name.cstr());
                        return false;
                    }

                    out.push_back(fn);
                }
                return true;
            }

        private:
            void skipWhitespace()
            {
                while (pos < len && std::isspace((unsigned char) src[pos]))
                    pos++;
            }

            void skipLine()
            {
                while (pos < len && src[pos] != '\n')
                    pos++;
                if (pos < len)
                    pos++;
            }

            bool skipComment()
            {
                if (pos + 1 >= len)
                    return false;
                if (src[pos] == '/' && src[pos + 1] == '/')
                {
                    skipLine();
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
                    skipWhitespace();
                    if (!skipComment())
                        break;
                }
            }

            void skipPreprocessor()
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

            bool matchChar(char c)
            {
                skip();
                if (pos < len && src[pos] == c)
                {
                    pos++;
                    return true;
                }
                return false;
            }

            bool parseIdent(String& out)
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

            bool matchIdent(const char* word)
            {
                size_t saved = pos;
                String ident;
                if (!parseIdent(ident) || ident != word)
                {
                    pos = saved;
                    return false;
                }
                return true;
            }

            bool parseStringLiteral(String& out)
            {
                skip();
                if (pos >= len || src[pos] != '"')
                    return false;
                pos++;
                size_t begin = pos;
                while (pos < len && src[pos] != '"')
                {
                    if (src[pos] == '\\' && pos + 1 < len)
                        pos += 2;
                    else
                        pos++;
                }
                out = String(src + begin, pos - begin);
                if (pos < len && src[pos] == '"')
                    pos++;
                return true;
            }

            void skipCv(bool& isConst)
            {
                while (true)
                {
                    if (matchIdent("const"))
                    {
                        isConst = true;
                        continue;
                    }
                    if (matchIdent("volatile"))
                        continue;
                    return;
                }
            }

            bool parseType(CxxType& out, String& error)
            {
                bool typeConst = false;
                skipCv(typeConst);

                if (matchIdent("struct"))
                    skipCv(typeConst);

                String base;
                if (!parseIdent(base))
                {
                    error = String::format("expected a C++ type at byte %d.", (int) pos);
                    return false;
                }

                while (matchChar(':'))
                {
                    if (!matchChar(':'))
                    {
                        error = String::format("expected '::' in type name at byte %d.", (int) pos);
                        return false;
                    }
                    String part;
                    if (!parseIdent(part))
                    {
                        error = String::format("expected identifier after '::' at byte %d.", (int) pos);
                        return false;
                    }
                    base += "::";
                    base += part;
                }

                skipCv(typeConst);

                int stars = 0;
                bool pointerConst = false;
                while (matchChar('*'))
                {
                    stars++;
                    bool afterStar = false;
                    skipCv(afterStar);
                    if (afterStar)
                        pointerConst = true;
                }

                bool isRef = matchChar('&');
                if (isRef && matchChar('&'))
                {
                    error = "rvalue references are not mapped in this toolchain revision.";
                    return false;
                }

                out.base = base;
                out.stars = stars;
                out.typeConst = typeConst;
                out.pointerConst = pointerConst;
                out.isRef = isRef;
                return true;
            }

            bool parseParams(CxxFuncDecl& fn, String& error)
            {
                if (matchIdent("void"))
                    return true;

                while (true)
                {
                    if (matchChar('.'))
                    {
                        if (!(matchChar('.') && matchChar('.')))
                        {
                            error = String::format("expected '...' in declaration of '%s'.", fn.name.cstr());
                            return false;
                        }
                        fn.varg = true;
                        return true;
                    }

                    CxxParam param;
                    if (!parseType(param.type, error))
                        return false;

                    String pname;
                    if (parseIdent(pname))
                        param.name = pname;
                    else
                        param.name = String::format("arg%d", (int) fn.params.size() + 1);

                    fn.params.push_back(param);
                    if (matchChar(','))
                        continue;
                    return true;
                }
            }

            const char* src;
            size_t len;
            size_t pos = 0;
        };

        // ---- type map + install ----

        struct MappedParam
        {
            String name = "";
            SemaType* type = nullptr;
            SemaCxxOrigin origin = SemaCxxOrigin::NONE;
        };

        bool isUnfixedWidth(const String& base)
        {
            return base == "int" || base == "long" || base == "short" ||
                base == "signed" || base == "unsigned";
        }

        SemaType* mapScalar(SemaTypeRegistry& reg, const String& base)
        {
            using Getter = SemaTypePrimitive* (SemaTypeRegistry::*)() const;
            static const struct { const char* name; Getter get; } TABLE[] = {
                { "void", &SemaTypeRegistry::typeVoid },
                { "int8_t", &SemaTypeRegistry::typeI8 },
                { "int16_t", &SemaTypeRegistry::typeI16 },
                { "int32_t", &SemaTypeRegistry::typeI32 },
                { "int64_t", &SemaTypeRegistry::typeI64 },
                { "intptr_t", &SemaTypeRegistry::typeI64 },
                { "uint8_t", &SemaTypeRegistry::typeU8 },
                { "uint16_t", &SemaTypeRegistry::typeU16 },
                { "uint32_t", &SemaTypeRegistry::typeU32 },
                { "uint64_t", &SemaTypeRegistry::typeU64 },
                { "size_t", &SemaTypeRegistry::typeU64 },
                { "uintptr_t", &SemaTypeRegistry::typeU64 },
                { "float", &SemaTypeRegistry::typeF32 },
                { "double", &SemaTypeRegistry::typeF64 },
                { "char", &SemaTypeRegistry::typeU8 },
                { "bool", &SemaTypeRegistry::typeBool },
                { "_Bool", &SemaTypeRegistry::typeBool },
            };
            for (const auto& entry : TABLE)
            {
                if (base == entry.name)
                    return (reg.*entry.get)();
            }
            return nullptr;
        }

        bool mapStringOrigin(const CxxType& type, SemaCxxOrigin& origin, String& error)
        {
            if (type.base == "std::string")
            {
                if (type.stars != 0)
                {
                    error = "pointer to std::string is not mapped; use std::string, const std::string, or const std::string&.";
                    return false;
                }
                if (type.isRef && !type.typeConst)
                {
                    error = "writable std::string& is not mapped to String.";
                    return false;
                }
                if (type.isRef)
                    origin = SemaCxxOrigin::CONST_STD_STRING_REF;
                else if (type.typeConst)
                    origin = SemaCxxOrigin::CONST_STD_STRING;
                else
                    origin = SemaCxxOrigin::STD_STRING;
                return true;
            }

            if (type.base == "char" && type.stars == 1 && !type.isRef && type.typeConst)
            {
                origin = SemaCxxOrigin::CONST_CHAR_PTR;
                return true;
            }

            if (type.base == "char" && type.stars == 1)
            {
                error = "writable char* is not mapped to String; use const char*.";
                return false;
            }

            return false;
        }

        SemaTypeStruct* ensureOpaqueStruct(SemaModule* module, const String& name)
        {
            if (SemaTypeSymbol* existing = module->getRoot()->getType(name, false))
                return static_cast<SemaTypeStruct*>(existing->type);
            auto* st = module->newType<SemaTypeStruct>(name);
            auto* sym = module->newTypeSymbol();
            sym->name = name;
            sym->type = st;
            sym->exported = true;
            module->getRoot()->addType(sym);
            module->exportedTypes[name] = sym;
            return st;
        }

        SemaType* mapCxxType(SemaProgram* program, SemaModule* module, const CxxType& type, SemaCxxOrigin& origin, String& error)
        {
            origin = SemaCxxOrigin::NONE;

            if (isUnfixedWidth(type.base))
            {
                error = String::format(
                    "C++ public API must not use unfixed-width type '%s'; use <stdint.h> widths.",
                    type.base.cstr());
                return nullptr;
            }

            SemaTypeRegistry& reg = program->registry();
            if (mapStringOrigin(type, origin, error))
                return reg.typeString();
            if (!error.isEmpty())
                return nullptr;

            SemaType* mapped = mapScalar(reg, type.base);
            const bool opaqueStruct = mapped == nullptr && type.base != "void";

            if (opaqueStruct && type.stars == 0 && !type.isRef)
            {
                error = String::format(
                    "opaque C struct '%s' must be used as a pointer in the interop header.",
                    type.base.cstr());
                return nullptr;
            }

            if (!opaqueStruct && mapped == nullptr && type.base != "void")
            {
                error = String::format("unsupported C++ type '%s' in interop header.", type.base.cstr());
                return nullptr;
            }

            if (type.stars == 0 && !type.isRef)
                return mapped;

            if (type.isRef)
            {
                error = String::format("C++ reference type '%s' is not mapped; use a pointer.",
                    type.base.cstr());
                return nullptr;
            }
            if (type.stars != 1)
            {
                error = String::format("only single-level pointers are mapped to Ref<T>.");
                return nullptr;
            }
            if (type.base == "void")
            {
                origin = SemaCxxOrigin::VOID_PTR;
                return SemaNewHandle(module, SemaTypeKind::REF, reg.typeU8());
            }
            if (opaqueStruct)
            {
                SemaTypeStruct* st = ensureOpaqueStruct(module, type.base);
                origin = type.typeConst ? SemaCxxOrigin::C_CONST_PTR : SemaCxxOrigin::C_PTR;
                return SemaNewHandle(module, SemaTypeKind::REF, st);
            }
            origin = type.typeConst ? SemaCxxOrigin::C_CONST_PTR : SemaCxxOrigin::C_PTR;
            return SemaNewHandle(module, SemaTypeKind::REF, mapped);
        }

        bool mapFuncDecl(
            SemaProgram* program,
            SemaModule* module,
            const CxxFuncDecl& decl,
            SemaType*& ret,
            SemaCxxOrigin& retOrigin,
            std::vector<MappedParam>& params,
            String& error)
        {
            retOrigin = SemaCxxOrigin::NONE;
            ret = mapCxxType(program, module, decl.ret, retOrigin, error);
            if (ret == nullptr)
                return false;

            for (const CxxParam& p : decl.params)
            {
                MappedParam mapped;
                mapped.name = p.name;
                mapped.type = mapCxxType(program, module, p.type, mapped.origin, error);
                if (mapped.type == nullptr)
                    return false;
                if (mapped.type->isVoid())
                {
                    error = String::format(
                        "parameter '%s' of '%s' cannot have type void.",
                        mapped.name.cstr(),
                        decl.name.cstr());
                    return false;
                }
                params.push_back(mapped);
            }
            return true;
        }

        bool installFunc(
            SemaModule* module,
            const String& name,
            SemaType* ret,
            SemaCxxOrigin retOrigin,
            bool varg,
            bool externC,
            const std::vector<MappedParam>& params,
            String& error)
        {
            if (module->getRoot()->getValue(name, false) != nullptr)
            {
                error = String::format("duplicate C++ function '%s' in module '%s'.", name.cstr(), module->getName().cstr());
                return false;
            }

            auto* funcType = module->newType<SemaTypeFunc>(name);
            funcType->ret = ret;
            funcType->varg = varg;
            for (const MappedParam& p : params)
                funcType->params.push_back(p.type);

            SemaFunc* func = module->newFunc();
            func->name = name;
            func->type = funcType;
            func->ret = ret;
            func->retCxxOrigin = retOrigin;
            func->externC = externC;
            for (const MappedParam& p : params)
            {
                SemaFunc::Param fp;
                fp.name = p.name;
                fp.type = p.type;
                fp.variable = false;
                fp.cxxOrigin = p.origin;
                func->params.push_back(fp);
            }

            auto* sym = module->newValueSymbol();
            sym->name = name;
            sym->type = funcType;
            sym->mutability = false;
            sym->exported = true;
            sym->nativeImport = true;
            sym->externC = externC;
            sym->func = func;
            sym->scope = module->getRoot();
            module->getRoot()->addValue(sym);
            module->exportedValues[name] = sym;

            SemaDecl* d = module->newDecl(SemaDeclKind::FUNC);
            d->func = func;
            module->toplevels().push_back(d);
            return true;
        }
    }

    bool CxxMapper::bindFile(
        SemaProgram* program,
        const String& modulePath,
        const String& headerPath,
        String& error)
    {
        String source;
        if (!File::readText(headerPath, source))
        {
            error = String::format("failed to read C++ header '%s'.", headerPath.cstr());
            return false;
        }
        return bindSource(program, modulePath, source, error);
    }

    bool CxxMapper::bindSource(
        SemaProgram* program,
        const String& modulePath,
        const String& source,
        String& error)
    {
        error = "";
        if (program == nullptr)
        {
            error = "C++ mapper requires a program.";
            return false;
        }
        if (modulePath.isEmpty())
        {
            error = "C++ module path is empty.";
            return false;
        }
        if (program->getModule(modulePath) != nullptr)
        {
            error = String::format("module '%s' is already registered.", modulePath.cstr());
            return false;
        }

        std::vector<CxxFuncDecl> decls;
        CxxHeaderParser parser(source);
        if (!parser.parse(decls, error))
            return false;

        struct MappedFunc
        {
            String name = "";
            SemaType* ret = nullptr;
            SemaCxxOrigin retOrigin = SemaCxxOrigin::NONE;
            bool varg = false;
            bool externC = false;
            std::vector<MappedParam> params = {};
        };

        SemaModule* module = program->createModule(modulePath);
        module->isC = true;
        program->builtins().inject(module);

        std::vector<MappedFunc> mapped;
        for (const CxxFuncDecl& decl : decls)
        {
            MappedFunc fn;
            fn.name = decl.name;
            fn.varg = decl.varg;
            fn.externC = decl.externC;
            if (!mapFuncDecl(program, module, decl, fn.ret, fn.retOrigin, fn.params, error))
                return false;
            mapped.push_back(fn);
        }

        for (const MappedFunc& fn : mapped)
        {
            if (!installFunc(module, fn.name, fn.ret, fn.retOrigin, fn.varg, fn.externC, fn.params, error))
                return false;
        }
        return true;
    }
}
