#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 元数据与反射 / meta 定义与 @ 注解。
EOKAS_TEST_CASE(specMetaDefineAndAnnotate) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  meta MetaName {\n"
        "    var prop1: I32 = 0;\n"
        "    var prop2: String = \"\";\n"
        "  }\n"
        "  @MetaName(prop1=0, prop2=\"x\")\n"
        "  struct MyStruct {\n"
        "    var mem1: String = \"\";\n"
        "  }\n"
        "  func f() -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  meta Bad {\n"
        "    var items: Array<I32> = Array<I32>{ };\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  meta Bad {\n"
        "    var h: Heap<I32>;\n"
        "  }\n"
        "};\n"));
    return 0;
}
