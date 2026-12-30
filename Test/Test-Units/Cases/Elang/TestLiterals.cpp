#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 字面量 / 整数字面量 — 十进制、十六进制、二进制；默认类型 I32。
EOKAS_TEST_CASE(specLiteralsInt) {
    {
        Tokens t("0 99 0xFF 0Xff 0b10010011 0B1");
        t.next();
        EOKAS_EXPECT(t.type() == Token::INT_D && t.value() == "0");
        t.next();
        EOKAS_EXPECT(t.type() == Token::INT_D && t.value() == "99");
        t.next();
        EOKAS_EXPECT(t.type() == Token::INT_X && t.value() == "0xFF");
        t.next();
        EOKAS_EXPECT(t.type() == Token::INT_X && t.value() == "0Xff");
        t.next();
        EOKAS_EXPECT(t.type() == Token::INT_B && t.value() == "0b10010011");
        t.next();
        EOKAS_EXPECT(t.type() == Token::INT_B && t.value() == "0B1");
        t.next();
        EOKAS_EXPECT(t.type() == Token::EOS);
    }
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var a = 0;\n"
        "    var b = 99;\n"
        "    var c = 0xFF;\n"
        "    var d = 0b10010011;\n"
        "    var e: I32 = -100;\n"
        "    return a + b + c + d + e;\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: 字面量 / 浮点字面量 — 无后缀 F64，f/F 后缀 F32；科学计数法。
EOKAS_TEST_CASE(specLiteralsFloat) {
    {
        Tokens t("3.14 3.14f 3.14F 1e3 1.5e-2f 2E+6");
        t.next();
        EOKAS_EXPECT(t.type() == Token::FLOAT && t.value() == "3.14");
        t.next();
        EOKAS_EXPECT(t.type() == Token::FLOAT && t.value() == "3.14f");
        t.next();
        EOKAS_EXPECT(t.type() == Token::FLOAT && t.value() == "3.14F");
        t.next();
        EOKAS_EXPECT(t.type() == Token::FLOAT && t.value() == "1e3");
        t.next();
        EOKAS_EXPECT(t.type() == Token::FLOAT && t.value() == "1.5e-2f");
        t.next();
        EOKAS_EXPECT(t.type() == Token::FLOAT && t.value() == "2E+6");
    }
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var x = 3.14;\n"
        "    var y = 3.14f;\n"
        "    var z: F32 = -3.14f;\n"
        "    var light = 3.0e8;\n"
        "    var small: F64 = 1.5e-10;\n"
        "    var coarse: F32 = 2.5e2f;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: 字面量 / 字符串字面量 — 双引号、转义、不能跨行。
EOKAS_TEST_CASE(specLiteralsString) {
    {
        Tokens t("\"str\"");
        t.next();
        EOKAS_EXPECT(t.type() == Token::STRING);
        EOKAS_EXPECT(t.value() == "str");
    }
    {
        Tokens t("\"a\\n\\t\\\\\\\"\"");
        t.next();
        EOKAS_EXPECT(t.type() == Token::STRING);
    }
    {
        Tokens t("\"a\\x00b\"");
        t.next();
        EOKAS_EXPECT(t.type() == Token::STRING);
    }
    {
        Tokens t("\"unclosed");
        t.next();
        EOKAS_EXPECT(t.type() == Token::UNKNOWN);
    }
    {
        Tokens t("\"line\nbreak\"");
        t.next();
        EOKAS_EXPECT(t.type() == Token::UNKNOWN);
    }
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var s = \"str\";\n"
        "    var z = \"a\\x00b\";\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specLiteralsChar) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var a: Char = 'A';\n"
        "    var b = 'B';\n"
        "    var hex: Char = '\\xEE';\n"
        "    var z: Char = '\\x00';\n"
        "    var q: Char = '\\'';\n"
        "    var ok: Bool = a == 'A' && a != b && a < b;\n"
        "    return ok ? 1 : 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo { func f() -> I32 { var c: Char = 65; return 0; } };"));
    EOKAS_EXPECT(semaFail(
        "module demo { func f() -> I32 { var c: Char = 'A'; var n: U8 = c; return 0; } };"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> U64 {\n"
        "    var a: Char = 'A';\n"
        "    var ok: Bool = a.isAscii() && a.isAlpha() && a.isUpper() && !a.isNumber();\n"
        "    ok = ok && '0'.isNumber() && 'f'.isHex() && '_'.isAlpha_();\n"
        "    ok = ok && ' '.isSpace() && !'\\t'.isSpace();\n"
        "    var lo: Char = '0';\n"
        "    var hi: Char = '9';\n"
        "    var five: Char = '5';\n"
        "    ok = ok && five.isInRange(lo, hi);\n"
        "    val z: U64 = 0;\n"
        "    return ok ? a.toString().count() : z;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(WithKernel().compileDemo(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var five: Char = '5';\n"
        "    var ok: Bool = five.isInRange('0', '9');\n"
        "    return ok ? 1 : 0;\n"
        "  }\n"
        "};\n"));
    {
        String source = codegen(
            "module demo {\n"
            "  func f() -> I32 {\n"
            "    var ok: Bool = '¿' < 'À' && 'A' < '¿' && '¿' < '中';\n"
            "    var lo: Char = '¿';\n"
            "    var hi: Char = 'À';\n"
            "    ok = ok && '¿'.isInRange(lo, hi);\n"
            "    ok = ok && ('A' == 'A');\n"
            "    return ok ? 1 : 0;\n"
            "  }\n"
            "};\n");
        EOKAS_EXPECT(source.contains(
            "eokas_char_compare((eokas_char(std::uint32_t(0x0000BFC2u))).v, (eokas_char(std::uint32_t(0x000080C3u))).v) < 0"));
        EOKAS_EXPECT(source.contains("eokas_char_utf8_key"));
        EOKAS_EXPECT(source.contains(
            "return eokas_char_compare(c, lo) >= 0 && eokas_char_compare(c, hi) <= 0;"));
        EOKAS_EXPECT(source.contains("(eokas_char(std::uint32_t('A')) == eokas_char(std::uint32_t('A')))"));
        EOKAS_EXPECT(!source.contains("0x0000BFC2u) <"));
    }
    return 0;
}

// Spec: 字面量 / 布尔字面量 — true / false，类型 Bool。
EOKAS_TEST_CASE(specLiteralsBool) {
    {
        Tokens t("true false");
        t.next();
        EOKAS_EXPECT(t.type() == Token::TRUE);
        t.next();
        EOKAS_EXPECT(t.type() == Token::FALSE);
    }
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var b = false;\n"
        "    var ok: Bool = true;\n"
        "    return ok ? 1 : 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}
