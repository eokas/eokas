#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 内置数据类型 — 标量类型名可作注解。
EOKAS_TEST_CASE(specBuiltinScalars) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func run() -> I32 {\n"
        "    var a: I8 = 0;\n"
        "    var b: I16 = 0;\n"
        "    var c: I32 = 0;\n"
        "    var d: I64 = 0;\n"
        "    var e: U8 = 0;\n"
        "    var u16v: U16 = 0;\n"
        "    var g: U32 = 0;\n"
        "    var h: U64 = 0;\n"
        "    var x: F32 = 0.0f;\n"
        "    var y: F64 = 0.0;\n"
        "    var ok: Bool = true;\n"
        "    var ch: Char = 'A';\n"
        "    var s: String = \"\";\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(parseFail(
        "module demo { func f() -> I32 { var x: void = 0; return 0; } };"));
    EOKAS_EXPECT(parseFail(
        "module demo { class S { var f: void; }; func f() -> I32 { return 0; } };"));
    EOKAS_EXPECT(parseFail(
        "module demo { func f(val x: void) -> I32 { return 0; } };"));
    EOKAS_EXPECT(parseFail(
        "module demo { func f() -> I32 { val r = make void[0] { }; return 0; } };"));
    EOKAS_EXPECT(semaFail(
        "module demo { func f() -> I32 { var s: string = \"x\"; return 0; } };"));
    return 0;
}

// Spec: Array<T> removed — sequences use Ref<T> with make … / drop ….
EOKAS_TEST_CASE(specBuiltinArrayRemoved) {
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func id(val xs: Array<String>) -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaErrorContains(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var xs = Array<I32>{1, 2};\n"
        "    return 0;\n"
        "  }\n"
        "};\n",
        "Array"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    val xs = make I32[2] { };\n"
        "  return xs[0];\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(parseFail(
        "module demo { func f() -> I32 { var xs = [1, 2]; return 0; } };"));
    EOKAS_EXPECT(semaErrorContains(
        "module demo { func f(val x: Slot<I32>) -> I32 { return 0; } };",
        "unknown type 'Slot'; use Ref<T>."));
    {
        WithKernel run;
        EOKAS_EXPECT(run.loadKernel());
        run.program.entryModulePath = "app.main";
        Parser p;
        AstNodeModule* ast = p.parse(
            "module app.main {\n"
            "  func main(val args: Ref<String>) -> I32 {\n"
            "    drop args;\n"
            "    return 0;\n"
            "  }\n"
            "};\n");
        EOKAS_EXPECT(ast != nullptr);
        SemaAnalyzer ad(&run.program);
        ad.analyze(ast);
        SemaModule* stored = run.program.getModule("app.main");
        EOKAS_EXPECT(stored != nullptr);
        EOKAS_EXPECT(stored->diagnostics().hasErrors());
        EOKAS_EXPECT(stored->diagnostics().dump().contains(
            "must not drop entry function parameter 'args'"));
    }
    return 0;
}

