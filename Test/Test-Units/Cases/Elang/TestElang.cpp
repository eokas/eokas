#include "Unit.h"
#include "Elang/src/app/Parser.h"
#include "Elang/src/app/Scanner.h"
#include "Elang/src/cpp/CppBackend.h"
#include "Elang/src/sema/SemaAnalyzer.h"
#include "Elang/src/pkg/Package.h"
#include "Elang/src/pkg/CHeaderBinder.h"

using namespace eokas;

EOKAS_TEST_CASE(elang) {
    scanner_t scanner;
    scanner.ready("module demo { }");
    scanner.next_token();
    EOKAS_EXPECT(scanner.token().type == token_t::MODULE);
    scanner.next_token();
    EOKAS_EXPECT(scanner.token().type == token_t::ID);
    EOKAS_EXPECT(scanner.token().value == "demo");
    scanner.next_token();
    EOKAS_EXPECT(scanner.token().type == token_t::LCB);

    parser_t parser;
    ast_node_module_t* ast = parser.parse("module demo { };");
    EOKAS_EXPECT(ast != nullptr);
    EOKAS_EXPECT(ast->name == "demo");
    EOKAS_EXPECT(parser.error().isEmpty());

    sema_program_t program;
    sema_analyzer_t analyzer(&program);
    sema_module_t* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->get_name() == "demo");

    cpp_backend_t backend;
    String source = backend.generate(module);
    EOKAS_EXPECT(backend.error().isEmpty());
    EOKAS_EXPECT(source.contains("demo"));
    return 0;
}

EOKAS_TEST_CASE(elang_scanner_keywords) {
    scanner_t s;
    s.ready("proc void");
    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::PROC);
    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::VOID);
    return 0;
}

EOKAS_TEST_CASE(elang_scanner_lex_errors) {
    scanner_t s;
    s.ready("# $ 'x' 0x 1d /* unclosed");

    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::UNKNOWN);
    EOKAS_EXPECT(s.token().value == "#");

    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::UNKNOWN);
    EOKAS_EXPECT(s.token().value == "$");

    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::UNKNOWN);
    EOKAS_EXPECT(s.token().value == "'");

    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::ID);
    EOKAS_EXPECT(s.token().value == "x");

    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::UNKNOWN);
    EOKAS_EXPECT(s.token().value == "'");

    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::UNKNOWN);
    EOKAS_EXPECT(s.token().value == "0x");

    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::INT_D);
    EOKAS_EXPECT(s.token().value == "1");

    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::ID);
    EOKAS_EXPECT(s.token().value == "d");

    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::UNKNOWN);

    s.next_token();
    EOKAS_EXPECT(s.token().type == token_t::EOS);
    return 0;
}

EOKAS_TEST_CASE(elang_parser_proc_array_compare) {
    parser_t p;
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
    EOKAS_EXPECT(ast->items[0]->category == ast_category_t::PROC_DEF);
    return 0;
}

EOKAS_TEST_CASE(elang_parser_rejects) {
    parser_t p;
    EOKAS_EXPECT(p.parse("module demo { func f() -> I32 { struct X { } return 0; } };") == nullptr);
    p.clear();
    EOKAS_EXPECT(p.parse("module demo { func f() -> I32 { var x: void = 0; return 0; } };") == nullptr);
    p.clear();
    EOKAS_EXPECT(p.parse("module demo { func g() -> I32; };") == nullptr);
    p.clear();
    EOKAS_EXPECT(p.parse("module demo { schema S { var x: I32; } };") == nullptr);
    return 0;
}

