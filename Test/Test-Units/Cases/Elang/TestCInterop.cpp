#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: C 语言互操作 / 头文件符号导出与类型映射。
EOKAS_TEST_CASE(specCInteropCxxMapper) {
    SemaProgram program;
    CxxMapper mapper;
    String error;
    const char* header =
        "#pragma once\n"
        "#include <stdint.h>\n"
        "extern \"C\" {\n"
        "int32_t printf(const char* format, ...);\n"
        "int32_t system(const char* command);\n"
        "}\n";
    EOKAS_EXPECT(mapper.bindSource(&program, "stdio", header, error));
    EOKAS_EXPECT(error.isEmpty());

    SemaModule* module = program.getModule("stdio");
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->isC);
    EOKAS_EXPECT(module->exportedValues.find("printf") != module->exportedValues.end());
    EOKAS_EXPECT(module->exportedValues.find("system") != module->exportedValues.end());

    SemaValueSymbol* printfSym = module->exportedValues["printf"];
    EOKAS_EXPECT(printfSym != nullptr);
    EOKAS_EXPECT(printfSym->nativeImport);
    EOKAS_EXPECT(printfSym->externC);
    EOKAS_EXPECT(printfSym->type != nullptr);
    EOKAS_EXPECT(printfSym->type->isFunc());
    auto* ft = static_cast<SemaTypeFunc*>(printfSym->type);
    EOKAS_EXPECT(ft->varg);
    EOKAS_EXPECT(ft->params.size() == 1);
    EOKAS_EXPECT(ft->params[0] != nullptr && ft->params[0]->isString());
    EOKAS_EXPECT(ft->ret != nullptr && ft->ret->isInteger());

    SemaProgram cxxProg;
    const char* cxxHeader =
        "extern \"C\" {\n"
        "int32_t cxx_add(int32_t a, int32_t b);\n"
        "}\n"
        "extern \"C\" int32_t cxx_mul(int32_t a, int32_t b);\n";
    EOKAS_EXPECT(mapper.bindSource(&cxxProg, "cxx.math", cxxHeader, error));
    SemaModule* cxxMod = cxxProg.getModule("cxx.math");
    EOKAS_EXPECT(cxxMod != nullptr);
    EOKAS_EXPECT(cxxMod->exportedValues.find("cxx_add") != cxxMod->exportedValues.end());
    EOKAS_EXPECT(cxxMod->exportedValues.find("cxx_mul") != cxxMod->exportedValues.end());
    EOKAS_EXPECT(cxxMod->exportedValues["cxx_add"]->externC);
    EOKAS_EXPECT(cxxMod->exportedValues["cxx_add"]->nativeImport);

    SemaProgram cxxAbi;
    const char* cxxAbiHeader = "int32_t cxx_sub(int32_t a, int32_t b);\n";
    EOKAS_EXPECT(mapper.bindSource(&cxxAbi, "cxx.sub", cxxAbiHeader, error));
    SemaValueSymbol* subSym = cxxAbi.getModule("cxx.sub")->exportedValues["cxx_sub"];
    EOKAS_EXPECT(subSym != nullptr);
    EOKAS_EXPECT(subSym->nativeImport);
    EOKAS_EXPECT(!subSym->externC);

    SemaProgram bad;
    String badError;
    EOKAS_EXPECT(!mapper.bindSource(&bad, "stdio", "int printf(const char* format);\n", badError));
    EOKAS_EXPECT(badError.contains("unfixed-width"));

    SemaProgram strProg;
    const char* strHeader =
        "const char* cstr_ret();\n"
        "std::string owned_ret();\n"
        "const std::string const_owned_ret();\n"
        "const std::string& ref_ret();\n"
        "void take_cstr(const char* s);\n"
        "void take_owned(std::string s);\n"
        "void take_const_owned(const std::string s);\n"
        "void take_ref(const std::string& s);\n"
        "void take_ref2(std::string const& s);\n"
        "void take_char_const(char const* s);\n";
    EOKAS_EXPECT(mapper.bindSource(&strProg, "cxx.str", strHeader, error));
    EOKAS_EXPECT(error.isEmpty());
    SemaModule* strMod = strProg.getModule("cxx.str");
    EOKAS_EXPECT(strMod != nullptr);
    EOKAS_EXPECT(strMod->exportedValues["cstr_ret"]->func != nullptr);
    EOKAS_EXPECT(strMod->exportedValues["cstr_ret"]->func->retCxxOrigin == SemaCxxOrigin::CONST_CHAR_PTR);
    EOKAS_EXPECT(strMod->exportedValues["owned_ret"]->func->retCxxOrigin == SemaCxxOrigin::STD_STRING);
    EOKAS_EXPECT(strMod->exportedValues["const_owned_ret"]->func->retCxxOrigin == SemaCxxOrigin::CONST_STD_STRING);
    EOKAS_EXPECT(strMod->exportedValues["ref_ret"]->func->retCxxOrigin == SemaCxxOrigin::CONST_STD_STRING_REF);
    EOKAS_EXPECT(strMod->exportedValues["take_cstr"]->func->params[0].cxxOrigin == SemaCxxOrigin::CONST_CHAR_PTR);
    EOKAS_EXPECT(strMod->exportedValues["take_owned"]->func->params[0].cxxOrigin == SemaCxxOrigin::STD_STRING);
    EOKAS_EXPECT(strMod->exportedValues["take_const_owned"]->func->params[0].cxxOrigin == SemaCxxOrigin::CONST_STD_STRING);
    EOKAS_EXPECT(strMod->exportedValues["take_ref"]->func->params[0].cxxOrigin == SemaCxxOrigin::CONST_STD_STRING_REF);
    EOKAS_EXPECT(strMod->exportedValues["take_ref2"]->func->params[0].cxxOrigin == SemaCxxOrigin::CONST_STD_STRING_REF);
    EOKAS_EXPECT(strMod->exportedValues["take_char_const"]->func->params[0].cxxOrigin == SemaCxxOrigin::CONST_CHAR_PTR);
    EOKAS_EXPECT(strMod->exportedValues["cstr_ret"]->type != nullptr);
    EOKAS_EXPECT(static_cast<SemaTypeFunc*>(strMod->exportedValues["cstr_ret"]->type)->ret->isString());

    SemaProgram writable;
    String writableError;
    EOKAS_EXPECT(!mapper.bindSource(&writable, "bad.charp", "void write(char* s);\n", writableError));
    EOKAS_EXPECT(writableError.contains("char*"));

    SemaProgram writableConstPtr;
    String writableConstPtrError;
    EOKAS_EXPECT(!mapper.bindSource(&writableConstPtr, "bad.charpc", "void write(char* const s);\n", writableConstPtrError));
    EOKAS_EXPECT(writableConstPtrError.contains("char*"));

    SemaProgram writableRef;
    String writableRefError;
    EOKAS_EXPECT(!mapper.bindSource(&writableRef, "bad.ref", "void write(std::string& s);\n", writableRefError));
    EOKAS_EXPECT(writableRefError.contains("std::string&"));

    SemaProgram ptrProg;
    const char* ptrHeader =
        "int32_t* get_i32p();\n"
        "void take_i32p(int32_t* p);\n"
        "void* get_voidp();\n"
        "const int32_t* get_const_i32p();\n";
    EOKAS_EXPECT(mapper.bindSource(&ptrProg, "cxx.ptr", ptrHeader, error));
    EOKAS_EXPECT(error.isEmpty());
    SemaModule* ptrMod = ptrProg.getModule("cxx.ptr");
    EOKAS_EXPECT(ptrMod != nullptr);
    EOKAS_EXPECT(ptrMod->exportedValues["get_i32p"]->func->retCxxOrigin == SemaCxxOrigin::C_PTR);
    EOKAS_EXPECT(ptrMod->exportedValues["get_i32p"]->func->ret->isRef());
    EOKAS_EXPECT(ptrMod->exportedValues["take_i32p"]->func->params[0].cxxOrigin == SemaCxxOrigin::C_PTR);
    EOKAS_EXPECT(ptrMod->exportedValues["get_voidp"]->func->retCxxOrigin == SemaCxxOrigin::VOID_PTR);
    EOKAS_EXPECT(ptrMod->exportedValues["get_voidp"]->func->ret->isRef());
    EOKAS_EXPECT(SemaTypeRegistry::describe(ptrMod->exportedValues["get_voidp"]->func->ret) == "Ref<U8>");
    EOKAS_EXPECT(ptrMod->exportedValues["get_const_i32p"]->func->retCxxOrigin == SemaCxxOrigin::C_CONST_PTR);
    EOKAS_EXPECT(ptrMod->exportedValues["get_const_i32p"]->func->ret->isRef());
    EOKAS_EXPECT(SemaTypeRegistry::describe(ptrMod->exportedValues["get_const_i32p"]->func->ret) == "Ref<I32>");
    return 0;
}

