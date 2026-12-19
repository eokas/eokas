#include "ElangTestUtil.h"
#include "Base/IO.h"
#include "Base/Hom.h"
#include "Base/Json.h"
#include "Base/Process.h"

using namespace eokas;
using namespace eokas::elang_test;

static constexpr const char* kCompileSnippetCatalogRel =
    "Test/Test-Units/Cases/Elang/Fixtures/eokas.utests";
static constexpr const char* kCompileSnippetCatalogDeployed =
    "Cases/Elang/Fixtures/eokas.utests";

// Compiler snippet catalog for eokas.utests-related regressions (spec: package Tests/
// is only for .eokas integration tests; manifests and nested snippets live under Cases/).
static String compileSnippetCatalogRoot() {
    std::vector<String> candidates;
    String exeDir = File::basePath(Process::executingPath());
    if (!exeDir.isEmpty()) {
        candidates.push_back(File::combinePath(
            File::combinePath(File::combinePath(exeDir, ".."), ".."),
            kCompileSnippetCatalogRel));
        candidates.push_back(File::combinePath(
            File::combinePath(exeDir, "Test-Units"),
            kCompileSnippetCatalogDeployed));
    }
#ifdef EOKAS_ELANG_LIBRARY_DIR
    candidates.push_back(File::combinePath(
        File::combinePath(String(EOKAS_ELANG_LIBRARY_DIR), "../../../.."),
        kCompileSnippetCatalogRel));
#endif
    for (const String& root : candidates) {
        if (root.isEmpty())
            continue;
        String manifest = File::combinePath(root, "cases.negative.json");
        if (File::exists(manifest))
            return File::absolutePath(root);
    }
    return "";
}

// Kernel schema names (Equals, Compare, To*, ...) are injected without import.
static bool catalogSemaOk(const String& source)
{
    WithKernel run;
    return run.compileDemo(source.cstr());
}

static bool catalogSemaFail(const String& source)
{
    WithKernel run;
    return run.demoHasError(source.cstr());
}

static String catalogSemaDump(const String& source)
{
    WithKernel run;
    if (!run.loadKernel())
        return "failed to load eokas.kernel";
    Parser p;
    AstNodeModule* ast = p.parse(source.cstr());
    if (ast == nullptr)
        return p.error();
    SemaAnalyzer analyzer(&run.program);
    analyzer.analyze(ast);
    SemaModule* stored = run.program.getModule(ast->name);
    return stored != nullptr ? stored->diagnostics().dump() : String();
}

static bool runNegativeCase(
    const String& catalogRoot,
    const String& suite,
    const String& name,
    const String& relFile,
    const String& phase,
    const String& errorContains)
{
    String path = File::combinePath(
        File::combinePath(catalogRoot, "compile-negative"),
        relFile);
    String source;
    if (!File::readText(path, source)) {
        printf("  utests/%s/%s ... failed\n", suite.cstr(), name.cstr());
        printf("    missing snippet: %s\n", path.cstr());
        return false;
    }

    bool ok = false;
    if (phase == "parse") {
        ok = parseFail(source);
        if (!ok) {
            Parser p;
            p.parse(source.cstr());
            printf("  utests/%s/%s ... failed\n", suite.cstr(), name.cstr());
            printf("    expected parse failure\n");
            if (!p.error().isEmpty())
                printf("    %s\n", p.error().cstr());
            return false;
        }
    } else {
        ok = catalogSemaFail(source);
        if (!ok) {
            printf("  utests/%s/%s ... failed\n", suite.cstr(), name.cstr());
            printf("    expected sema failure\n");
            printf("    %s\n", catalogSemaDump(source).cstr());
            return false;
        }
        if (!errorContains.isEmpty()) {
            String dump = catalogSemaDump(source);
            if (!dump.contains(errorContains)) {
                printf("  utests/%s/%s ... failed\n", suite.cstr(), name.cstr());
                printf("    expected error containing: %s\n", errorContains.cstr());
                printf("    %s\n", dump.cstr());
                return false;
            }
        }
    }
    printf("  utests/%s/%s ... ok\n", suite.cstr(), name.cstr());
    return true;
}

