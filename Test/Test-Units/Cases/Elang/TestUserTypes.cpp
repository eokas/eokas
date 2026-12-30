#include "ElangTestUtil.h"
#include "Elang/Native/sema/SemaTypeBuiltin.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 用户定义类型 / 结构体 — 字段、结构体值（无方法）。
EOKAS_TEST_CASE(specUserStruct) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  struct Point {\n"
        "    var x: I32 = 0;\n"
        "    var y: I32 = 0;\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var pt = Point { x = 1, y = 2 };\n"
        "    var p = pt.x;\n"
        "    pt.x = 3;\n"
        "    return p + pt.x;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(semaFail(
        "module demo { struct S { func f() -> void { } } };"));
    return 0;
}

// Spec: 用户定义类型 / 类 — 字段、结构体值、实例方法、this。
EOKAS_TEST_CASE(specUserClass) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  class Point {\n"
        "    var x: I32 = 0;\n"
        "    var y: I32 = 0;\n"
        "    func getX() -> I32 { return this.x; }\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var pt = Point { x = 1, y = 2 };\n"
        "    var p = pt.x;\n"
        "    pt.x = 3;\n"
        "    return pt.getX() + p;\n"
        "  }\n"
        "};\n"));
    EOKAS_EXPECT(parseFail(
        "module demo { func f() -> I32 { class X { } return 0; } };"));
    return 0;
}

// Spec: 用户定义类型 / 枚举 — 常量大驼峰；TypeName.Member。
EOKAS_TEST_CASE(specUserEnum) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  enum Status { Ok, Err }\n"
        "  func f() -> I32 {\n"
        "    var tag: Status = Status.Ok;\n"
        "    switch (tag) {\n"
        "      case Status.Ok: return 0;\n"
        "      default: return 1;\n"
        "    }\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: 用户定义类型 / 函数类型 proc — 引入函数类型名，无函数体。