// Spec: C 语言互操作 / 调用与 lowering。
EOKAS_TEST_CASE(specCInteropCallCodegen) {
    SemaProgram program;
    CxxMapper mapper;
    String error;
    EOKAS_EXPECT(mapper.bindSource(
        &program,
        "stdio",
        "extern \"C\" {\n"
        "int32_t printf(const char* format, ...);\n"
        "}\n",
        error));

    Parser p;
    AstNodeModule* ast = p.parse(
        "module app.main {\n"
        "  import stdio;\n"
        "  func main(val args: Ref<String>) -> I32 {\n"
        "    printf(\"Hello\\n\");\n"
        "    return 0;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(ast != nullptr);

    program.entryModulePath = "app.main";
    SemaAnalyzer analyzer(&program);
    SemaModule* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->ok());

    CppBackend backend;
    String source = backend.generateProgram({ program.getModule("stdio"), module });
    EOKAS_EXPECT(backend.error().isEmpty());
    EOKAS_EXPECT(source.contains("extern \"C\""));
    EOKAS_EXPECT(source.contains("printf("));
    EOKAS_EXPECT(source.contains(".c_str()"));
    EOKAS_EXPECT(!source.contains("std::int32_t printf(") || source.contains("extern \"C\""));
    return 0;
}

EOKAS_TEST_CASE(specCInteropStringOrigins) {
    SemaProgram program;
    CxxMapper mapper;
    String error;
    EOKAS_EXPECT(mapper.bindSource(
        &program,
        "cxx.str",
        "const char* cstr_ret();\n"
        "std::string owned_ret();\n"
        "const std::string& ref_ret();\n"
        "void take_cstr(const char* s);\n"
        "void take_ref(const std::string& s);\n",
        error));

    Parser p;
    AstNodeModule* ast = p.parse(
        "module app.main {\n"
        "  import cxx.str;\n"
        "  func main(val args: Ref<String>) -> I32 {\n"
        "    take_cstr(\"a\");\n"
        "    take_ref(\"b\");\n"
        "    var x: String = cstr_ret();\n"
        "    var y: String = owned_ret();\n"
        "    var z: String = ref_ret();\n"
        "    return 0;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(ast != nullptr);

    program.entryModulePath = "app.main";
    SemaAnalyzer analyzer(&program);
    SemaModule* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->ok());

    CppBackend backend;
    String source = backend.generateProgram({ program.getModule("cxx.str"), module });
    EOKAS_EXPECT(backend.error().isEmpty());
    EOKAS_EXPECT(source.contains("take_cstr("));
    EOKAS_EXPECT(source.contains(".c_str()"));
    EOKAS_EXPECT(source.contains("take_ref(std::string("));
    EOKAS_EXPECT(source.contains("eokas_string_from_cstr(cstr_ret())"));
    EOKAS_EXPECT(source.contains("p ? std::string(p) : std::string()"));
    EOKAS_EXPECT(source.contains("owned_ret()"));
    EOKAS_EXPECT(source.contains("std::string(ref_ret())"));
    EOKAS_EXPECT(source.contains("const char* cstr_ret()"));
    EOKAS_EXPECT(source.contains("std::string owned_ret()"));
    EOKAS_EXPECT(source.contains("const std::string& ref_ret()"));
    EOKAS_EXPECT(source.contains("void take_ref(const std::string& s)"));
    return 0;
}

