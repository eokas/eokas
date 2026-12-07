#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 变量定义 — var 可再赋值；val 不可；省略类型由初始化式推断。
EOKAS_TEST_CASE(specVariablesBind) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var x: U32 = 0;\n"
        "    val y: U32 = 0;\n"
        "    var b = false;\n"
        "    var s = \"This is a string\";\n"
        "    x = 5;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    val y: I32 = 0;\n"
        "    y = 1;\n"
        "    return y;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(parseFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  schema S { func ping() -> I32; }\n"
        "  func f() -> I32 {\n"
        "    var x: S;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: 赋值语句 — 右侧须与目标相容。
EOKAS_TEST_CASE(specVariablesAssign) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var x: I32 = 0;\n"
        "    x = 5;\n"
        "    return x;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var x: I32 = 0;\n"
        "    x = \"no\";\n"
        "    return x;\n"
        "  }\n"
        "};\n"));
    return 0;
}
