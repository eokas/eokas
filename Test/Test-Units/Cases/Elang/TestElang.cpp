#include "Unit.h"
#include "Elang/Source/compiler/Parser.h"
#include "Elang/Source/compiler/Scanner.h"
#include "Elang/Source/cpp/CppBackend.h"
#include "Elang/Source/sema/SemaAnalyzer.h"
#include "Elang/Source/sema/SemaSatisfaction.h"
#include "Elang/Source/pkg/Package.h"
#include "Elang/Source/pkg/CxxMapper.h"

using namespace eokas;

EOKAS_TEST_CASE(elang) {
    Scanner scanner;
    scanner.ready("module demo { }");
    scanner.nextToken();
    EOKAS_EXPECT(scanner.token().type == Token::MODULE);
    scanner.nextToken();
    EOKAS_EXPECT(scanner.token().type == Token::ID);
    EOKAS_EXPECT(scanner.token().value == "demo");
    scanner.nextToken();
    EOKAS_EXPECT(scanner.token().type == Token::LCB);

    Parser parser;
    AstNodeModule* ast = parser.parse("module demo { };");
    EOKAS_EXPECT(ast != nullptr);
    EOKAS_EXPECT(ast->name == "demo");
    EOKAS_EXPECT(parser.error().isEmpty());

    SemaProgram program;
    SemaAnalyzer analyzer(&program);
    SemaModule* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->getName() == "demo");

    CppBackend backend;
    String source = backend.generate(module);
    EOKAS_EXPECT(backend.error().isEmpty());
    EOKAS_EXPECT(source.contains("demo"));
    return 0;
}

EOKAS_TEST_CASE(elangScannerKeywords) {
    Scanner s;
    s.ready("proc void");
    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::PROC);
    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::VOID);
    return 0;
}

EOKAS_TEST_CASE(elangScannerLexErrors) {
    Scanner s;
    s.ready("# $ 'x' 0x 1d /* unclosed");

    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::UNKNOWN);
    EOKAS_EXPECT(s.token().value == "#");

    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::UNKNOWN);
    EOKAS_EXPECT(s.token().value == "$");

    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::UNKNOWN);
    EOKAS_EXPECT(s.token().value == "'");

    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::ID);
    EOKAS_EXPECT(s.token().value == "x");

    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::UNKNOWN);
    EOKAS_EXPECT(s.token().value == "'");

    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::UNKNOWN);
    EOKAS_EXPECT(s.token().value == "0x");

    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::INT_D);
    EOKAS_EXPECT(s.token().value == "1");

    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::ID);
    EOKAS_EXPECT(s.token().value == "d");

    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::UNKNOWN);

    s.nextToken();
    EOKAS_EXPECT(s.token().type == Token::EOS);
    return 0;
}

EOKAS_TEST_CASE(elangParserProcArrayCompare) {
    Parser p;
    const char* src =
        "module demo {\n"
        "  proc Handler(val x: I32) -> void;\n"
        "  struct Point { var x: I32 = 0; }\n"
        "  func main() -> I32 {\n"
        "    var xs = Array<I32>{1, 2};\n"
        "    var pt = Point { x = 1 };\n"
        "    var ok = 1 < 2;\n"
        "    return 0;\n"
        "  }\n"
        "};";
    auto* ast = p.parse(src);
    EOKAS_EXPECT(ast != nullptr);
    EOKAS_EXPECT(p.error().isEmpty());
    EOKAS_EXPECT(ast->items.size() == 3);
    EOKAS_EXPECT(ast->items[0]->category == AstCategory::PROC_DEF);
    return 0;
}

EOKAS_TEST_CASE(elangParserRejects) {
    Parser p;
    EOKAS_EXPECT(p.parse("module demo { func f() -> I32 { struct X { } return 0; } };") == nullptr);
    p.clear();
    EOKAS_EXPECT(p.parse("module demo { func f() -> I32 { var x: void = 0; return 0; } };") == nullptr);
    p.clear();
    EOKAS_EXPECT(p.parse("module demo { func g() -> I32; };") == nullptr);
    p.clear();
    EOKAS_EXPECT(p.parse("module demo { schema S { var x: I32; } };") == nullptr);
    return 0;
}

