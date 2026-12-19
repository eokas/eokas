#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

EOKAS_TEST_CASE(specConvertIntegerMatrix) {
    WithKernel ok;
    EOKAS_EXPECT(ok.compileDemo(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var a: I8 = 1;\n"
        "    var b: I16 = a.toI16();\n"
        "    var c: I32 = a.toI32();\n"
        "    var d: U8 = a.toU8();\n"
        "    var e: F32 = a.toF32();\n"
        "    var g: F64 = a.toF64();\n"
        "    var flag: Bool = a.toBool();\n"
        "    var s: String = a.toString();\n"
        "    var n: I8 = b.toI8();\n"
        "    return c;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(WithKernel().demoHasError(
        "module demo {\n"
        "  func f() -> I32 { var a: I8 = 1; return a.toI8().toI32(); }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specConvertBoolAndFloat) {
    WithKernel ok;
    EOKAS_EXPECT(ok.compileDemo(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = true.toI32();\n"
        "    var u: U64 = false.toU64();\n"
        "    var s: String = true.toString();\n"
        "    var x: F32 = 1.0f;\n"
        "    var y: F64 = x.toF64();\n"
        "    var i: I32 = x.toI32();\n"
        "    var t: String = x.toString();\n"
        "    return n;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(WithKernel().demoHasError(
        "module demo {\n"
        "  func f() -> I32 { var x: F32 = 1.0f; var b: Bool = x.toBool(); return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(WithKernel().demoHasError(
        "module demo {\n"
        "  func f() -> I32 { var b: Bool = true; var x: F32 = b.toF32(); return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(WithKernel().demoHasError(
        "module demo {\n"
        "  func f() -> I32 { var x: F32 = 1.0f; return x.toF32().toI32(); }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specConvertStringForbidden) {
    EOKAS_EXPECT(WithKernel().demoHasError(
        "module demo {\n"
        "  func f() -> I32 { var s: String = \"1\"; return s.toI32(); }\n"
        "};\n"));
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  func f() -> I32 { var c: Char = 'A'; var s: String = c.toString(); return s.count(); }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specConvertSatisfiesKernel) {
    WithKernel run;
    EOKAS_EXPECT(run.compileDemo(
        "module demo {\n"
        "  func f() -> I32 { return 0; }\n"
        "};\n"));
    SemaTypeRegistry& reg = run.program.registry();
    auto* toI16 = run.program.builtins().getSchema("ToI16");
    auto* toI8 = run.program.builtins().getSchema("ToI8");
    auto* toBool = run.program.builtins().getSchema("ToBool");
    auto* toF32 = run.program.builtins().getSchema("ToF32");
    auto* toString = run.program.builtins().getSchema("ToString");
    EOKAS_EXPECT(toI16 != nullptr && toI8 != nullptr);
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeI8(), toI16));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeI8(), toI8));
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeI8(), toBool));
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeBool(),
        run.program.builtins().getSchema("ToI32")));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeF32(), toBool));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeBool(), toF32));
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeChar(), toString));
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeChar(),
        run.program.builtins().getSchema("ToI32")));
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeChar(),
        run.program.builtins().getSchema("ToI64")));
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeChar(),
        run.program.builtins().getSchema("ToU32")));
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeChar(),
        run.program.builtins().getSchema("ToU64")));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeChar(),
        run.program.builtins().getSchema("Equals")));
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeChar(),
        run.program.builtins().closedSchema("Equals", reg.typeChar())));
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeChar(),
        run.program.builtins().closedSchema("Compare", reg.typeChar())));
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeBool(),
        run.program.builtins().closedSchema("Compare", reg.typeBool())));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeF32(),
        run.program.builtins().closedSchema("Equals", reg.typeF32())));
    EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeF32(),
        run.program.builtins().closedSchema("Compare", reg.typeF32())));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeI32(),
        run.program.builtins().closedSchema("Equals", reg.typeString())));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeChar(),
        run.program.builtins().closedSchema("Equals", reg.typeI32())));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeChar(), toI8));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeChar(),
        run.program.builtins().getSchema("ToU8")));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeChar(), toBool));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeString(), toString));
    EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeString(), toI8));
    return 0;
}

