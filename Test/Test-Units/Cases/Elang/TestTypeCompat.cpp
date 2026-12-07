#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 类型相容 — 相同、整数/浮点位宽升格、struct→schema、禁止反向。
EOKAS_TEST_CASE(specTypeCompatSameAndWiden) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var a: I16 = 1;\n"
        "    var b: I32 = a;\n"
        "    var c: I64 = b;\n"
        "    var u: U16 = 1;\n"
        "    var v: U32 = u;\n"
        "    var x: F32 = 1.0f;\n"
        "    var y: F64 = x;\n"
        "    return b;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1.0;\n"
        "    return n;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var x: F32 = 1;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: 类型相容 / struct → schema；schema 不得赋给 struct。
EOKAS_TEST_CASE(specTypeCompatStructSchema) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  schema Number { func add(val rhs: Number) -> Number; }\n"
        "  struct Vec2 : Number {\n"
        "    var x: I32 = 0;\n"
        "    var y: I32 = 0;\n"
        "    func add(val rhs: Number) -> Number { return Vec2 { }; }\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var boxed: Number = Vec2 { x = 1, y = 0 };\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  schema Number { func add(val rhs: Number) -> Number; }\n"
        "  struct Vec2 : Number {\n"
        "    var x: I32 = 0;\n"
        "    func add(val rhs: Number) -> Number { return Vec2 { }; }\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var s: Number = Vec2 { };\n"
        "    var v: Vec2 = s;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}