EOKAS_TEST_CASE(elangPackageManifest) {
    const char* json =
        "{"
        "  \"package\": { \"name\": \"run-pkg\", \"version\": \"0.1.0\", \"lang\": \"Eokas@01\" },"
        "  \"modules\": [\"app.main\"],"
        "  \"target\": { \"name\": \"run-pkg\", \"kind\": \"executable\" }"
        "}";
    PackageManifest pkg;
    EOKAS_EXPECT(PackageManifest::loadJson(json, pkg));
    EOKAS_EXPECT(pkg.name == "run-pkg");
    EOKAS_EXPECT(pkg.lang == "Eokas@01");
    EOKAS_EXPECT(pkg.modules.size() == 1);
    EOKAS_EXPECT(pkg.modules[0] == "app.main");
    EOKAS_EXPECT(pkg.isExecutable());
    EOKAS_EXPECT(pkg.artifactName() == "run-pkg");

    PackageManifest staticLib;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{\"package\":{\"name\":\"math-lib\",\"version\":\"0.1.0\",\"lang\":\"Eokas@01\"},"
        "\"modules\":[\"eokas.math\"],\"target\":{\"kind\":\"static\"}}",
        staticLib));
    EOKAS_EXPECT(!staticLib.isExecutable());
    EOKAS_EXPECT(staticLib.target.kind == PackageTargetKind::Static);
    EOKAS_EXPECT(staticLib.artifactName() == "math-lib");

    PackageManifest dynamicLib;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\",\"lang\":\"Eokas@01\"},"
        "\"modules\":[\"eokas.math\"],\"target\":{\"name\":\"math\",\"kind\":\"dynamic\"}}",
        dynamicLib));
    EOKAS_EXPECT(dynamicLib.target.kind == PackageTargetKind::Dynamic);
    EOKAS_EXPECT(dynamicLib.artifactName() == "math");

    PackageManifest badKind;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\",\"lang\":\"Eokas@01\"},"
        "\"modules\":[\"eokas.math\"],\"target\":{\"kind\":\"dll\"}}",
        badKind));
    EOKAS_EXPECT(badKind.error.contains("target.kind"));

    PackageManifest extraFields;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\",\"lang\":\"Eokas@01\"},"
        "\"modules\":[\"app.main\"],\"lib\":{},"
        "\"bins\":[{\"name\":\"x\",\"module\":\"app.main\"}],"
        "\"target\":{\"kind\":\"executable\",\"path\":\"Source/main.eokas\",\"module\":\"app.main\"}}",
        extraFields));
    EOKAS_EXPECT(extraFields.isExecutable());

    PackageManifest missingTarget;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\",\"lang\":\"Eokas@01\"},\"modules\":[\"app.main\"]}",
        missingTarget));
    EOKAS_EXPECT(missingTarget.error.contains("target"));

    PackageManifest missingKind;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\",\"lang\":\"Eokas@01\"},"
        "\"modules\":[\"app.main\"],\"target\":{\"name\":\"x\"}}",
        missingKind));
    EOKAS_EXPECT(missingKind.error.contains("target.kind"));

    PackageManifest badLang;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\",\"lang\":\"eokas@01\"},\"modules\":[\"app.main\"]}",
        badLang));
    EOKAS_EXPECT(badLang.error.contains("Eokas@01"));

    PackageManifest eokasWithCModules;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{"
        "  \"package\": { \"name\": \"x\", \"version\": \"0.1.0\", \"lang\": \"Eokas@01\" },"
        "  \"modules\": [\"app.main\"],"
        "  \"cModules\": { \"stdio\": \"Source/stdio.h\" }"
        "}",
        eokasWithCModules));

    PackageManifest cxxPkg;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{"
        "  \"package\": { \"name\": \"cxx.math\", \"version\": \"0.1.0\", \"lang\": \"C++@17\" },"
        "  \"modules\": [\"cxx.math\"],"
        "  \"cModules\": { \"cxx.math\": \"Source/math.hpp\" },"
        "  \"target\": { \"kind\": \"static\" }"
        "}",
        cxxPkg));
    EOKAS_EXPECT(cxxPkg.isCxx());
    EOKAS_EXPECT(cxxPkg.cxxYear() == "17");
    EOKAS_EXPECT(cxxPkg.cModules.size() == 1);
    EOKAS_EXPECT(cxxPkg.target.kind == PackageTargetKind::Static);
    EOKAS_EXPECT(cxxPkg.isLibrary());
    EOKAS_EXPECT(!cxxPkg.isExecutable());

    PackageManifest cxx20;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{"
        "  \"package\": { \"name\": \"x\", \"version\": \"0.1.0\", \"lang\": \"C++@20\" },"
        "  \"modules\": [\"x\"],"
        "  \"cModules\": { \"x\": \"Source/x.hpp\" },"
        "  \"target\": { \"kind\": \"dynamic\" }"
        "}",
        cxx20));
    EOKAS_EXPECT(cxx20.lang == "C++@20");
    EOKAS_EXPECT(cxx20.target.kind == PackageTargetKind::Dynamic);
    EOKAS_EXPECT(cxx20.isLibrary());

    PackageManifest badCxxLang;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\",\"lang\":\"c++@17\"},"
        "\"modules\":[\"x\"],\"cModules\":{\"x\":\"Source/x.hpp\"},\"target\":{\"kind\":\"static\"}}",
        badCxxLang));
    EOKAS_EXPECT(badCxxLang.error.contains("C++@"));

    PackageManifest badCxxYear;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\",\"lang\":\"C++@99\"},"
        "\"modules\":[\"x\"],\"cModules\":{\"x\":\"Source/x.hpp\"},\"target\":{\"kind\":\"static\"}}",
        badCxxYear));

    PackageManifest cxxExecutable;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{"
        "  \"package\": { \"name\": \"elang\", \"version\": \"1.0.0\", \"lang\": \"C++@17\" },"
        "  \"modules\": [],"
        "  \"cModules\": {},"
        "  \"dependencies\": { \"eokas.base\": { \"path\": \"../Base\" } },"
        "  \"target\": { \"name\": \"Elang\", \"kind\": \"executable\" }"
        "}",
        cxxExecutable));
    EOKAS_EXPECT(cxxExecutable.isCxx());
    EOKAS_EXPECT(cxxExecutable.isExecutable());
    EOKAS_EXPECT(!cxxExecutable.isLibrary());
    EOKAS_EXPECT(cxxExecutable.artifactName() == "Elang");
    EOKAS_EXPECT(cxxExecutable.dependencies.size() == 1);
    EOKAS_EXPECT(cxxExecutable.dependencies[0].name == "eokas.base");
    EOKAS_EXPECT(cxxExecutable.dependencies[0].path == "../Base");

    PackageManifest cxxMissingModules;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{"
        "  \"package\": { \"name\": \"x\", \"version\": \"0.1.0\", \"lang\": \"C++@14\" },"
        "  \"modules\": [\"x\"],"
        "  \"target\": { \"kind\": \"static\" }"
        "}",
        cxxMissingModules));
    EOKAS_EXPECT(cxxMissingModules.error.contains("cModules"));
    return 0;
}

