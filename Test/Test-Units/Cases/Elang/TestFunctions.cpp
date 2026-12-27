#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 函数 — 顶层定义必须含函数体；无体 func 仅允许出现在 schema 内。
EOKAS_TEST_CASE(specFunctionsTopLevel) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func twice(val x: I32) -> I32 { return x + x; }\n"
        "  func f() -> I32 { return twice(2); }\n"
        "};\n"));
    EOKAS_EXPECT(parseFail("module demo { func g() -> I32; };"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  schema S { func ping() -> I32; }\n"
        "  func f() -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func add(val x: I32) -> I32 { return x; }\n"
        "  func add(val x: I32, val y: I32) -> I32 { return x + y; }\n"
        "};\n"));
    return 0;
}

// Spec: 函数 / 形参 val 与 var。
EOKAS_TEST_CASE(specFunctionsParams) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func bump(var y: I32) -> void { y = y + 1; }\n"
        "  func take(val x: I32) -> I32 { return x; }\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1;\n"
        "    bump(n);\n"
        "    return take(n);\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func take(val x: I32) -> I32 { x = 1; return x; }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  import eokas.kernel;\n"
        "  func writeBack(val x: Ref<I32>) -> void { x.set(2); }\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1;\n"
        "    val r: Ref<I32> = n;\n"
        "    writeBack(r);\n"
        "    return n;\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: 函数 / 函数值、self、return。
EOKAS_TEST_CASE(specFunctionsValueSelfReturn) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  proc FuncType(val x: I32) -> Bool;\n"
        "  func f() -> I32 {\n"
        "    val myFunc: FuncType = func(val x: I32) -> Bool { return true; };\n"
        "    var ok: Bool = myFunc(1);\n"
        "    return ok ? 1 : 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func foo(val x: I32) -> I32 {\n"
        "    if (x <= 2) { return 1; }\n"
        "    return foo(x - 1) + foo(x - 2);\n"
        "  }\n"
        "  func f() -> I32 { return foo(3); }\n"
        "};\n"));
    EOKAS_EXPECT(parseOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    val foo = func(val x: I32) -> I32 { return self(x); };\n"
        "    return foo(1);\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func none() -> void { return; }\n"
        "  func f() -> I32 { none(); return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 { return; }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func none() -> void { return 1; }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func isValid<T>(val x: T) -> Bool { return true; }\n"
        "  func f() -> I32 {\n"
        "    var ok: Bool = isValid<I32>(1);\n"
        "    return ok ? 1 : 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}