EOKAS_TEST_CASE(specCInteropCPtr) {
    SemaProgram program;
    CxxMapper mapper;
    String error;
    EOKAS_EXPECT(mapper.bindSource(
        &program,
        "c.ptr",
        "extern \"C\" {\n"
        "int32_t* get_i32p();\n"
        "void take_i32p(int32_t* p);\n"
        "void* get_voidp();\n"
        "}\n",
        error));
    EOKAS_EXPECT(error.isEmpty());

    Parser p;
    AstNodeModule* ast = p.parse(
        "module app.main {\n"
        "  import c.ptr;\n"
        "  func main(val args: Ref<String>) -> I32 {\n"
        "    val r: Ref<I32> = get_i32p();\n"
        "    take_i32p(r);\n"
        "    val v: Ref<U8> = get_voidp();\n"
        "    return 0;\n"
        "  }\n"
        "};\n");
    EOKAS_EXPECT(ast != nullptr);

    program.entryModulePath = "app.main";
    SemaAnalyzer analyzer(&program);
    SemaModule* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(module->ok());

    CppBackend backend;
    String source = backend.generateProgram({ program.getModule("c.ptr"), module });
    EOKAS_EXPECT(backend.error().isEmpty());
    EOKAS_EXPECT(source.contains("eokas_ref<"));
    EOKAS_EXPECT(source.contains("from_c("));
    EOKAS_EXPECT(source.contains(".raw"));
    EOKAS_EXPECT(!source.contains("eokas_ref<std::int32_t>*"));
    return 0;
}

