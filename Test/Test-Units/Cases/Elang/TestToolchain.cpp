#include "ElangTestUtil.h"

using namespace eokas;
using namespace eokas::elang_test;

// Spec: 工具链 / 包管理 — eokas.pkg JSON：name、eokas/native、target.kind。
EOKAS_TEST_CASE(specToolchainPackage) {
    const char* json =
        "{"
        "  \"name\": \"run-pkg\","
        "  \"version\": \"0.1.0\","
        "  \"eokas\": { \"engine\": \"eokas@01\", \"modules\": [\"app.main\"] },"
        "  \"target\": { \"name\": \"run-pkg\", \"kind\": \"executable\" }"
        "}";
    PackageManifest pkg;
    EOKAS_EXPECT(PackageManifest::loadJson(json, pkg));
    EOKAS_EXPECT(pkg.name == "run-pkg");
    EOKAS_EXPECT(pkg.hasEokas());
    EOKAS_EXPECT(!pkg.hasNative());
    EOKAS_EXPECT(pkg.eokas.engine == "eokas@01");
    EOKAS_EXPECT(pkg.eokas.source == "./Source/");
    EOKAS_EXPECT(pkg.eokas.modules.size() == 1);
    EOKAS_EXPECT(pkg.eokas.modules[0] == "app.main");
    EOKAS_EXPECT(pkg.isExecutable());
    EOKAS_EXPECT(pkg.artifactName() == "run-pkg");

    PackageManifest staticLib;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{\"name\":\"math-lib\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"modules\":[\"eokas.math\"]},"
        "\"target\":{\"kind\":\"static\"}}",
        staticLib));
    EOKAS_EXPECT(!staticLib.isExecutable());
    EOKAS_EXPECT(staticLib.target.kind == PackageTargetKind::Static);
    EOKAS_EXPECT(staticLib.artifactName() == "math-lib");

    PackageManifest dynamicLib;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"modules\":[\"eokas.math\"]},"
        "\"target\":{\"name\":\"math\",\"kind\":\"dynamic\"}}",
        dynamicLib));
    EOKAS_EXPECT(dynamicLib.target.kind == PackageTargetKind::Dynamic);
    EOKAS_EXPECT(dynamicLib.artifactName() == "math");

    PackageManifest badKind;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"modules\":[\"eokas.math\"]},"
        "\"target\":{\"kind\":\"dll\"}}",
        badKind));
    EOKAS_EXPECT(badKind.error.contains("target.kind"));

    PackageManifest extraFields;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"modules\":[\"app.main\"]},"
        "\"lib\":{},\"bins\":[{\"name\":\"x\",\"module\":\"app.main\"}],"
        "\"target\":{\"kind\":\"executable\",\"path\":\"Source/main.eokas\",\"module\":\"app.main\"}}",
        extraFields));
    EOKAS_EXPECT(extraFields.isExecutable());

    PackageManifest missingTarget;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"modules\":[\"app.main\"]}}",
        missingTarget));
    EOKAS_EXPECT(missingTarget.error.contains("target"));

    PackageManifest missingKind;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"modules\":[\"app.main\"]},"
        "\"target\":{\"name\":\"x\"}}",
        missingKind));
    EOKAS_EXPECT(missingKind.error.contains("target.kind"));

    PackageManifest nestedPackage;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"package\":{\"name\":\"x\",\"version\":\"0.1.0\"},"
        "\"eokas\":{\"engine\":\"eokas@01\",\"modules\":[\"app.main\"]},"
        "\"target\":{\"kind\":\"executable\"}}",
        nestedPackage));
    EOKAS_EXPECT(nestedPackage.error.contains("name"));

    PackageManifest badName;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"Elang\",\"version\":\"1.0.0\","
        "\"native\":{\"engine\":\"cxx@17\",\"modules\":{}},"
        "\"target\":{\"kind\":\"executable\"}}",
        badName));
    EOKAS_EXPECT(badName.error.contains("name"));

    PackageManifest missingEngineSection;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\",\"target\":{\"kind\":\"static\"}}",
        missingEngineSection));
    EOKAS_EXPECT(missingEngineSection.error.contains("eokas") || missingEngineSection.error.contains("native"));

    PackageManifest badEokasEngine;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"Eokas@01\",\"modules\":[\"app.main\"]},"
        "\"target\":{\"kind\":\"executable\"}}",
        badEokasEngine));
    EOKAS_EXPECT(badEokasEngine.error.contains("eokas@"));

    PackageManifest unsupportedEokas;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@02\",\"modules\":[\"app.main\"]},"
        "\"target\":{\"kind\":\"executable\"}}",
        unsupportedEokas));
    EOKAS_EXPECT(unsupportedEokas.error.contains("does not support"));

    PackageManifest mixedPkg;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{"
        "  \"name\": \"eokas.kernel\","
        "  \"version\": \"1.0.0\","
        "  \"eokas\": { \"engine\": \"eokas@01\", \"modules\": [\"eokas.kernel\"] },"
        "  \"native\": { \"engine\": \"cxx@17\", \"modules\": { \"eokas.kernel.native\": \"eokas.kernel.native.hpp\" } },"
        "  \"target\": { \"kind\": \"static\" }"
        "}",
        mixedPkg));
    EOKAS_EXPECT(mixedPkg.isMixed());
    EOKAS_EXPECT(mixedPkg.hasModule("eokas.kernel"));
    EOKAS_EXPECT(mixedPkg.hasModule("eokas.kernel.native"));
    EOKAS_EXPECT(mixedPkg.cxxYear() == "17");
    EOKAS_EXPECT(mixedPkg.native.modules["eokas.kernel.native"] == "eokas.kernel.native.hpp");

    PackageManifest nativePkg;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{"
        "  \"name\": \"cxx.math\","
        "  \"version\": \"0.1.0\","
        "  \"native\": { \"engine\": \"cxx@17\", \"modules\": { \"cxx.math\": \"cxx.math.hpp\" } },"
        "  \"target\": { \"kind\": \"static\" }"
        "}",
        nativePkg));
    EOKAS_EXPECT(nativePkg.hasNative());
    EOKAS_EXPECT(nativePkg.native.source == "./Native/");
    EOKAS_EXPECT(!nativePkg.hasEokas());
    EOKAS_EXPECT(nativePkg.cxxYear() == "17");
    EOKAS_EXPECT(nativePkg.native.modules.size() == 1);
    EOKAS_EXPECT(nativePkg.target.kind == PackageTargetKind::Static);
    EOKAS_EXPECT(nativePkg.isLibrary());
    EOKAS_EXPECT(!nativePkg.isExecutable());

    PackageManifest cxx20;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{"
        "  \"name\": \"x\","
        "  \"version\": \"0.1.0\","
        "  \"native\": { \"engine\": \"cxx@20\", \"modules\": { \"x\": \"x.hpp\" } },"
        "  \"target\": { \"kind\": \"dynamic\" }"
        "}",
        cxx20));
    EOKAS_EXPECT(cxx20.native.engine == "cxx@20");
    EOKAS_EXPECT(cxx20.target.kind == PackageTargetKind::Dynamic);
    EOKAS_EXPECT(cxx20.isLibrary());

    PackageManifest badCxxEngine;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"native\":{\"engine\":\"C++@17\",\"modules\":{\"x\":\"x.hpp\"}},"
        "\"target\":{\"kind\":\"static\"}}",
        badCxxEngine));
    EOKAS_EXPECT(badCxxEngine.error.contains("cxx@"));

    PackageManifest sourceHeader;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"native\":{\"engine\":\"cxx@17\",\"modules\":{\"x\":\"Source/x.hpp\"}},"
        "\"target\":{\"kind\":\"static\"}}",
        sourceHeader));
    EOKAS_EXPECT(sourceHeader.error.contains("native source"));

    PackageManifest nativePrefixHeader;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"native\":{\"engine\":\"cxx@17\",\"modules\":{\"x\":\"Native/x.hpp\"}},"
        "\"target\":{\"kind\":\"static\"}}",
        nativePrefixHeader));
    EOKAS_EXPECT(nativePrefixHeader.error.contains("native source"));

    PackageManifest badEokasSource;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"source\":\"/abs\",\"modules\":[\"app.main\"]},"
        "\"target\":{\"kind\":\"executable\"}}",
        badEokasSource));
    EOKAS_EXPECT(badEokasSource.error.contains("eokas.source"));

    PackageManifest customEokasSource;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"source\":\"./Lang/\",\"modules\":[\"app.main\"]},"
        "\"target\":{\"kind\":\"executable\"}}",
        customEokasSource));
    EOKAS_EXPECT(customEokasSource.eokas.source == "./Lang/");

    PackageManifest badNativeSource;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"native\":{\"engine\":\"cxx@17\",\"source\":\"../out\",\"modules\":{}},"
        "\"target\":{\"kind\":\"static\"}}",
        badNativeSource));
    EOKAS_EXPECT(badNativeSource.error.contains("native.source"));

    PackageManifest nativeHeaderBasename;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"native\":{\"engine\":\"cxx@17\",\"modules\":{\"cxx.math\":\"math.hpp\"}},"
        "\"target\":{\"kind\":\"static\"}}",
        nativeHeaderBasename));
    EOKAS_EXPECT(nativeHeaderBasename.error.contains("native.modules"));

    PackageManifest nativeExecutable;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{"
        "  \"name\": \"elang\","
        "  \"version\": \"1.0.0\","
        "  \"native\": { \"engine\": \"cxx@17\", \"modules\": {} },"
        "  \"dependencies\": { \"eokas.base\": { \"path\": \"../Base\" } },"
        "  \"target\": { \"name\": \"Elang\", \"kind\": \"executable\" }"
        "}",
        nativeExecutable));
    EOKAS_EXPECT(nativeExecutable.hasNative());
    EOKAS_EXPECT(nativeExecutable.isExecutable());
    EOKAS_EXPECT(!nativeExecutable.isLibrary());
    EOKAS_EXPECT(nativeExecutable.artifactName() == "Elang");
    EOKAS_EXPECT(nativeExecutable.dependencies.size() == 1);
    EOKAS_EXPECT(nativeExecutable.dependencies[0].name == "eokas.base");
    EOKAS_EXPECT(nativeExecutable.dependencies[0].path == "../Base");

    PackageManifest nativeMissingModules;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{"
        "  \"name\": \"x\","
        "  \"version\": \"0.1.0\","
        "  \"native\": { \"engine\": \"cxx@14\" },"
        "  \"target\": { \"kind\": \"static\" }"
        "}",
        nativeMissingModules));
    EOKAS_EXPECT(nativeMissingModules.error.contains("native.modules"));

    PackageManifest badEokasSlash;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"modules\":[\"app/main\"]},"
        "\"target\":{\"kind\":\"executable\"}}",
        badEokasSlash));
    EOKAS_EXPECT(badEokasSlash.error.contains("ModulePath"));

    PackageManifest badEokasDots;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"modules\":[\"app..main\"]},"
        "\"target\":{\"kind\":\"executable\"}}",
        badEokasDots));
    EOKAS_EXPECT(badEokasDots.error.contains("ModulePath"));

    PackageManifest badNativeKey;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"native\":{\"engine\":\"cxx@17\",\"modules\":{\"app::lib\":\"x.hpp\"}},"
        "\"target\":{\"kind\":\"static\"}}",
        badNativeKey));
    EOKAS_EXPECT(badNativeKey.error.contains("ModulePath"));

    PackageManifest devDeps;
    EOKAS_EXPECT(PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"modules\":[\"app.main\"]},"
        "\"devDependencies\":{\"eokas.test\":{\"path\":\"../eokas.test\"}},"
        "\"target\":{\"kind\":\"executable\"}}",
        devDeps));
    EOKAS_EXPECT(devDeps.devDependencies.size() == 1);
    EOKAS_EXPECT(devDeps.devDependencies[0].name == "eokas.test");
    EOKAS_EXPECT(devDeps.devDependencies[0].path == "../eokas.test");
    EOKAS_EXPECT(devDeps.dependencies.empty());

    PackageManifest devVersion;
    EOKAS_EXPECT(!PackageManifest::loadJson(
        "{\"name\":\"x\",\"version\":\"0.1.0\","
        "\"eokas\":{\"engine\":\"eokas@01\",\"modules\":[\"app.main\"]},"
        "\"devDependencies\":{\"eokas.test\":\"^1.0.0\"},"
        "\"target\":{\"kind\":\"executable\"}}",
        devVersion));
    EOKAS_EXPECT(devVersion.error.contains("version constraint"));

    PackageLock lock;
    EOKAS_EXPECT(PackageLock::loadJson(
        "{\"lockVersion\":1,\"packages\":[{\"name\":\"foo\",\"version\":\"1.0.0\",\"source\":{\"path\":\"../foo\"}}]}",
        lock));
    EOKAS_EXPECT(lock.lockVersion == 1);
    EOKAS_EXPECT(lock.packages.size() == 1);
    EOKAS_EXPECT(lock.packages[0].name == "foo");
    EOKAS_EXPECT(lock.packages[0].version == "1.0.0");
    EOKAS_EXPECT(lock.packages[0].path == "../foo");
    return 0;
}