EOKAS_TEST_CASE(specUserProc) {
    Parser p;
    const char* src =
        "module demo {\n"
        "  import eokas.kernel;\n"
        "  proc Handler(val x: I32) -> void;\n"
        "  class Point { var x: I32 = 0; }\n"
        "  func main() -> I32 {\n"
        "    val xs = make I32[0] { };\n"
        "    drop xs;\n"
        "    var pt = Point { x = 1 };\n"
        "    var ok = 1 < 2;\n"
        "    return 0;\n"
        "  }\n"
        "};";
    auto* ast = p.parse(src);
    EOKAS_EXPECT(ast != nullptr);
    EOKAS_EXPECT(p.error().isEmpty());
    EOKAS_EXPECT(ast->items.size() == 3);
    EOKAS_EXPECT(ast->items[0]->category == AstCategory::PROC_DEF);

    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  proc FuncType(val x: I32) -> Bool;\n"
        "  func f() -> I32 {\n"
        "    val myFunc: FuncType = func(val x: I32) -> Bool { return true; };\n"
        "    var ok: Bool = myFunc(1);\n"
        "    return ok ? 1 : 0;\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: 用户定义类型 / 泛型 — class/schema 类型形参与闭合形式。
EOKAS_TEST_CASE(specUserGeneric) {
    EOKAS_EXPECT(semaOk(
        "module demo {\n"
        "  schema Identifiable {\n"
        "    func id() -> I32;\n"
        "  }\n"
        "  class Point {\n"
        "    var x: I32 = 0;\n"
        "    func id() -> I32 { return this.x; }\n"
        "  }\n"
        "  class MyStruct<T> {\n"
        "    var v: T;\n"
        "    func id() -> T { return this.v; }\n"
        "  }\n"
        "  class Holder<T: Identifiable> {\n"
        "    var inner: T;\n"
        "  }\n"
        "  func f() -> I32 {\n"
        "    var p: Point = Point { };\n"
        "    var m: MyStruct<I32> = MyStruct<I32> { v = 42 };\n"
        "    var h: Holder<Point> = Holder<Point> { inner = Point { x = 1 } };\n"
        "    var n: I32 = p.id();\n"
        "    return n;\n"
        "  }\n"
        "};\n"));
    return 0;
}

// Spec: 契约 schema — Satisfies / Constrains；禁止精化；禁止 schema 字段。
EOKAS_TEST_CASE(specUserSchema) {
    EOKAS_EXPECT(parseFail("module demo { schema S { var x: I32; } };"));

    {
        Analyze run;
        EOKAS_EXPECT(run.load(
            "module demo {\n"
            "  schema S { func ping() -> I32; }\n"
            "  class A : S { func ping() -> I32 { return 0; } }\n"
            "  func f() -> I32 { var x: S = A { }; return 0; }\n"
            "};\n"));
        EOKAS_EXPECT(run.ok());
        EOKAS_EXPECT(run.couldCast("A", "S"));
        EOKAS_EXPECT(!run.couldCast("S", "A"));
        EOKAS_EXPECT(run.satisfies("A", "S"));
        EOKAS_EXPECT(!run.satisfies("S", "A"));
    }

    {
        Analyze run;
        EOKAS_EXPECT(run.load(
            "module demo {\n"
            "  schema S { func ping() -> I32; }\n"
            "  class A { func ping() -> I32 { return 0; } }\n"
            "  func f() -> I32 { var x: S = A { }; return 0; }\n"
            "};\n"));
        EOKAS_EXPECT(run.ok());
        EOKAS_EXPECT(run.couldCast("A", "S"));
        EOKAS_EXPECT(run.satisfies("A", "S"));
    }

    {
        Analyze run;
        EOKAS_EXPECT(run.load(
            "module demo {\n"
            "  schema Parent { func ping() -> I32; }\n"
            "  schema Child : Parent { func extra() -> I32; }\n"
            "  class A : Child {\n"
            "    func ping() -> I32 { return 0; }\n"
            "    func extra() -> I32 { return 1; }\n"
            "  }\n"
            "  func f() -> I32 { var p: Parent = A { }; return 0; }\n"
            "};\n"));
        EOKAS_EXPECT(run.ok());
        EOKAS_EXPECT(run.couldCast("A", "Parent"));
        EOKAS_EXPECT(run.couldCast("A", "Child"));
        EOKAS_EXPECT(run.satisfies("A", "Parent"));
        EOKAS_EXPECT(run.satisfies("A", "Child"));
        EOKAS_EXPECT(run.satisfies("Child", "Parent"));
        EOKAS_EXPECT(!run.satisfies("Parent", "Child"));
    }

    {
        Analyze run;
        EOKAS_EXPECT(run.load(
            "module demo {\n"
            "  schema S { func ping() -> I32; }\n"
            "  class A : S { }\n"
            "  func f() -> I32 { var x: S = A { }; return 0; }\n"
            "};\n"));
        EOKAS_EXPECT(run.stored() != nullptr);
        EOKAS_EXPECT(!run.stored()->ok());
        EOKAS_EXPECT(run.dump().contains("does not satisfy schema"));
        EOKAS_EXPECT(!run.couldCast("A", "S"));
        EOKAS_EXPECT(!run.satisfies("A", "S"));
    }

    {
        Analyze run;
        EOKAS_EXPECT(run.load(
            "module demo {\n"
            "  schema S { func add(val rhs: S) -> S; }\n"
            "  class A : S {\n"
            "    func add(val rhs: A) -> A { return A { }; }\n"
            "  }\n"
            "};\n"));
        EOKAS_EXPECT(run.stored() != nullptr);
        EOKAS_EXPECT(!run.stored()->ok());
        String dump = run.dump();
        EOKAS_EXPECT(dump.contains("does not satisfy schema"));
        EOKAS_EXPECT(dump.contains("refinement is forbidden") || dump.contains("signature is not identical"));
        EOKAS_EXPECT(!run.couldCast("A", "S"));
        EOKAS_EXPECT(!run.satisfies("A", "S"));
    }

    {
        Analyze run;
        EOKAS_EXPECT(run.load(
            "module demo {\n"
            "  schema S { func ping() -> I32; }\n"
            "  class A : S { func ping() -> I32 { return 0; } }\n"
            "  func f() -> I32 {\n"
            "    var s: S = A { };\n"
            "    var a: A = s;\n"
            "    return 0;\n"
            "  }\n"
            "};\n"));
        EOKAS_EXPECT(run.stored() != nullptr);
        EOKAS_EXPECT(!run.stored()->ok());
        EOKAS_EXPECT(run.dump().contains("cannot initialize"));
        EOKAS_EXPECT(!run.couldCast("S", "A"));
        EOKAS_EXPECT(run.couldCast("A", "S"));
    }

    {
        Analyze run;
        EOKAS_EXPECT(run.load(
            "module demo {\n"
            "  schema S { func ping() -> I32; }\n"
            "  func f() -> I32 { return 0; }\n"
            "};\n"));
        EOKAS_EXPECT(run.ok());
        SemaTypeRegistry& reg = run.program.registry();
        SemaTypeSchema add("Add"); add.isKernel = true;
        SemaTypeSchema equals("Equals"); equals.isKernel = true;
        SemaTypeSchema predicate("Predicate"); predicate.isKernel = true;
        SemaTypeSchema compare("Compare"); compare.isKernel = true;
        SemaTypeSchema indexOp("IndexOp"); indexOp.isKernel = true;
        EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeI32(), &add));
        EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeI32(), &equals));
        EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeI32(), static_cast<SemaTypeSchema*>(run.typeOf("S"))));
        EOKAS_EXPECT(SemaSatisfaction::satisfies(reg.typeBool(), &predicate));
        EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeBool(), &add));
        EOKAS_EXPECT(!SemaSatisfaction::satisfies(reg.typeString(), &compare));
        EOKAS_EXPECT(!run.satisfies("I32", "S"));

        WithKernel kernel;
        EOKAS_EXPECT(kernel.compileDemo(
            "module demo {\n"
            "  func f() -> I32 { return 0; }\n"
            "};\n"));
        SemaTypeRegistry& kreg = kernel.program.registry();
        EOKAS_EXPECT(SemaSatisfaction::satisfies(kreg.typeI32(),
            kernel.program.builtins().closedSchema("Equals", kreg.typeI32())));
        EOKAS_EXPECT(SemaSatisfaction::satisfies(kreg.typeI32(),
            kernel.program.builtins().closedSchema("Compare", kreg.typeI32())));
        EOKAS_EXPECT(SemaSatisfaction::satisfies(kreg.typeString(),
            kernel.program.builtins().closedSchema("Compare", kreg.typeString())));
        EOKAS_EXPECT(SemaSatisfaction::satisfies(kreg.typeBool(),
            kernel.program.builtins().closedSchema("Compare", kreg.typeBool())));
        EOKAS_EXPECT(!SemaSatisfaction::satisfies(kreg.typeF32(),
            kernel.program.builtins().closedSchema("Equals", kreg.typeF32())));
        EOKAS_EXPECT(SemaSatisfaction::satisfies(kreg.typeF32(),
            kernel.program.builtins().closedSchema("Compare", kreg.typeF32())));

        SemaTypeRef refI32(reg.typeI32());
        EOKAS_EXPECT(!SemaSatisfaction::satisfies(&refI32, &indexOp));
    }
    return 0;
}