EOKAS_TEST_CASE(elang_package_manifest) {
    const char* json =
        "{"
        "  \"package\": { \"name\": \"run-pkg\", \"version\": \"0.1.0\", \"lang\": \"Eokas@01\" },"
        "  \"modules\": [\"app.main\"],"
        "  \"bins\": [{ \"name\": \"run-pkg\", \"path\": \"Source/main.eokas\", \"module\": \"app.main\" }]"
        "}";
    package_manifest_t pkg;
    EOKAS_EXPECT(package_manifest_t::load_json(json, pkg));
    EOKAS_EXPECT(pkg.name == "run-pkg");
    EOKAS_EXPECT(pkg.lang == "Eokas@01");
    EOKAS_EXPECT(pkg.modules.size() == 1);
    EOKAS_EXPECT(pkg.modules[0] == "app.main");
    EOKAS_EXPECT(pkg.bins.size() == 1);
    EOKAS_EXPECT(pkg.bins[0].module == "app.main");

    String error;
    const package_bin_t* bin = pkg.select_bin("", error);
    EOKAS_EXPECT(bin != nullptr);
    EOKAS_EXPECT(bin->name == "run-pkg");

    package_manifest_t missingModule;
    EOKAS_EXPECT(!package_manifest_t::load_json(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\",\"lang\":\"Eokas@01\"},"
        "\"modules\":[\"app.main\"],\"bins\":[{\"name\":\"x\",\"module\":\"app.other\"}]}",
        missingModule));
    EOKAS_EXPECT(!missingModule.error.isEmpty());

    package_manifest_t missingBins;
    EOKAS_EXPECT(package_manifest_t::load_json(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\",\"lang\":\"Eokas@01\"},\"modules\":[\"app.main\"]}",
        missingBins));
    String noBinError;
    EOKAS_EXPECT(missingBins.select_bin("", noBinError) == nullptr);
    EOKAS_EXPECT(noBinError.contains("no bins"));

    package_manifest_t badLang;
    EOKAS_EXPECT(!package_manifest_t::load_json(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\",\"lang\":\"eokas@01\"},\"modules\":[\"app.main\"]}",
        badLang));
    EOKAS_EXPECT(badLang.error.contains("Eokas@01"));

    package_manifest_t cPkg;
    EOKAS_EXPECT(package_manifest_t::load_json(
        "{"
        "  \"package\": { \"name\": \"c\", \"version\": \"0.1.0\", \"lang\": \"C@11\" },"
        "  \"modules\": [\"stdio\", \"stdlib\"],"
        "  \"cModules\": { \"stdio\": \"Source/stdio.h\", \"stdlib\": \"Source/stdlib.h\" }"
        "}",
        cPkg));
    EOKAS_EXPECT(cPkg.is_c11());
    EOKAS_EXPECT(cPkg.cModules.size() == 2);

    package_manifest_t cMismatch;
    EOKAS_EXPECT(!package_manifest_t::load_json(
        "{"
        "  \"package\": { \"name\": \"c\", \"version\": \"0.1.0\", \"lang\": \"C@11\" },"
        "  \"modules\": [\"stdio\"],"
        "  \"cModules\": { \"stdio\": \"Source/stdio.h\", \"stdlib\": \"Source/stdlib.h\" }"
        "}",
        cMismatch));

    package_manifest_t eokasWithCModules;
    EOKAS_EXPECT(!package_manifest_t::load_json(
        "{"
        "  \"package\": { \"name\": \"x\", \"version\": \"0.1.0\", \"lang\": \"Eokas@01\" },"
        "  \"modules\": [\"app.main\"],"
        "  \"cModules\": { \"stdio\": \"Source/stdio.h\" }"
        "}",
        eokasWithCModules));
    return 0;
}

EOKAS_TEST_CASE(elang_c_header_binder) {
    sema_program_t program;
    c_header_binder_t binder;
    String error;
    const char* header =
        "#pragma once\n"
        "#include <stdint.h>\n"
        "int32_t printf(const char* format, ...);\n"
        "int32_t system(const char* command);\n";
    EOKAS_EXPECT(binder.bind_source(&program, "stdio", header, error));
    EOKAS_EXPECT(error.isEmpty());

    sema_module_t* module = program.get_module("stdio");
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->isC);
    EOKAS_EXPECT(module->exportedValues.find("printf") != module->exportedValues.end());
    EOKAS_EXPECT(module->exportedValues.find("system") != module->exportedValues.end());

    sema_value_symbol_t* printfSym = module->exportedValues["printf"];
    EOKAS_EXPECT(printfSym != nullptr);
    EOKAS_EXPECT(printfSym->externC);
    EOKAS_EXPECT(printfSym->type != nullptr);
    EOKAS_EXPECT(printfSym->type->is_func());
    auto* ft = static_cast<sema_type_func_t*>(printfSym->type);
    EOKAS_EXPECT(ft->varg);
    EOKAS_EXPECT(ft->params.size() == 1);
    EOKAS_EXPECT(ft->params[0] != nullptr && ft->params[0]->is_string());
    EOKAS_EXPECT(ft->ret != nullptr && ft->ret->is_integer());

    sema_program_t bad;
    String badError;
    EOKAS_EXPECT(!binder.bind_source(&bad, "stdio", "int printf(const char* format);\n", badError));
    EOKAS_EXPECT(badError.contains("unfixed-width"));
    return 0;
}

