#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 逻辑结构 / 作用域 — 内层遮蔽外层。
EOKAS_TEST_CASE(specControlScope) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var x = 0;\n"
        "    {\n"
        "      var x = 10;\n"
        "      {\n"
        "        var x = 20;\n"
        "      }\n"
        "    }\n"
        "    return x;\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: 逻辑结构 / 分支与循环 — if/while/for 条件须为 Bool；switch 判别式限制。
EOKAS_TEST_CASE(specControlCondMustBeBool) {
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

    String ifInt = semaDump(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1;\n"
        "    if (n) { return 0; }\n"
        "    return 1;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(ifInt.contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(ifInt.contains("(if)"));

    String whileInt = semaDump(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    while (1) { break; }\n"
        "    return 0;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(whileInt.contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(whileInt.contains("(while)"));

    String forInt = semaDump(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    for (var i: I32 = 0; i; i = i + 1) { break; }\n"
        "    return 0;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(forInt.contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(forInt.contains("(for)"));

    EOKAS_EXPECT(semaDump(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var x: F32 = 1.0f;\n"
        "    if (x) { return 0; }\n"
        "    return 1;\n"
        "  }\n"
        "};\n").contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(semaDump(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    if (\"x\") { return 0; }\n"
        "    return 1;\n"
        "  }\n"
        "};\n").contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(semaDump(
        "module demo {\n"
        "  func f(val r: Ref<I32>) -> I32 {\n"
        "    if (r) { return 0; }\n"
        "    return 1;\n"
        "  }\n"
        "};\n").contains("condition must be of type 'Bool'"));
    EOKAS_EXPECT(semaDump(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = 1 ? 2 : 3;\n"
        "    return n;\n"
        "  }\n"
        "};\n").contains("condition must be of type 'Bool'"));
    return 0;
}

// Spec: 逻辑结构 / switch、break、continue。
EOKAS_TEST_CASE(specControlSwitchJump) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f(val n: I32) -> I32 {\n"
        "    switch (n) {\n"
        "      case 1: return 1;\n"
        "      default: break;\n"
        "    }\n"
        "    var i: I32 = 0;\n"
        "    while (i < 10) {\n"
        "      i = i + 1;\n"
        "      if (i == 3) { continue; }\n"
        "      if (i == 5) { break; }\n"
        "    }\n"
        "    for (var k: I32 = 0; k < 10; k = k + 1) {\n"
        "      if (k == 1) { continue; }\n"
        "      if (k == 2) { break; }\n"
        "    }\n"
        "    return i;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    break;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    continue;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    switch (true) { default: return 0; }\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f(val c: Char) -> I32 {\n"
        "    switch (c) {\n"
        "      case 'A': return 1;\n"
        "      case '\\n': return 2;\n"
        "      default: return 0;\n"
        "    }\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f(val c: Char) -> I32 {\n"
        "    switch (c) { case 65: return 1; default: return 0; }\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: switch — multiple case labels must fall through to a shared body (C/Go style).
EOKAS_TEST_CASE(specControlSwitchEnumFallthrough) {
    const char* src =
        "module demo {\n"
        "  enum E { A, B, C }\n"
        "  func size(val e: E) -> I32 {\n"
        "    switch (e) {\n"
        "      case E.A:\n"
        "      case E.B: return 1;\n"
        "      case E.C: return 2;\n"
        "      default: return 0;\n"
        "    }\n"
        "  }\n"
        "};\n";
    EOKAS_EXPECT(semaOk(src));
    String cpp = codegen(src);
    EOKAS_EXPECT(!cpp.isEmpty());
    EOKAS_EXPECT(cpp.contains("case E::A:"));
    EOKAS_EXPECT(!cpp.contains("case E::A: {"));
    return 0;
}

EOKAS_TEST_CASE(specForStepRejectsDropStmt) {
    EOKAS_EXPECT(parseFail(
        "module demo { func f() -> I32 {\n"
        "  for (val i: I32 = 0; i < 1; drop i) { }\n"
        "  return 0;\n"
        "} };"));
    return 0;
}
