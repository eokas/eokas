#pragma once

#include "Unit.h"
#include "Elang/Source/compiler/Parser.h"
#include "Elang/Source/compiler/Scanner.h"
#include "Elang/Source/cpp/CppBackend.h"
#include "Elang/Source/sema/SemaAnalyzer.h"
#include "Elang/Source/sema/SemaExpr.h"
#include "Elang/Source/sema/SemaSatisfaction.h"
#include "Elang/Source/pkg/Package.h"
#include "Elang/Source/pkg/CxxMapper.h"

namespace eokas {
namespace elang_test {

// Minimal kernel surface used by Heap / operator-schema tests.
inline const char* KERNEL_SRC =
    "module eokas.kernel {\n"
    "  export schema Add<T> { func add(val rhs: T) -> T; }\n"
    "  export schema Equals<T> { func equals(val rhs: T) -> Bool; }\n"
    "  export schema Compare<T> { func compare(val rhs: T) -> I32; }\n"
    "  export schema Predicate<T> {\n"
    "    func and(val rhs: T) -> T;\n"
    "    func or(val rhs: T) -> T;\n"
    "    func not() -> T;\n"
    "  }\n"
    "  export schema IndexOp<Index, Item> { func index(val i: Index) -> Item; }\n"
    "  export schema ToI8 { func toI8() -> I8; }\n"
    "  export schema ToI16 { func toI16() -> I16; }\n"
    "  export schema ToI32 { func toI32() -> I32; }\n"
    "  export schema ToI64 { func toI64() -> I64; }\n"
    "  export schema ToU8 { func toU8() -> U8; }\n"
    "  export schema ToU16 { func toU16() -> U16; }\n"
    "  export schema ToU32 { func toU32() -> U32; }\n"
    "  export schema ToU64 { func toU64() -> U64; }\n"
    "  export schema ToF32 { func toF32() -> F32; }\n"
    "  export schema ToF64 { func toF64() -> F64; }\n"
    "  export schema ToBool { func toBool() -> Bool; }\n"
    "  export schema ToString { func toString() -> String; }\n"
    "};\n";

inline String srcModule(const char* items, const char* name = "demo")
{
    return String("module ") + name + " {\n" + items + "\n};\n";
}

inline String srcFunc(const char* stmts)
{
    String body = String("  func f() -> I32 {\n") + stmts + "\n    return 0;\n  }\n";
    return srcModule(body.cstr());
}

struct Tokens
{
    Scanner scanner;

    explicit Tokens(const char* src)
    {
        scanner.ready(src);
    }

    Token& next()
    {
        scanner.nextToken();
        return scanner.token();
    }

    Token::TokenType type()
    {
        return scanner.token().type;
    }

    const String& value()
    {
        return scanner.token().value;
    }
};

inline bool parseOk(const char* src)
{
    Parser p;
    AstNodeModule* ast = p.parse(src);
    return ast != nullptr && p.error().isEmpty();
}

inline bool parseOk(const String& src)
{
    return parseOk(src.cstr());
}

inline bool parseFail(const char* src)
{
    Parser p;
    AstNodeModule* ast = p.parse(src);
    return ast == nullptr || !p.error().isEmpty();
}

inline bool parseFail(const String& src)
{
    return parseFail(src.cstr());
}

inline String parseError(const char* src)
{
    Parser p;
    p.parse(src);
    return p.error();
}

inline bool semaOk(const char* src)
{
    Parser p;
    AstNodeModule* ast = p.parse(src);
    if (ast == nullptr)
        return false;
    SemaProgram program;
    SemaAnalyzer analyzer(&program);
    SemaModule* module = analyzer.analyze(ast);
    return module != nullptr && module->ok();
}

inline bool semaOk(const String& src)
{
    return semaOk(src.cstr());
}

inline bool semaFail(const char* src)
{
    Parser p;
    AstNodeModule* ast = p.parse(src);
    if (ast == nullptr)
        return true;
    SemaProgram program;
    SemaAnalyzer analyzer(&program);
    analyzer.analyze(ast);
    SemaModule* stored = program.getModule(ast->name);
    return stored != nullptr && stored->diagnostics().hasErrors();
}

inline bool semaFail(const String& src)
{
    return semaFail(src.cstr());
}

inline String semaDump(const char* src)
{
    Parser p;
    AstNodeModule* ast = p.parse(src);
    if (ast == nullptr)
        return p.error();
    SemaProgram program;
    SemaAnalyzer analyzer(&program);
    analyzer.analyze(ast);
    SemaModule* stored = program.getModule(ast->name);
    return stored != nullptr ? stored->diagnostics().dump() : String();
}

inline String semaDump(const String& src)
{
    return semaDump(src.cstr());
}

inline bool semaErrorContains(const char* src, const char* needle)
{
    return semaDump(src).contains(needle);
}

inline String codegen(const char* src)
{
    Parser p;
    AstNodeModule* ast = p.parse(src);
    if (ast == nullptr)
        return "";
    SemaProgram program;
    SemaAnalyzer analyzer(&program);
    SemaModule* module = analyzer.analyze(ast);
    if (module == nullptr || !module->ok())
        return "";
    CppBackend backend;
    String source = backend.generate(module);
    return backend.error().isEmpty() ? source : String();
}

inline String codegen(const String& src)
{
    return codegen(src.cstr());
}

inline bool moduleHasEntry(SemaModule* module)
{
    if (module == nullptr)
        return false;
    for (SemaDecl* decl : module->toplevels())
    {
        if (decl != nullptr &&
            decl->kind == SemaDeclKind::FUNC &&
            decl->func != nullptr &&
            decl->func->isMain)
            return true;
    }
    return false;
}

struct Analyze
{
    Parser parser;
    SemaProgram program;
    AstNodeModule* ast = nullptr;
    SemaModule* module = nullptr;

