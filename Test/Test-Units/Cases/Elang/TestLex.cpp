#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 词法 / 保留字 — 当前完整保留字表（实现以 Scanner TokenType 为准）。
EOKAS_TEST_CASE(specLexReservedWords) {
    struct Item { const char* text; Token::TokenType type; };
    const Item items[] = {
        {"var", Token::VAR}, {"val", Token::VAL},
        {"class", Token::CLASS}, {"struct", Token::STRUCT}, {"enum", Token::ENUM},
        {"schema", Token::SCHEMA}, {"meta", Token::META}, {"proc", Token::PROC},
        {"func", Token::FUNC},
        {"module", Token::MODULE}, {"import", Token::IMPORT}, {"export", Token::EXPORT},
        {"if", Token::IF}, {"else", Token::ELSE},
        {"switch", Token::SWITCH}, {"case", Token::CASE}, {"default", Token::DEFAULT},
        {"break", Token::BREAK}, {"continue", Token::CONTINUE},
        {"for", Token::FOR}, {"while", Token::WHILE}, {"return", Token::RETURN},
        {"void", Token::VOID},
        {"true", Token::TRUE}, {"false", Token::FALSE},
        {"this", Token::THIS}, {"self", Token::SELF},
    };
    for (const auto& item : items)
    {
        Tokens t(item.text);
        t.next();
        EOKAS_EXPECT(t.type() == item.type);
        EOKAS_EXPECT(t.value() == item.text);
        t.next();
        EOKAS_EXPECT(t.type() == Token::EOS);
    }
    return 0;
}

// Spec: 词法 / 标识符 — 首字符字母或下划线，后续字母数字下划线；内置类型名不是保留字。
EOKAS_TEST_CASE(specLexIdentifiers) {
    {
        Tokens t("demo _x a1 MyType I32 Array");
        t.next();
        EOKAS_EXPECT(t.type() == Token::ID && t.value() == "demo");
        t.next();
        EOKAS_EXPECT(t.type() == Token::ID && t.value() == "_x");
        t.next();
        EOKAS_EXPECT(t.type() == Token::ID && t.value() == "a1");
        t.next();
        EOKAS_EXPECT(t.type() == Token::ID && t.value() == "MyType");
        t.next();
        EOKAS_EXPECT(t.type() == Token::ID && t.value() == "I32");
        t.next();
        EOKAS_EXPECT(t.type() == Token::ID && t.value() == "Array");
        t.next();
        EOKAS_EXPECT(t.type() == Token::EOS);
    }
    {
        Tokens t("do");
        t.next();
        EOKAS_EXPECT(t.type() == Token::ID);
        EOKAS_EXPECT(t.value() == "do");
    }
    return 0;
}

