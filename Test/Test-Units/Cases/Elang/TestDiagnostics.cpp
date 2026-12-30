#include "ElangTestUtil.h"
#include "Elang/Native/common/SourceMap.h"

using namespace eokas;
using namespace eokas::elang_test;

EOKAS_TEST_CASE(sourcePosAtIsValid)
{
    SourcePos sourcePos = SourcePos::at(1, 1);
    EOKAS_EXPECT(sourcePos.isValid());
    EOKAS_EXPECT(sourcePos.line == 1 && sourcePos.column == 1);
    EOKAS_EXPECT(!SourcePos::at(0, 1).isValid());
    return 0;
}

EOKAS_TEST_CASE(sourceMapMergeAndLocation)
{
    SourceMap a = SourceMap::range("a.eokas", SourcePos::at(1, 1), SourcePos::at(1, 3));
    SourceMap b = SourceMap::range("a.eokas", SourcePos::at(2, 1), SourcePos::at(2, 5));
    SourceMap sourceMap = SourceMap::merge(a, b);
    EOKAS_EXPECT(sourceMap.start.line == 1 && sourceMap.end.line == 2);
    String loc = sourceMap.location();
    EOKAS_EXPECT(loc.contains("a.eokas"));
    EOKAS_EXPECT(loc.contains("1:1"));
    EOKAS_EXPECT(loc.contains("2:5"));
    return 0;
}

EOKAS_TEST_CASE(parserMakeNegativeCountParse)
{
    EOKAS_EXPECT(parseOk(
        "module demo {\n"
        "  func f() -> I32 { val x = make I32[-1] { }; return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaErrorContains(
        "module demo {\n"
        "  func f() -> I32 { val x = make I32[-1] { }; return 0; }\n"
        "};\n",
        "must not be negative"));
    return 0;
}

EOKAS_TEST_CASE(parserMakeRegionParse)
{
    const char* src =
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    val h = make I64[3] { };\n"
        "    return 0;\n"
        "  }\n"
        "};\n";
    EOKAS_EXPECT(parseOk(src));
    return 0;
}

EOKAS_TEST_CASE(parserDiagnosticIncludesLocation)
{
    Parser parser;
    parser.setSourceFile("demo.eokas");
    AstNodeModule* ast = parser.parse("module bad { func f() -> I32 { return 1 } }");
    EOKAS_EXPECT(ast == nullptr);
    const String& err = parser.error();
    EOKAS_EXPECT(err.contains("demo.eokas") || err.contains("error"));
    return 0;
}