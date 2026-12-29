#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: make/drop 为语言关键字；类型写在 make Type[count] 语法中。
EOKAS_TEST_CASE(specKernelMakeDrop) {
    const char* demo =
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    val h = make I64[3] { };\n"
        "    val rb: Ref<I64> = h.at(1);\n"
        "    h.at(0).set(9);\n"
        "    val live: Bool = h.valid();\n"
        "    drop h;\n"
        "    return 0;\n"
        "  }\n"
        "};\n";
    WithKernel run;
    EOKAS_EXPECT(run.compileDemo(demo));
    String source = run.codegen();
    EOKAS_EXPECT(source.contains("eokas_ref<"));
    EOKAS_EXPECT(source.contains("eokas_ref_make<"));
    EOKAS_EXPECT(source.contains(".at("));
    EOKAS_EXPECT(source.contains(".set("));
    EOKAS_EXPECT(source.contains("eokas_ref_drop("));
    EOKAS_EXPECT(source.contains(".valid()"));
    EOKAS_EXPECT(source.contains("!region->alive"));
    EOKAS_EXPECT(source.contains("delete[] data"));
    EOKAS_EXPECT(source.contains("observers"));
    EOKAS_EXPECT(source.contains("region->retain()"));
    EOKAS_EXPECT(!source.contains("slots.clear()"));
    EOKAS_EXPECT(!source.contains("std::vector<Elem> slots"));
    EOKAS_EXPECT(!source.contains("eokas_heap<"));
    return 0;
}

EOKAS_TEST_CASE(specKernelMakeRequiresTypeArg) {
    EOKAS_EXPECT(WithKernel().demoHasError(
        "module demo {\n"
        "  func f() -> I32 { val h = make(3); drop h; return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(WithKernel().demoHasError(
        "module demo {\n"
        "  func f() -> I32 { val h = make<I64>(3); return 0; }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specKernelMakeRefElementsNone) {
    WithKernel run;
    EOKAS_EXPECT(run.compileDemo(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    val h = make Ref<I32>[1] { };\n"
        "    val inner: Ref<I32> = h.get();\n"
        "    if (inner.valid()) { drop h; return 1; }\n"
        "    drop h;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specKernelBindPlaceToRef) {
    WithKernel run;
    EOKAS_EXPECT(run.compileDemo(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    val x = 0;\n"
        "    val ref: Ref<I32> = x;\n"
        "    ref.set(1);\n"
        "    if (x != 1) { return 1; }\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    String source = run.codegen();
    EOKAS_EXPECT(source.contains("from_place"));
    return 0;
}

EOKAS_TEST_CASE(specKernelBindRejectsTemporaryAndWiden) {
    EOKAS_EXPECT(WithKernel().demoHasError(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    val ref: Ref<I32> = 0;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(WithKernel().demoHasError(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    val x: I16 = 1;\n"
        "    val ref: Ref<I32> = x;\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specKernelNotImplicit) {
    EOKAS_EXPECT(WithKernel().compileDemo(
        "module demo {\n"
        "  func f() -> I32 { return make I64[1] { }.count(); }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specKernelDoesNotExportMakeDrop) {
    WithKernel run;
    EOKAS_EXPECT(run.loadKernel());
    EOKAS_EXPECT(run.kernel != nullptr);
    EOKAS_EXPECT(run.kernel->exportedValues.find("make") == run.kernel->exportedValues.end());
    EOKAS_EXPECT(run.kernel->exportedValues.find("drop") == run.kernel->exportedValues.end());
    return 0;
}

EOKAS_TEST_CASE(specKernelDoesNotInjectIntoOtherModules) {
    Analyze a;
    EOKAS_EXPECT(a.load(
        "module demo {\n"
        "  func f() -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(a.ok());
    EOKAS_EXPECT(a.module->exportedValues.find("make") == a.module->exportedValues.end());
    EOKAS_EXPECT(a.module->getRoot()->getValue("make", false) == nullptr);
    return 0;
}