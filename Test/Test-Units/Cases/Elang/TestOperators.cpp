#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 运算符 — 算术、关系、逻辑、位运算、移位 |< |>、条件 ?:、分组。
EOKAS_TEST_CASE(specOperatorsArithmeticLogic) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var a: I32 = 1 + 2 * 3;\n"
        "    var b: I32 = (1 + 2) * 3;\n"
        "    var c: I32 = 10 % 3;\n"
        "    var d: I32 = -a;\n"
        "    var ok: Bool = a > 0 && b != c || !false;\n"
        "    var n: I32 = ok ? 1 : 0;\n"
        "    return n + d;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var x: U32 = 1;\n"
        "    var y: U32 = x |< 2;\n"
        "    var z: U32 = x |> 1;\n"
        "    var w: U32 = x & 1 | x ^ 1;\n"
        "    var f: U32 = ~x;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1 && 2;\n"
        "    return n;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1 ? 2 : 3;\n"
        "    return n;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaErrorContains(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1 ? 2 : 3;\n"
        "    return n;\n"
        "  }\n"
        "};\n",
        "condition must be of type 'Bool'"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var ok: Bool = false < true;\n"
        "    var same: Bool = \"a\" < \"aa\";\n"
        "    var utf: Bool = '¿' < 'À';\n"
        "    return (ok && same && utf) ? 1 : 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: 运算符 / 成员访问 — struct 字段、enum 常量；[] 已移除。
EOKAS_TEST_CASE(specOperatorsMemberIndex) {
    EOKAS_EXPECT(WithKernel().compileDemo(
        "module demo {\n"
        "  import eokas.kernel;\n"
        "  struct Point { var x: I32 = 0; var y: I32 = 0; }\n"
        "  enum Tag { One, Two }\n"
        "  func f() -> I32 {\n"
        "    var point = Point { x = 1, y = 2 };\n"
        "    var p = point.x;\n"
        "    point.x = 3;\n"
        "    var tag: Tag = Tag.Two;\n"
        "    val arr = make I32[1] { };\n"
        "    arr.at(0.toU64()).set(1);\n"
        "    var item: I32 = arr.at(0.toU64()).get();\n"
        "    arr.at(0.toU64()).set(item + p);\n"
        "    drop arr;\n"
        "    return item;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f(val h: Ref<I32>) -> I32 { return h[0]; }\n"
        "};\n"));
    return 0;
}

// Spec: 运算符优先级 — 移位高于加减（与 C 有意不同）：1 + 2 |< 3 ≡ 1 + (2 |< 3)。
EOKAS_TEST_CASE(specOperatorsShiftPrecedence) {
    EOKAS_EXPECT(parseOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1 + 2 |< 3;\n"
        "    return n;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1 + 2 |< 3;\n"
        "    return n;\n"
        "  }\n"
        "};\n"));
    return 0;
}