EOKAS_TEST_CASE(elangCxxMapper) {
    SemaProgram program;
    CxxMapper mapper;
    String error;
    const char* header =
        "#pragma once\n"
        "#include <stdint.h>\n"
        "extern \"C\" {\n"
        "int32_t printf(const char* format, ...);\n"
        "int32_t system(const char* command);\n"
        "}\n";
    EOKAS_EXPECT(mapper.bindSource(&program, "stdio", header, error));
    EOKAS_EXPECT(error.isEmpty());

    SemaModule* module = program.getModule("stdio");
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->isC);
    EOKAS_EXPECT(module->exportedValues.find("printf") != module->exportedValues.end());
    EOKAS_EXPECT(module->exportedValues.find("system") != module->exportedValues.end());

    SemaValueSymbol* printfSym = module->exportedValues["printf"];
    EOKAS_EXPECT(printfSym != nullptr);
    EOKAS_EXPECT(printfSym->nativeImport);
    EOKAS_EXPECT(printfSym->externC);
    EOKAS_EXPECT(printfSym->type != nullptr);
    EOKAS_EXPECT(printfSym->type->isFunc());
    auto* ft = static_cast<SemaTypeFunc*>(printfSym->type);
    EOKAS_EXPECT(ft->varg);
    EOKAS_EXPECT(ft->params.size() == 1);
    EOKAS_EXPECT(ft->params[0] != nullptr && ft->params[0]->isString());
    EOKAS_EXPECT(ft->ret != nullptr && ft->ret->isInteger());

    SemaProgram cxxProg;
    const char* cxxHeader =
        "extern \"C\" {\n"
        "int32_t cxx_add(int32_t a, int32_t b);\n"
        "}\n"
        "extern \"C\" int32_t cxx_mul(int32_t a, int32_t b);\n";
    EOKAS_EXPECT(mapper.bindSource(&cxxProg, "cxx.math", cxxHeader, error));
    SemaModule* cxxMod = cxxProg.getModule("cxx.math");
    EOKAS_EXPECT(cxxMod != nullptr);
    EOKAS_EXPECT(cxxMod->exportedValues.find("cxx_add") != cxxMod->exportedValues.end());
    EOKAS_EXPECT(cxxMod->exportedValues.find("cxx_mul") != cxxMod->exportedValues.end());
    EOKAS_EXPECT(cxxMod->exportedValues["cxx_add"]->externC);
    EOKAS_EXPECT(cxxMod->exportedValues["cxx_add"]->nativeImport);

    SemaProgram cxxAbi;
    const char* cxxAbiHeader = "int32_t cxx_sub(int32_t a, int32_t b);\n";
    EOKAS_EXPECT(mapper.bindSource(&cxxAbi, "cxx.sub", cxxAbiHeader, error));
    SemaValueSymbol* subSym = cxxAbi.getModule("cxx.sub")->exportedValues["cxx_sub"];
    EOKAS_EXPECT(subSym != nullptr);
    EOKAS_EXPECT(subSym->nativeImport);
    EOKAS_EXPECT(!subSym->externC);

    SemaProgram bad;
    String badError;
    EOKAS_EXPECT(!mapper.bindSource(&bad, "stdio", "int printf(const char* format);\n", badError));
    EOKAS_EXPECT(badError.contains("unfixed-width"));
    return 0;
}