static bool runPositiveCase(
    const String& catalogRoot,
    const String& suite,
    const String& name,
    const String& relFile,
    const String& phase,
    const String& contains)
{
    String path = File::combinePath(
        File::combinePath(catalogRoot, "compile-positive"),
        relFile);
    String source;
    if (!File::readText(path, source)) {
        printf("  utests/%s/%s ... failed\n", suite.cstr(), name.cstr());
        printf("    missing snippet: %s\n", path.cstr());
        return false;
    }

    if (phase == "codegen") {
        String out = codegen(source);
        if (out.isEmpty() || (!contains.isEmpty() && !out.contains(contains))) {
            printf("  utests/%s/%s ... failed\n", suite.cstr(), name.cstr());
            if (out.isEmpty()) {
                printf("    expected codegen, sema or backend failed\n");
                printf("    %s\n", catalogSemaDump(source).cstr());
            } else {
                printf("    expected generated source to contain: %s\n", contains.cstr());
            }
            return false;
        }
        printf("  utests/%s/%s ... ok\n", suite.cstr(), name.cstr());
        return true;
    }

    if (!catalogSemaOk(source)) {
        printf("  utests/%s/%s ... failed\n", suite.cstr(), name.cstr());
        printf("    expected sema success\n");
        printf("    %s\n", catalogSemaDump(source).cstr());
        return false;
    }
    printf("  utests/%s/%s ... ok\n", suite.cstr(), name.cstr());
    return true;
}

static int runManifest(
    const String& catalogRoot,
    const String& manifestRel,
    const char* banner,
    bool positive)
{
    String manifestPath = File::combinePath(catalogRoot, manifestRel);
    String jsonText;
    if (!File::readText(manifestPath, jsonText)) {
        printf("%s: missing %s\n", banner, manifestPath.cstr());
        return 1;
    }
    HomNode root = JSON::parse(jsonText);
    if (!root.isObject()) {
        printf("%s: invalid manifest root\n", banner);
        return 1;
    }
    HomNode casesNode = root.get("cases");
    if (!casesNode.isArray()) {
        printf("%s: missing cases array\n", banner);
        return 1;
    }

    printf("%s\n", banner);
    int failed = 0;
    int count = 0;
    casesNode.foreach([&](const HomNode& raw) {
        HomNode item = raw;
        count += 1;
        String suite = item.get("suite").asString();
        String name = item.get("name").asString();
        String file = item.get("file").asString();
        String phase = item.get("phase").asString();
        if (positive) {
            String contains = item.get("contains").asString();
            if (!runPositiveCase(catalogRoot, suite, name, file, phase, contains))
                failed += 1;
        } else {
            String errorContains = item.get("errorContains").asString();
            if (!runNegativeCase(catalogRoot, suite, name, file, phase, errorContains))
                failed += 1;
        }
    });
    printf("%s: %d failed, %d passed\n", banner, failed, count - failed);
    return failed;
}

EOKAS_TEST_CASE(utestsGenericsCatalog) {
    String catalogRoot = compileSnippetCatalogRoot();
    if (catalogRoot.isEmpty()) {
        printf("utestsGenericsCatalog: compile snippet catalog not found "
               "(expected %s)\n", kCompileSnippetCatalogRel);
        return 1;
    }
    int failed = 0;
    failed += runManifest(catalogRoot, "cases.negative.json", "eokas.utests (compile-negative)", false);
    failed += runManifest(catalogRoot, "cases.positive.json", "eokas.utests (compile-positive)", true);
    return failed == 0 ? 0 : 1;
}

EOKAS_TEST_CASE(utestsNegativeCatalog) {
    String catalogRoot = compileSnippetCatalogRoot();
    if (catalogRoot.isEmpty()) {
        printf("utestsNegativeCatalog: compile snippet catalog not found\n");
        return 1;
    }
    return runManifest(catalogRoot, "cases.negative.json", "eokas.utests (compile-negative)", false) == 0 ? 0 : 1;
}