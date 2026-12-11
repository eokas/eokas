#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 模块 — 顶层必须在 module 块内；点分模块名；禁止嵌套 module。
EOKAS_TEST_CASE(specModuleDecl) {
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

    EOKAS_EXPECT(parseOk("module app.utils { func helper() -> I32 { return 0; } };"));
    EOKAS_EXPECT(parseOk("module app { };"));
    EOKAS_EXPECT(parseOk("module eokas.io.files { };"));
    EOKAS_EXPECT(parseFail("module \"app.main\" { };"));
    EOKAS_EXPECT(parseFail("module app/main { };"));
    EOKAS_EXPECT(parseFail("module app..main { };"));
    EOKAS_EXPECT(parseFail("module .app { };"));
    EOKAS_EXPECT(parseFail("module 123 { };"));
    EOKAS_EXPECT(parseFail("func helper() -> I32 { return 0; }"));
    EOKAS_EXPECT(parseFail("module demo { module inner { } };"));
    EOKAS_EXPECT(parseError("module demo { module inner { } };").contains("nested module"));
    return 0;
}

// Spec: 模块 / import、export — 默认导入无前缀；再导出未知模块为错误；导入符号冲突。
EOKAS_TEST_CASE(specModuleImportExport) {
    EOKAS_EXPECT(parseOk(
        "module demo {\n"
        "  export func connect() -> I32 { return 0; }\n"
        "  export proc Callback(val x: I32) -> I32;\n"
        "  export struct Packet { var len: I32 = 0; }\n"
        "  export enum Status { Ok, Err }\n"
        "  export val Version: I32 = 1;\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  export missing.mod;\n"
        "};\n"));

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

    {
        SemaProgram program;
        Parser pA;
        AstNodeModule* a = pA.parse(
            "module lib.io {\n"
            "  export func print() -> I32 { return 0; }\n"
            "};\n");
        EOKAS_EXPECT(a != nullptr);
        SemaAnalyzer analyzeA(&program);
        EOKAS_EXPECT(analyzeA.analyze(a) != nullptr);

        Parser pApp;
        AstNodeModule* app = pApp.parse(
            "module app {\n"
            "  import lib.io;\n"
            "  func f() -> I32 { return print(); }\n"
            "};\n");
        EOKAS_EXPECT(app != nullptr);
        SemaAnalyzer analyzeApp(&program);
        SemaModule* appMod = analyzeApp.analyze(app);
        EOKAS_EXPECT(appMod != nullptr);
        EOKAS_EXPECT(appMod->ok());
    }
    return 0;
}