EOKAS_TEST_CASE(elangCCallCodegen) {
    SemaProgram program;
    CxxMapper mapper;
    String error;
    EOKAS_EXPECT(mapper.bindSource(
        &program,
        "stdio",
        "int32_t printf(const char* format, ...);\n",
        error));

    Parser p;
    AstNodeModule* ast = p.parse(
        "module app.main {\n"
        "  import stdio;\n"
        "  func main(val args: Array<String>) -> I32 {\n"
        "    printf(\"Hello\\n\");\n"
        "    return 0;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(ast != nullptr);

    program.entryModulePath = "app.main";
    SemaAnalyzer analyzer(&program);
    SemaModule* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->ok());

    CppBackend backend;
    String source = backend.generateProgram({ program.getModule("stdio"), module });
    EOKAS_EXPECT(backend.error().isEmpty());
    EOKAS_EXPECT(source.contains("extern \"C\""));
    EOKAS_EXPECT(source.contains("printf("));
    EOKAS_EXPECT(source.contains(".c_str()"));
    EOKAS_EXPECT(!source.contains("std::int32_t printf(") || source.contains("extern \"C\""));
    return 0;
}

EOKAS_TEST_CASE(elangArrayAndSpecTypes) {
    Parser p;
    AstNodeModule* ast = p.parse(
        "module demo {\n"
        "  func id(val xs: Array<String>) -> I32 {\n"
        "    return 0;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(ast != nullptr);
    EOKAS_EXPECT(p.error().isEmpty());

    SemaProgram program;
    SemaAnalyzer analyzer(&program);
    SemaModule* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->ok());
    return 0;
}

