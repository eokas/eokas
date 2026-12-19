#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 标准库模块 eokas.kernel — make/drop 须显式 import；类型实参与默认初值。
EOKAS_TEST_CASE(specKernelMakeDrop) {
    const char* demo =
        "module demo {\n"
        "  import eokas.kernel;\n"
        "  func f() -> I32 {\n"
        "    val h = make<I64>(3);\n"
        "    val rb: Slot<I64> = h.at(1);\n"
        "    h.set(0, 9);\n"
        "    val live: Bool = h.valid();\n"
        "    drop(h);\n"
        "    return 0;\n"
        "  }\n"
        "};\n";
    WithKernel run;
    EOKAS_EXPECT(run.compileDemo(demo));
    String source = run.codegen();
    EOKAS_EXPECT(source.contains("eokas_heap<"));
    EOKAS_EXPECT(source.contains("eokas_slot<"));
    EOKAS_EXPECT(source.contains("eokas_heap_make<"));
    EOKAS_EXPECT(source.contains("eokas_heap_at("));
    EOKAS_EXPECT(source.contains("eokas_heap_set("));
    EOKAS_EXPECT(source.contains("eokas_heap_drop("));
    EOKAS_EXPECT(source.contains(".valid()"));
    EOKAS_EXPECT(source.contains("!heap->alive"));
    EOKAS_EXPECT(!source.contains("&h.ctrl->slots"));
    return 0;
}

EOKAS_TEST_CASE(specKernelMakeRequiresTypeArg) {
    EOKAS_EXPECT(WithKernel().demoHasError(
        "module demo {\n"
        "  import eokas.kernel;\n"
        "  func f() -> I32 { val h = make(3); drop(h); return 0; }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specKernelMakeHeapElementsNone) {
    WithKernel run;
    EOKAS_EXPECT(run.compileDemo(
        "module demo {\n"
        "  import eokas.kernel;\n"
        "  func f() -> I32 {\n"
        "    val h = make<Heap<I32>>(1);\n"
        "    val inner: Heap<I32> = h.get(0);\n"
        "    if (inner.valid()) { drop(h); return 1; }\n"
        "    drop(h);\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specKernelNotImplicit) {
    EOKAS_EXPECT(semaFail(
        "module demo {\n"
        "  func f() -> I32 { return make<I64>(1).count(); }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specKernelInjectsMakeDrop) {
    WithKernel run;
    EOKAS_EXPECT(run.loadKernel());
    EOKAS_EXPECT(run.kernel != nullptr);
    EOKAS_EXPECT(run.kernel->exportedValues.find("make") != run.kernel->exportedValues.end());
    EOKAS_EXPECT(run.kernel->exportedValues.find("drop") != run.kernel->exportedValues.end());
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