EOKAS_TEST_CASE(specCompareMethodsAndConstrains) {
    WithKernel ok;
    EOKAS_EXPECT(ok.compileDemo(
        "module demo {\n"
        "  func maxOf<T: Compare<T>>(val a: T, val b: T) -> T {\n"
        "    if (a.compare(b) > 0) { return a; }\n"
        "    return b;\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var n: I32 = maxOf<I32>(1, 2);\n"
        "    var s: String = maxOf<String>(\"a\", \"b\");\n"
        "    var c: Char = maxOf<Char>('A', 'B');\n"
        "    var ok: Bool = maxOf<Bool>(false, true);\n"
        "    var x: F64 = maxOf<F64>(1.0, 2.0);\n"
        "    var eq: Bool = n.equals(2);\n"
        "    var ord: Bool = false < true;\n"
        "    return n;\n"
        "  }\n"
        "};\n"));
    WithKernel badEq;
    EOKAS_EXPECT(badEq.demoHasError(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var a: I32 = 1;\n"
        "    var b: I64 = 1;\n"
        "    var ok: Bool = a.equals(b);\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    WithKernel toStar;
    EOKAS_EXPECT(toStar.compileDemo(
        "module demo {\n"
        "  func widen<T: ToI32>(val x: T) -> I32 { return x.toI32(); }\n"
        "  func f() -> I32 {\n"
        "    var a: I8 = 1;\n"
        "    return widen<I8>(a);\n"
        "  }\n"
        "};\n"));
    WithKernel f32Eq;
    EOKAS_EXPECT(f32Eq.demoHasError(
        "module demo {\n"
        "  func same<T: Equals<T>>(val a: T, val b: T) -> Bool { return a.equals(b); }\n"
        "  func f() -> I32 {\n"
        "    var ok: Bool = same<F32>(1.0f, 1.0f);\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    WithKernel heapCmp;
    EOKAS_EXPECT(heapCmp.demoHasError(
        "module demo {\n"
        "  func maxOf<T: Compare<T>>(val a: T, val b: T) -> T {\n"
        "    if (a.compare(b) > 0) { return a; }\n"
        "    return b;\n"
        "  }\n"
        "  func g(val h: Heap<I32>) -> Heap<I32> { return maxOf<Heap<I32>>(h, h); }\n"
        "  func f() -> I32 { return 0; }\n"
        "};\n"));
    WithKernel f32Method;
    EOKAS_EXPECT(f32Method.demoHasError(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var x: F32 = 1.0f;\n"
        "    var ok: Bool = x.equals(1.0f);\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specConvertStructToString) {
    WithKernel ok;
    EOKAS_EXPECT(ok.compileDemo(
        "module demo {\n"
        "  struct P : ToString {\n"
        "    func toString() -> String { return \"p\"; }\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var s: ToString = P { };\n"
        "    return 0;\n"
        "  }\n"
        "};\n"));
    WithKernel bad;
    EOKAS_EXPECT(bad.demoHasError(
        "module demo {\n"
        "  struct P : ToString { }\n"
        "  func f() -> I32 { var s: ToString = P { }; return 0; }\n"
        "};\n"));
    return 0;
}

EOKAS_TEST_CASE(specConvertCodegen) {
    WithKernel run;
    EOKAS_EXPECT(run.compileDemo(
        "module demo {\n"
        "  func f() -> I32 {\n"
        "    var a: I8 = 1;\n"
        "    var b: I16 = a.toI16();\n"
        "    var n: I32 = true.toI32();\n"
        "    var s: String = false.toString();\n"
        "    return n;\n"
        "  }\n"
        "};\n"));
    String src = run.codegen();
    EOKAS_EXPECT(src.contains("static_cast<std::int16_t>"));
    EOKAS_EXPECT(src.contains("static_cast<std::int32_t>"));
    EOKAS_EXPECT(src.contains("true"));
    EOKAS_EXPECT(src.contains("false"));
    return 0;
}