static bool moduleHasEntry(SemaModule* module) {
    if (module == nullptr)
        return false;
    for (SemaDecl* decl : module->toplevels()) {
        if (decl != nullptr &&
            decl->kind == SemaDeclKind::FUNC &&
            decl->func != nullptr &&
            decl->func->isMain)
            return true;
    }
    return false;
}

EOKAS_TEST_CASE(elangEntryFunction) {
    const char* okSrc =
        "module app.main {\n"
        "  func main(val args: Array<String>) -> I32 {\n"
        "    return 0;\n"
        "  }\n"
        "};\n";

    Parser p;
    AstNodeModule* ast = p.parse(okSrc);
    EOKAS_EXPECT(ast != nullptr);

    SemaProgram program;
    program.entryModulePath = "app.main";
    SemaAnalyzer analyzer(&program);
    SemaModule* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(moduleHasEntry(module));

    CppBackend backend;
    String source = backend.generate(module);
    EOKAS_EXPECT(backend.error().isEmpty());
    EOKAS_EXPECT(source.contains("eokas_entry"));
    EOKAS_EXPECT(source.contains("for (int i = 1; i < argc; ++i)"));
    EOKAS_EXPECT(!source.contains("int main(int argc, char** argv) {\n    return 0;"));
    return 0;
}