// Spec: 工具链 / 运行 — 入口函数 main(val args: Heap<String>) -> I32。
EOKAS_TEST_CASE(specToolchainEntry) {
    const char* okSrc =
        "module app.main {\n"
        "  func main(val args: Heap<String>) -> I32 {\n"
        "    return 0;\n"
        "  }\n"
        "};\n";

    Parser p;
    AstNodeModule* ast = p.parse(okSrc);
    EOKAS_EXPECT(ast != nullptr);

    SemaProgram program;
    program.entryModulePath = "app.main";
    SemaAnalyzer analyzer(&program);
    SemaModule* module = analyzer.analyze(ast);
    EOKAS_EXPECT(module != nullptr);
    EOKAS_EXPECT(moduleHasEntry(module));

    CppBackend backend;
    String source = backend.generate(module);
    EOKAS_EXPECT(backend.error().isEmpty());
    EOKAS_EXPECT(source.contains("eokas_entry"));
    EOKAS_EXPECT(source.contains("for (int i = 1; i < argc; ++i)"));
    EOKAS_EXPECT(source.contains("eokas_heap_make<std::string>"));
    EOKAS_EXPECT(source.contains("eokas_heap_drop(args)"));
    EOKAS_EXPECT(!source.contains("int main(int argc, char** argv) {\n    return 0;"));
    return 0;
}