EOKAS_TEST_CASE(elang_c_call_codegen) {
    sema_program_t program;
    c_header_binder_t binder;
    String error;
    EOKAS_EXPECT(binder.bind_source(
        &program,
        "stdio",
        "int32_t printf(const char* format, ...);\n",
        error));

    parser_t p;
    ast_node_module_t* ast = p.parse(
        "module app.main {\n"
        "  import stdio;\n"
        "  func main(val args: Array<String>) -> I32 {\n"
        "    printf(\"Hello\\n\");\n"
        "    return 0;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(ast != nullptr);

    program.entryModulePath = "app.main";
    sema_analyzer_t analyzer(&program);
    sema_module_t* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->ok());

    cpp_backend_t backend;
    String source = backend.generate_program({ program.get_module("stdio"), module });
    EOKAS_EXPECT(backend.error().isEmpty());
    EOKAS_EXPECT(source.contains("extern \"C\""));
    EOKAS_EXPECT(source.contains("printf("));
    EOKAS_EXPECT(source.contains(".c_str()"));
    EOKAS_EXPECT(!source.contains("std::int32_t printf(") || source.contains("extern \"C\""));
    return 0;
}

EOKAS_TEST_CASE(elang_array_and_spec_types) {
    parser_t p;
    ast_node_module_t* ast = p.parse(
        "module demo {\n"
        "  func id(val xs: Array<String>) -> I32 {\n"
        "    return 0;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(ast != nullptr);
    EOKAS_EXPECT(p.error().isEmpty());

    sema_program_t program;
    sema_analyzer_t analyzer(&program);
    sema_module_t* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->ok());
    return 0;
}

static bool module_has_entry(sema_module_t* module) {
    if (module == nullptr)
        return false;
    for (sema_decl_t* decl : module->toplevels()) {
        if (decl != nullptr &&
            decl->kind == sema_decl_kind_t::FUNC &&
            decl->func != nullptr &&
            decl->func->isMain)
            return true;
    }
    return false;
}

EOKAS_TEST_CASE(elang_entry_function) {
    const char* okSrc =
        "module app.main {\n"
        "  func main(val args: Array<String>) -> I32 {\n"
        "    return 0;\n"
        "  }\n"
        "};\n";

    parser_t p;
    ast_node_module_t* ast = p.parse(okSrc);
    EOKAS_EXPECT(ast != nullptr);

    sema_program_t program;
    program.entryModulePath = "app.main";
    sema_analyzer_t analyzer(&program);
    sema_module_t* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module_has_entry(module));

    cpp_backend_t backend;
    String source = backend.generate(module);
    EOKAS_EXPECT(backend.error().isEmpty());
    EOKAS_EXPECT(source.contains("eokas_entry"));
    EOKAS_EXPECT(source.contains("for (int i = 1; i < argc; ++i)"));
    EOKAS_EXPECT(!source.contains("int main(int argc, char** argv) {\n    return 0;"));
    return 0;
}

EOKAS_TEST_CASE(elang_entry_function_rejects) {
    auto expect_reject = [](const char* src) -> bool {
        parser_t p;
        ast_node_module_t* ast = p.parse(src);
        if (ast == nullptr)
            return false;
        sema_program_t program;
        program.entryModulePath = ast->name;
        sema_analyzer_t analyzer(&program);
        sema_module_t* module = analyzer.analyze(ast);
        if (module != nullptr && module_has_entry(module))
            return false;
        sema_module_t* stored = program.get_module(ast->name);
        return stored != nullptr && (stored->diagnostics().has_errors() || !module_has_entry(stored));
    };

    EOKAS_EXPECT(expect_reject(
        "module app.main {\n"
        "  func main() -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(expect_reject(
        "module app.main {\n"
        "  func main(var args: Array<String>) -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(expect_reject(
        "module app.main {\n"
        "  func main(val xs: Array<String>) -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(expect_reject(
        "module app.main {\n"
        "  func main(val args: Array<String>) -> void { }\n"
        "};\n"));
    EOKAS_EXPECT(expect_reject(
        "module app.main {\n"
        "  func other(val args: Array<String>) -> I32 { return 0; }\n"
        "};\n"));
    return 0;
}
