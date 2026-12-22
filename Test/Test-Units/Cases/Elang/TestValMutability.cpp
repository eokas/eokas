#include "ElangTestUtil.h"

using namespace eokas::elang_test;

// Spec: var / val binding and struct field writes after construction.
EOKAS_TEST_CASE(specValMutability) {
    EOKAS_EXPECT(semaFail(
        "module demo { func f() -> void { val x: I32 = 0; x = 1; } };"));
    EOKAS_EXPECT(semaOk(
        "module demo { func f() -> void { var n: I32 = 1; val x: I32 = n; } };"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  struct S { val a: I32 = 0; var b: I32 = 0; }\n"
        "  func f() -> void { var s = S { }; s.a = 1; }\n"
        "};"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  struct S { val a: I32 = 0; var b: I32 = 0; }\n"
        "  func f() -> void { var s = S { }; s.b = 1; }\n"
        "};"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  struct S { var b: I32 = 0; }\n"
        "  func f() -> void { val s = S { }; s.b = 1; }\n"
        "};"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 { val lo: Char = '0'; var hi: Char = '9'; var five: Char = '5';"
        " return five.isInRange(lo, hi) ? 1 : 0; }\n"
        "};"));
    return 0;
}