EOKAS_TEST_CASE(specToolchainEntryRejects) {
    auto expectReject = [](const char* src) -> bool {
        Parser p;
        AstNodeModule* ast = p.parse(src);
        if (ast == nullptr)
            return false;
        SemaProgram program;
        program.entryModulePath = ast->name;
        SemaAnalyzer analyzer(&program);
        SemaModule* module = analyzer.analyze(ast);
        if (module != nullptr && moduleHasEntry(module))
            return false;
        SemaModule* stored = program.getModule(ast->name);
        return stored != nullptr && (stored->diagnostics().hasErrors() || !moduleHasEntry(stored));
    };

    EOKAS_EXPECT(expectReject(
        "module app.main {\n"
        "  func main() -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(expectReject(
        "module app.main {\n"
        "  func main(var args: Heap<String>) -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(expectReject(
        "module app.main {\n"
        "  func main(val xs: Heap<String>) -> I32 { return 0; }\n"
        "};\n"));
    EOKAS_EXPECT(expectReject(
        "module app.main {\n"
        "  func main(val args: Heap<String>) -> void { }\n"
        "};\n"));
    EOKAS_EXPECT(expectReject(
        "module app.main {\n"
        "  func other(val args: Heap<String>) -> I32 { return 0; }\n"
        "};\n"));
    return 0;
}
