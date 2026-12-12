#include "ElangTestUtil.h"
#include "Base/IO.h"
#include "Base/Hom.h"
#include "Base/Json.h"
#include "Base/Process.h"

using namespace eokas;
using namespace eokas::elang_test;

static String utestsPackageRoot() {
    std::vector<String> candidates;
#ifdef EOKAS_ELANG_LIBRARY_DIR
    candidates.push_back(
        File::combinePath(String(EOKAS_ELANG_LIBRARY_DIR), "../Projects/eokas.utests"));
#endif
    String exeDir = File::basePath(Process::executingPath());
    if (!exeDir.isEmpty()) {
        candidates.push_back(File::combinePath(
            File::combinePath(File::combinePath(exeDir, "Elang"), "Projects"), "eokas.utests"));
        candidates.push_back(File::combinePath(
            File::combinePath(
                File::combinePath(File::combinePath(exeDir, "Modules"), "Runtime"),
                "Elang"),
            "Projects/eokas.utests"));
    }
    for (const String& root : candidates) {
        if (root.isEmpty())
            continue;
        String manifest = File::combinePath(File::combinePath(root, "Tests"), "cases.negative.json");
        if (File::exists(manifest))
            return File::absolutePath(root);
    }
    return "";
}

static bool runNegativeCase(
    const String& utestsRoot,
    const String& suite,
    const String& name,
    const String& relFile,
    const String& phase,
    const String& errorContains)
{
    String path = File::combinePath(
        File::combinePath(utestsRoot, "Tests/compile-negative"),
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
        ok = semaFail(source);
        if (!ok) {
            printf("  utests/%s/%s ... failed\n", suite.cstr(), name.cstr());
            printf("    expected sema failure\n");
            printf("    %s\n", semaDump(source).cstr());
            return false;
        }
        if (!errorContains.isEmpty()) {
            String dump = semaDump(source);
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

EOKAS_TEST_CASE(utestsNegativeCatalog) {
    String utestsRoot = utestsPackageRoot();
    if (utestsRoot.isEmpty()) {
        printf("utestsNegativeCatalog: eokas.utests package not found\n");
        return 1;
    }
    String manifestPath = File::combinePath(File::combinePath(utestsRoot, "Tests"), "cases.negative.json");
    String jsonText;
    if (!File::readText(manifestPath, jsonText)) {
        printf("utestsNegativeCatalog: missing %s\n", manifestPath.cstr());
        return 1;
    }
    HomNode root = JSON::parse(jsonText);
    if (!root.isObject()) {
        printf("utestsNegativeCatalog: invalid manifest root\n");
        return 1;
    }
    HomNode casesNode = root.get("cases");
    if (!casesNode.isArray()) {
        printf("utestsNegativeCatalog: missing cases array\n");
        return 1;
    }

    printf("eokas.utests (compile-negative)\n");
    int failed = 0;
    int count = 0;
    casesNode.foreach([&](const HomNode& raw) {
        HomNode item = raw;
        count += 1;
        String suite = item.get("suite").asString();
        String name = item.get("name").asString();
        String file = item.get("file").asString();
        String phase = item.get("phase").asString();
        String errorContains = item.get("errorContains").asString();
        if (!runNegativeCase(utestsRoot, suite, name, file, phase, errorContains))
            failed += 1;
    });
    printf("eokas.utests (compile-negative): %d failed, %d passed\n", failed, count - failed);
    return failed == 0 ? 0 : 1;
}