// Spec: Heap<T> removed — Ref<T> is the builtin reference / make region.
EOKAS_TEST_CASE(specBuiltinHeap) {
    EOKAS_EXPECT(semaErrorContains(
        "module demo {\n"
        "  func f(val x: Heap<I32>) -> I32 { return 0; }\n"
        "};\n",
        "unknown type 'Heap'"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 { var h = Heap<I32>{1, 2}; return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f(val h: Heap<I32>) -> I32 { return h[0]; }\n"
        "};\n"));
    EOKAS_EXPECT(WithKernel().compileDemo(
        "module demo {\n"
        "  func f() -> U64 { return make I64[1] { }.count(); }\n"
        "};\n"));
    EOKAS_EXPECT(WithKernel().compileDemo(
        "module demo {\n"
        "  func f() -> I32 { return make I64[1] { }.count().toI32(); }\n"
        "};\n"));
    EOKAS_EXPECT(WithKernel().compileDemo(
        "module demo {\n"
        "  func f() -> U64 { return make I64 { }.count(); }\n"
        "};\n"));
    EOKAS_EXPECT(WithKernel().compileDemo(
        "module demo {\n"
        "  func f() -> I64 { return make I64 { 42 }.get(); }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 { val x = make I32 { 1, 2 }; return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaErrorContains(
        "module demo {\n"
        "  func f() -> I32 { val x = make I32 { 1, 2 }; return 0; }\n"
        "};\n",
        "more elements than the region length"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 { val x = make I32[-1] { }; return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaErrorContains(
        "module demo {\n"
        "  func f() -> I32 { val x = make I32[-1] { }; return 0; }\n"
        "};\n",
        "must not be negative"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 { val x = make I32[1] { \"x\" }; return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaErrorContains(
        "module demo {\n"
        "  func f() -> I32 { val x = make I32[1] { \"x\" }; return 0; }\n"
        "};\n",
        "init-list element is not compatible"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 { val x = make I32[1] { 1, 2 }; return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaErrorContains(
        "module demo {\n"
        "  func f() -> I32 { val x = make I32[1] { 1, 2 }; return 0; }\n"
        "};\n",
        "more elements than the region length"));
    return 0;
}

// Spec: 内置引用 Ref<T> — 显式类型；无 []；不作为 if 条件。
EOKAS_TEST_CASE(specBuiltinRef) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> void { return; }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f(val x: Ref<I32>) -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var r: Ref<I32>;\n"
        "    var ok: Bool = r.valid();\n"
        "    if (ok) { return 1; }\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f(val r: Ref<I32>) -> I32 {\n"
        "    var ok: Bool = r.valid();\n"
        "    if (ok) {\n"
        "      var x: I32 = r.get();\n"
        "      r.set(x + 1);\n"
        "    }\n"
        "    r.reset();\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaErrorContains(
        "module demo {\n"
        "  func f(val r: Ref<I32>) -> I32 {\n"
        "    if (r) { return 0; }\n"
        "    return 1;\n"
        "  }\n"
        "};\n",
        "condition must be of type 'Bool'"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var r: Ref<I32>;\n"
        "    var ok: Bool = r.valid();\n"
        "    if (ok) { return 1; }\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f(val r: Ref<void>) -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    val x = 0;\n"
        "    val ref: Ref<I32> = x;\n"
        "    return ref.get();\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: 内置字符串 String — concat/count；禁止 + 拼接、小写 string、switch(true)。
EOKAS_TEST_CASE(specBuiltinString) {
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var s: string = \"x\";\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    switch (true) { default: return 0; }\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f(val s: String) -> I32 {\n"
        "    switch (s) { case 1: return 0; default: return 1; }\n"
        "  }\n"
        "};\n"));

    Parser p;
    AstNodeModule* ast = p.parse(
        "module demo {\n"
        "  func f(val s: String) -> U64 {\n"
        "    var t = s.concat(\"x\");\n"
        "    var n = t.count();\n"
        "    var z = \"a\\x00b\";\n"
        "    switch (s) {\n"
        "      case \"a\": return 1;\n"
        "      case \"b\": return 2;\n"
        "      default: return n;\n"
        "    }\n"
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
    EOKAS_EXPECT(source.contains("_eokas_sw"));
    EOKAS_EXPECT(source.contains("else if"));
    EOKAS_EXPECT(source.contains(".size()"));
    EOKAS_EXPECT(source.contains("std::string(\"ab\", 2)") || source.contains("\\x00"));
    EOKAS_EXPECT(source.contains("std::string(\""));
    EOKAS_EXPECT(source.contains("eokas_string_at"));
    EOKAS_EXPECT(source.contains("throw std::out_of_range"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> U64 {\n"
        "    var s: String = \"abc\";\n"
        "    var c: Char = s.at(0);\n"
        "    var t = s.concat('!'.toString());\n"
        "    val z: U64 = 0;\n"
        "    return c == 'a' ? t.count() : z;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var s: String = \"abc\";\n"
        "    var i: I32 = 0;\n"
        "    var c = s.at(i);\n"
        "    return c == 97 ? 1 : 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}