EOKAS_TEST_CASE(elangSemaArrayRefAndRejects) {
    auto expectSemaError = [](const char* src) -> bool {
        Parser p;
        AstNodeModule* ast = p.parse(src);
        if (ast == nullptr)
            return false;
        SemaProgram program;
        SemaAnalyzer analyzer(&program);
        analyzer.analyze(ast);
        SemaModule* stored = program.getModule(ast->name);
        return stored != nullptr && stored->diagnostics().hasErrors();
    };

    {
        Parser p;
        AstNodeModule* ast = p.parse(
            "module demo {\n"
            "  func f() -> I32 {\n"
            "    var xs = Array<I32>{1, 2};\n"
            "    return 0;\n"
            "  }\n"
            "};\n");
        EOKAS_EXPECT(ast != nullptr);
        SemaProgram program;
        SemaAnalyzer analyzer(&program);
        SemaModule* module = analyzer.analyze(ast);
        EOKAS_EXPECT(module != nullptr);
        EOKAS_EXPECT(module->ok());

        CppBackend backend;
        String source = backend.generate(module);
        EOKAS_EXPECT(backend.error().isEmpty());
        EOKAS_EXPECT(source.contains("std::vector<std::int32_t>{"));
        EOKAS_EXPECT(!source.contains("std::vector<std::vector<std::int32_t>"));
    }

    EOKAS_EXPECT(expectSemaError(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var xs = Array<I32>{1, \"x\"};\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(expectSemaError(
        "module demo {\n"
        "  func f(val x: Heap<I32>) -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(expectSemaError(
        "module demo {\n"
        "  func f(val x: Slot<I32>) -> I32 { return 0; }\n"
        "};\n"));

    {
        Parser p;
        AstNodeModule* ast = p.parse(
            "module demo {\n"
            "  func f(val x: Ref<I32>) -> I32 { return 0; }\n"
            "};\n");
        EOKAS_EXPECT(ast != nullptr);
        SemaProgram program;
        SemaAnalyzer analyzer(&program);
        SemaModule* module = analyzer.analyze(ast);
        EOKAS_EXPECT(module != nullptr);
        EOKAS_EXPECT(module->ok());
    }

    {
        SemaProgram program;
        Parser pA;
        AstNodeModule* a = pA.parse(
            "module a {\n"
            "  export val foo: I32 = 1;\n"
            "};\n");
        EOKAS_EXPECT(a != nullptr);
        SemaAnalyzer analyzeA(&program);
        EOKAS_EXPECT(analyzeA.analyze(a) != nullptr);

        Parser pB;
        AstNodeModule* b = pB.parse(
            "module b {\n"
            "  export val foo: I32 = 2;\n"
            "};\n");
        EOKAS_EXPECT(b != nullptr);
        SemaAnalyzer analyzeB(&program);
        EOKAS_EXPECT(analyzeB.analyze(b) != nullptr);

        Parser pApp;
        AstNodeModule* app = pApp.parse(
            "module app {\n"
            "  import a;\n"
            "  import b;\n"
            "};\n");
        EOKAS_EXPECT(app != nullptr);
        SemaAnalyzer analyzeApp(&program);
        analyzeApp.analyze(app);
        SemaModule* appMod = program.getModule("app");
        EOKAS_EXPECT(appMod != nullptr);
        EOKAS_EXPECT(appMod->diagnostics().hasErrors());
    }

    EOKAS_EXPECT(expectSemaError(
        "module demo {\n"
        "  export missing.mod;\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(elangSemaControlCondMustBeBool) {
    auto dumpSema = [](const char* src) -> String {
        Parser p;
        AstNodeModule* ast = p.parse(src);
        if (ast == nullptr)
            return "";
        SemaProgram program;
        SemaAnalyzer analyzer(&program);
        analyzer.analyze(ast);
        SemaModule* stored = program.getModule(ast->name);
        if (stored == nullptr)
            return "";
        return stored->diagnostics().dump();
    };

    {
        Parser p;
        AstNodeModule* ast = p.parse(
            "module demo {\n"
            "  func f() -> I32 {\n"
            "    var n: I32 = 0;\n"
            "    var ok: Bool = true;\n"
            "    if (ok) { n = 1; }\n"
            "    if (n < 1) { n = 1; }\n"
            "    while (n < 3) { n = n + 1; }\n"
            "    for (var i: I32 = 0; i < 2; i = i + 1) { n = n + i; }\n"
            "    var t: I32 = ok ? 1 : 0;\n"
            "    return n + t;\n"
            "  }\n"
            "};\n");
        EOKAS_EXPECT(ast != nullptr);
        SemaProgram program;
        SemaAnalyzer analyzer(&program);
        SemaModule* module = analyzer.analyze(ast);
        EOKAS_EXPECT(module != nullptr);
        EOKAS_EXPECT(module->ok());
    }

    String ifInt = dumpSema(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1;\n"
        "    if (n) { return 0; }\n"
        "    return 1;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(ifInt.contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(ifInt.contains("(if)"));

    String whileInt = dumpSema(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    while (1) { break; }\n"
        "    return 0;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(whileInt.contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(whileInt.contains("(while)"));

    String forInt = dumpSema(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    for (var i: I32 = 0; i; i = i + 1) { break; }\n"
        "    return 0;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(forInt.contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(forInt.contains("(for)"));

    EOKAS_EXPECT(dumpSema(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var x: F32 = 1.0f;\n"
        "    if (x) { return 0; }\n"
        "    return 1;\n"
        "  }\n"
        "};\n").contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(dumpSema(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    if (\"x\") { return 0; }\n"
        "    return 1;\n"
        "  }\n"
        "};\n").contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(dumpSema(
        "module demo {\n"
        "  func f(val r: Ref<I32>) -> I32 {\n"
        "    if (r) { return 0; }\n"
        "    return 1;\n"
        "  }\n"
        "};\n").contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(dumpSema(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1 ? 2 : 3;\n"
        "    return n;\n"
        "  }\n"
        "};\n").contains("condition must be of type 'Bool'"));
    return 0;
}

EOKAS_TEST_CASE(elangEntryFunctionRejects) {
    auto expectReject = [](const char* src) -> bool {
        Parser p;
        AstNodeModule* ast = p.parse(src);
        if (ast == nullptr)
            return false;
        SemaProgram program;
        program.entryModulePath = ast->name;
        SemaAnalyzer analyzer(&program);
        SemaModule* module = analyzer.analyze(ast);
        if (module != nullptr && moduleHasEntry(module))
            return false;
        SemaModule* stored = program.getModule(ast->name);
        return stored != nullptr && (stored->diagnostics().hasErrors() || !moduleHasEntry(stored));
    };

    EOKAS_EXPECT(expectReject(
        "module app.main {\n"
        "  func main() -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(expectReject(
        "module app.main {\n"
        "  func main(var args: Array<String>) -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(expectReject(
        "module app.main {\n"
        "  func main(val xs: Array<String>) -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(expectReject(
        "module app.main {\n"
        "  func main(val args: Array<String>) -> void { }\n"
        "};\n"));
    EOKAS_EXPECT(expectReject(
        "module app.main {\n"
        "  func other(val args: Array<String>) -> I32 { return 0; }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(elangSemaSchemaSatisfies) {
    struct Run
    {
        Parser parser;
        SemaProgram program;
        SemaModule* stored = nullptr;

        bool load(const char* src)
        {
            parser.clear();
            AstNodeModule* ast = parser.parse(src);
            if (ast == nullptr)
            {
                printf("parse failed: %s\n", parser.error().cstr());
                stored = nullptr;
                return false;
            }
            SemaAnalyzer analyzer(&program);
            analyzer.analyze(ast);
            stored = program.getModule(ast->name);
            return stored != nullptr;
        }

        bool couldCast(const char* fromName, const char* toName) const
        {
            if (stored == nullptr || stored->getRoot() == nullptr)
                return false;
            SemaTypeSymbol* fromSym = stored->getRoot()->getType(fromName);
            SemaTypeSymbol* toSym = stored->getRoot()->getType(toName);
            if (fromSym == nullptr || toSym == nullptr)
                return false;
            return SemaTypeRegistry::couldCastTo(fromSym->type, toSym->type);
        }

        SemaType* typeOf(const char* name) const
        {
            if (stored == nullptr || stored->getRoot() == nullptr)
                return nullptr;
            SemaTypeSymbol* sym = stored->getRoot()->getType(name);
            return sym != nullptr ? sym->type : nullptr;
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

    const char* colonOk =
        "module demo {\n"
        "  schema S {\n"
        "    func ping() -> I32;\n"
        "  }\n"
        "  struct A : S {\n"
        "    func ping() -> I32 { return 0; }\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var x: S = A { };\n"
        "    return 0;\n"
        "  }\n"
        "};\n";

    {
        Run run;
        EOKAS_EXPECT(run.load(colonOk));
        EOKAS_EXPECT(run.stored->ok());
        EOKAS_EXPECT(run.couldCast("A", "S"));
        EOKAS_EXPECT(!run.couldCast("S", "A"));
        EOKAS_EXPECT(run.satisfies("A", "S"));
        EOKAS_EXPECT(!run.satisfies("S", "A"));
    }

    const char* duckOk =
        "module demo {\n"
        "  schema S {\n"
        "    func ping() -> I32;\n"
        "  }\n"
        "  struct A {\n"
        "    func ping() -> I32 { return 0; }\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var x: S = A { };\n"
        "    return 0;\n"
        "  }\n"
        "};\n";

    {
        Run run;
        EOKAS_EXPECT(run.load(duckOk));
        EOKAS_EXPECT(run.stored->ok());
        EOKAS_EXPECT(run.couldCast("A", "S"));
        EOKAS_EXPECT(run.satisfies("A", "S"));
    }

    const char* transitiveOk =
        "module demo {\n"
        "  schema Parent {\n"
        "    func ping() -> I32;\n"
        "  }\n"
        "  schema Child : Parent {\n"
        "    func extra() -> I32;\n"
        "  }\n"
        "  struct A : Child {\n"
        "    func ping() -> I32 { return 0; }\n"
        "    func extra() -> I32 { return 1; }\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var p: Parent = A { };\n"
        "    return 0;\n"
        "  }\n"
        "};\n";

    {
        Run run;
        EOKAS_EXPECT(run.load(transitiveOk));
        EOKAS_EXPECT(run.stored->ok());
        EOKAS_EXPECT(run.couldCast("A", "Parent"));
        EOKAS_EXPECT(run.couldCast("A", "Child"));
        EOKAS_EXPECT(run.satisfies("A", "Parent"));
        EOKAS_EXPECT(run.satisfies("A", "Child"));
        EOKAS_EXPECT(run.satisfies("Child", "Parent"));
        EOKAS_EXPECT(!run.satisfies("Parent", "Child"));
    }

    const char* missingMethod =
        "module demo {\n"
        "  schema S {\n"
        "    func ping() -> I32;\n"
        "  }\n"
        "  struct A : S {\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var x: S = A { };\n"
        "    return 0;\n"
        "  }\n"
        "};\n";

    {
        Run run;
        EOKAS_EXPECT(run.load(missingMethod));
        EOKAS_EXPECT(!run.stored->ok());
        EOKAS_EXPECT(run.stored->diagnostics().dump().contains("does not satisfy schema"));
        EOKAS_EXPECT(!run.couldCast("A", "S"));
        EOKAS_EXPECT(!run.satisfies("A", "S"));
    }

    const char* refined =
        "module demo {\n"
        "  schema S {\n"
        "    func add(val rhs: S) -> S;\n"
        "  }\n"
        "  struct A : S {\n"
        "    func add(val rhs: A) -> A { return A { }; }\n"
        "  }\n"
        "};\n";

    {
        Run run;
        EOKAS_EXPECT(run.load(refined));
        EOKAS_EXPECT(!run.stored->ok());
        String dump = run.stored->diagnostics().dump();
        EOKAS_EXPECT(dump.contains("does not satisfy schema"));
        EOKAS_EXPECT(dump.contains("refinement is forbidden") || dump.contains("signature is not identical"));
        EOKAS_EXPECT(!run.couldCast("A", "S"));
        EOKAS_EXPECT(!run.satisfies("A", "S"));
    }

    const char* schemaToStruct =
        "module demo {\n"
        "  schema S {\n"
        "    func ping() -> I32;\n"
        "  }\n"
        "  struct A : S {\n"
        "    func ping() -> I32 { return 0; }\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var s: S = A { };\n"
        "    var a: A = s;\n"
        "    return 0;\n"
        "  }\n"
        "};\n";

    {
        Run run;
        EOKAS_EXPECT(run.load(schemaToStruct));
        EOKAS_EXPECT(!run.stored->ok());
        EOKAS_EXPECT(run.stored->diagnostics().dump().contains("cannot initialize"));
        EOKAS_EXPECT(!run.couldCast("S", "A"));
        EOKAS_EXPECT(run.couldCast("A", "S"));
    }

    {
        Run run;
        EOKAS_EXPECT(run.load(
            "module demo {\n"
            "  schema S {\n"
            "    func ping() -> I32;\n"
            "  }\n"
            "  func f() -> I32 { return 0; }\n"
            "};\n"));
        EOKAS_EXPECT(run.stored->ok());
        EOKAS_EXPECT(run.satisfies("I32", "Add"));
        EOKAS_EXPECT(run.satisfies("I32", "Equals"));
        EOKAS_EXPECT(!run.couldCast("I32", "Add"));
        EOKAS_EXPECT(run.satisfies("Bool", "Predicate"));
        EOKAS_EXPECT(!run.satisfies("Bool", "Add"));
        EOKAS_EXPECT(run.satisfies("String", "Compare"));
        EOKAS_EXPECT(!run.satisfies("I32", "S"));

        SemaTypeHandle arrayI32(SemaTypeKind::ARRAY, "Array", run.program.registry().typeI32());
        auto* indexOp = static_cast<SemaTypeSchema*>(run.typeOf("IndexOp"));
        EOKAS_EXPECT(indexOp != nullptr);
        EOKAS_EXPECT(SemaSatisfaction::satisfies(&arrayI32, indexOp));
        EOKAS_EXPECT(!SemaTypeRegistry::couldCastTo(&arrayI32, indexOp));
    }

    return 0;
}