EOKAS_TEST_CASE(specCxxCharAndWcharMap) {
    CxxMapper mapper;
    SemaProgram prog;
    String error;
    const char* header =
        "void take_char(char c);\n";
    EOKAS_EXPECT(mapper.bindSource(&prog, "cxx.ch", header, error));
    EOKAS_EXPECT(error.isEmpty());
    SemaModule* mod = prog.getModule("cxx.ch");
    SemaType* ch = static_cast<SemaTypeFunc*>(mod->exportedValues["take_char"]->type)->params[0];
    EOKAS_EXPECT(ch->getName() == "U8");
    EOKAS_EXPECT(!ch->isChar());

    SemaProgram badWchar;
    String badWcharError;
    EOKAS_EXPECT(!mapper.bindSource(&badWchar, "cxx.wchar", "void take_wchar(wchar_t w);\n", badWcharError));
    EOKAS_EXPECT(badWcharError.contains("wchar_t"));

    SemaProgram wcharPtr;
    String wcharPtrError;
    EOKAS_EXPECT(mapper.bindSource(&wcharPtr, "cxx.wcharp", "void take_wcharp(wchar_t* p);\n", wcharPtrError));
    EOKAS_EXPECT(wcharPtrError.isEmpty());
    SemaModule* wcharPtrMod = wcharPtr.getModule("cxx.wcharp");
    EOKAS_EXPECT(wcharPtrMod != nullptr);
    EOKAS_EXPECT(wcharPtrMod->exportedValues.find("take_wcharp") != wcharPtrMod->exportedValues.end());
    return 0;
}