// Spec: 词法 / 注释 — 行注释、非嵌套块注释；字符串内的 // 与 /* 不是注释。
EOKAS_TEST_CASE(specLexComments) {
    {
        Tokens t("var n // line comment\nval x");
        t.next();
        EOKAS_EXPECT(t.type() == Token::VAR);
        t.next();
        EOKAS_EXPECT(t.type() == Token::ID && t.value() == "n");
        t.next();
        EOKAS_EXPECT(t.type() == Token::VAL);
        t.next();
        EOKAS_EXPECT(t.type() == Token::ID && t.value() == "x");
    }
    {
        Tokens t(R"("// not comment /* neither */")");
        t.next();
        EOKAS_EXPECT(t.type() == Token::STRING);
        EOKAS_EXPECT(t.value() == "// not comment /* neither */");
    }
    {
        String src("var n ");
        src.append("/");
        src.append("*");
        src.append(" inner ");
        src.append("*");
        src.append("/");
        src.append(" val x");
        Tokens t(src.cstr());
        t.next();
        EOKAS_EXPECT(t.type() == Token::VAR);
        t.next();
        EOKAS_EXPECT(t.type() == Token::ID && t.value() == "n");
        t.next();
        EOKAS_EXPECT(t.type() == Token::VAL);
        t.next();
        EOKAS_EXPECT(t.type() == Token::ID && t.value() == "x");
    }
    {
        Tokens t("1 / 2");
        t.next();
        EOKAS_EXPECT(t.type() == Token::INT_D);
        t.next();
        EOKAS_EXPECT(t.type() == Token::DIV);
        t.next();
        EOKAS_EXPECT(t.type() == Token::INT_D);
    }
    EOKAS_EXPECT(parseOk(
        "module demo {\n"
        "  // line\n"
        "  func f() -> I32 { return 0; }\n"
        "};\n"));
    {
        String src("module demo { func f() -> I32 { ");
        src.append("/");
        src.append("*");
        src.append("x");
        src.append("*");
        src.append("/");
        src.append(" return 0; } };");
        EOKAS_EXPECT(parseOk(src));
    }
    return 0;
}

// Spec: 词法错误 — 未闭合块注释、非法字符、不完整进制前缀。
EOKAS_TEST_CASE(specLexErrors) {
    Tokens s("# $ 0x 1d /* unclosed");

    s.next();
    EOKAS_EXPECT(s.type() == Token::UNKNOWN);
    EOKAS_EXPECT(s.value() == "#");

    s.next();
    EOKAS_EXPECT(s.type() == Token::UNKNOWN);
    EOKAS_EXPECT(s.value() == "$");

    s.next();
    EOKAS_EXPECT(s.type() == Token::UNKNOWN);
    EOKAS_EXPECT(s.value() == "0x");

    s.next();
    EOKAS_EXPECT(s.type() == Token::INT_D);
    EOKAS_EXPECT(s.value() == "1");

    s.next();
    EOKAS_EXPECT(s.type() == Token::ID);
    EOKAS_EXPECT(s.value() == "d");

    s.next();
    EOKAS_EXPECT(s.type() == Token::UNKNOWN);

    s.next();
    EOKAS_EXPECT(s.type() == Token::EOS);
    return 0;
}

EOKAS_TEST_CASE(specLexCharLiteral) {
    {
        Tokens t("'A' '\\n' '\\xEE'");
        t.next();
        EOKAS_EXPECT(t.type() == Token::CHAR && t.value() == "A");
        t.next();
        EOKAS_EXPECT(t.type() == Token::CHAR); // 内容为实际换行字节
        t.next();
        EOKAS_EXPECT(t.type() == Token::CHAR && t.value() == "\\xEE");
    }
    {
        Tokens t("''");
        t.next();
        EOKAS_EXPECT(t.type() == Token::UNKNOWN);
    }
    {
        Tokens t("'AB'");
        t.next();
        EOKAS_EXPECT(t.type() == Token::UNKNOWN);
    }
    EOKAS_EXPECT(parseFail(
        "module demo { func f() -> I32 { var c: Char = ''; return 0; } };"));
    EOKAS_EXPECT(parseFail(
        "module demo { func f() -> I32 { var c: Char = 'AB'; return 0; } };"));
    {
        Tokens t("'中'");
        t.next();
        EOKAS_EXPECT(t.type() == Token::CHAR && t.value().length() == 3);
    }
    EOKAS_EXPECT(parseOk(
        "module demo { func f() -> I32 { var c: Char = '中'; return 0; } };"));
    {
        Tokens t("'\xF0\x9F\x98\x80'");
        t.next();
        EOKAS_EXPECT(t.type() == Token::CHAR && t.value().length() == 4);
    }
    {
        Tokens t("'\xE0\x9F\xBF'");
        t.next();
        EOKAS_EXPECT(t.type() == Token::UNKNOWN);
    }
    {
        Tokens t("'\xED\xA0\x80'");
        t.next();
        EOKAS_EXPECT(t.type() == Token::UNKNOWN);
    }
    {
        Tokens t("'\xF4\x90\x80\x80'");
        t.next();
        EOKAS_EXPECT(t.type() == Token::UNKNOWN);
    }
    {
        Tokens t("'\xE4'");
        t.next();
        EOKAS_EXPECT(t.type() == Token::UNKNOWN);
    }
    EOKAS_EXPECT(parseFail(
        "module demo { func f() -> I32 { var c: Char = '\xE0\x9F\xBF'; return 0; } };"));
    return 0;
}

// Spec: `do` 不是保留字；`do { }` 不是合法语法。
EOKAS_TEST_CASE(specLexRejectsDoBlock) {
    EOKAS_EXPECT(parseFail("module demo { func f() { do { break; } } };"));
    return 0;
}