    bool load(const char* src, const char* entry = nullptr)
    {
        parser.clear();
        ast = parser.parse(src);
        if (ast == nullptr)
            return false;
        if (entry != nullptr)
            program.entryModulePath = entry;
        SemaAnalyzer analyzer(&program);
        module = analyzer.analyze(ast);
        SemaModule* stored = program.getModule(ast->name);
        if (module == nullptr)
            module = stored;
        return stored != nullptr;
    }

    bool ok() const
    {
        return module != nullptr && module->ok();
    }

    SemaModule* stored() const
    {
        if (ast == nullptr)
            return nullptr;
        return program.getModule(ast->name);
    }

    String dump() const
    {
        SemaModule* m = stored();
        return m != nullptr ? m->diagnostics().dump() : parser.error();
    }

    SemaType* typeOf(const char* name) const
    {
        SemaModule* m = stored();
        if (m == nullptr || m->getRoot() == nullptr)
            return nullptr;
        SemaTypeSymbol* sym = m->getRoot()->getType(name);
        return sym != nullptr ? sym->type : nullptr;
    }

    bool couldCast(const char* fromName, const char* toName) const
    {
        SemaType* from = typeOf(fromName);
        SemaType* to = typeOf(toName);
        if (from == nullptr || to == nullptr)
            return false;
        return SemaTypeRegistry::couldCastTo(from, to);
    }

    bool satisfies(const char* typeName, const char* schemaName) const
    {
        SemaType* t = typeOf(typeName);
        SemaType* s = typeOf(schemaName);
        if (t == nullptr || s == nullptr || !s->isSchema())
            return false;
        return SemaSatisfaction::satisfies(t, static_cast<SemaTypeSchema*>(s));
    }
};

struct WithKernel
{
    Parser pk;
    Parser pd;
    SemaProgram program;
    SemaModule* kernel = nullptr;
    SemaModule* demo = nullptr;

    bool loadKernel()
    {
        AstNodeModule* k = pk.parse(KERNEL_SRC);
        if (k == nullptr)
            return false;
        SemaAnalyzer ak(&program);
        kernel = ak.analyze(k);
        if (kernel == nullptr || !kernel->ok())
            return false;
        String err;
        return program.builtins().bindFromKernel(kernel, err);
    }

    bool compileDemo(const char* src)
    {
        if (!loadKernel())
            return false;
        AstNodeModule* d = pd.parse(src);
        if (d == nullptr)
            return false;
        SemaAnalyzer ad(&program);
        demo = ad.analyze(d);
        return demo != nullptr && demo->ok();
    }

    bool demoHasError(const char* src)
    {
        if (!loadKernel())
            return true;
        AstNodeModule* d = pd.parse(src);
        if (d == nullptr)
            return true;
        SemaAnalyzer ad(&program);
        ad.analyze(d);
        SemaModule* stored = program.getModule(d->name);
        return stored != nullptr && stored->diagnostics().hasErrors();
    }

    String codegen()
    {
        if (kernel == nullptr || demo == nullptr)
            return "";
        CppBackend backend;
        String source = backend.generateProgram({kernel, demo});
        return backend.error().isEmpty() ? source : String();
    }
};

}
}
