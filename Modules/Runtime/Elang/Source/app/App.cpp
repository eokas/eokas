#include "App.h"
#include "../compiler/Parser.h"
#include "../sema/SemaAnalyzer.h"
#include "../cpp/CppBackend.h"
#include "../pkg/Package.h"
#include "../pkg/CxxMapper.h"

using namespace eokas;

#include <stdio.h>
#include <functional>
#include <set>
#include <map>
#include <cstdlib>
#include <algorithm>
#include <memory>
#include <vector>

static void about(void);
static void help(void);
static String readTextFile(String& filePath);
static int fail(const String& message);
static String shellQuote(const String& value);
struct CHeaderRef
{
    String modulePath = "";
    String headerPath = "";
};

static void collectEokasFiles(const String& dir, std::vector<String>& out);
static String findKernelPackageRoot();
static bool compileToCpp(
    const std::vector<String>& files,
    const String& entryModule,
    bool requireEntry,
    const std::vector<CHeaderRef>& cHeaders,
    String& cppOut,
    String& error);
static String findHostCxx();
static bool compileCxxFiles(
    const std::vector<String>& cxxFiles,
    const String& pkgRoot,
    const String& outDir,
    PackageTargetKind kind,
    const String& lang,
    const std::vector<String>& includeDirs,
    std::vector<String>& objs,
    String& error);
static bool hostCompile(
    const String& compiler,
    const String& cppPath,
    const String& exePath,
    const std::vector<String>& extra,
    String& error);
static int spawnProgram(const String& exePath, const std::vector<String>& args);
static int runFile(const String& file, bool spawn, const std::vector<String>& args);
static int buildPackage(bool release, bool spawn, const std::vector<String>& args);

int main(int argc, char** argv) {
    cli::Command program(argv[0]);
    int exitCode = 0;

    program.action([&](const cli::Command& cmd) -> void {
        about();
    });

    program.subCommand("help", "")
        .action([&](const cli::Command& cmd) -> void {
            help();
        });

    program.subCommand("compile", "")
        .option("--file,-f", "", "")
        .action([&](const cli::Command& cmd) -> void {
            auto file = cmd.fetchValue("--file").string();
            if (file.isEmpty())
                throw std::invalid_argument("The argument 'file' is empty.");

            printf("=> Source file: %s\n", file.cstr());
            exitCode = runFile(file, false, {});
        });

    program.subCommand("run", "")
        .option("--file,-f", "", "")
        .option("--release", "", "")
        .action([&](const cli::Command& cmd) -> void {
            auto file = cmd.fetchValue("--file").string();
            bool release = cmd.fetchValue("--release").string() == "true";
            const std::vector<String>& args = cmd.remaining();

            if (!file.isEmpty()) {
                if (!File::exists(file))
                    throw std::invalid_argument(
                        String::format("The source file '%s' is not found.", file.cstr()).cstr());
                printf("=> Source file: %s\n", file.cstr());
                exitCode = runFile(file, true, args);
                return;
            }

            exitCode = buildPackage(release, true, args);
        });

    program.subCommand("build", "")
        .option("--release", "", "")
        .action([&](const cli::Command& cmd) -> void {
            bool release = cmd.fetchValue("--release").string() == "true";
            exitCode = buildPackage(release, false, {});
        });

    try {
        program.exec(argc, argv);
        return exitCode;
    }
    catch (const std::exception& e) {
        printf("\033[31mERROR: %s\033[0m\n", e.what());
        return -1;
    }
}

static int fail(const String& message) {
    printf("\033[31mERROR: %s\033[0m\n", message.cstr());
    return 1;
}

static String commandArg(const String& value) {
    if (value.contains(" ") || value.contains("\t"))
        return shellQuote(value);
    return value;
}

static String shellQuote(const String& value) {
    String escaped = "\"";
    const char* p = value.cstr();
    for (size_t i = 0; p != nullptr && p[i] != '\0'; i++) {
        if (p[i] == '"')
            escaped += "\\\"";
        else
            escaped += String::format("%c", p[i]);
    }
    escaped += "\"";
    return escaped;
}

static void collectSourceFiles(const String& dir, const char* ext, std::vector<String>& out) {
    if (!File::isFolder(dir))
        return;

    StringList files = File::listFileNames(dir, [ext](const String& name) {
        return name.endsWith(ext);
    });
    for (const String& name : files) {
        String path = File::combinePath(dir, name);
        if (File::isFile(path))
            out.push_back(File::absolutePath(path));
    }

    StringList folders = File::listFolderNames(dir);
    for (const String& name : folders)
        collectSourceFiles(File::combinePath(dir, name), ext, out);
}

static void collectEokasFiles(const String& dir, std::vector<String>& out) {
    collectSourceFiles(dir, ".eokas", out);
}

static bool vectorContains(const std::vector<String>& items, const String& value) {
    for (const String& item : items) {
        if (item == value)
            return true;
    }
    return false;
}

static bool collectDeclaredEokasModules(
    const std::vector<String>& files,
    std::vector<String>& modules,
    String& error)
{
    modules.clear();
    for (const String& filePath : files) {
        String source = readTextFile(filePath);
        Parser parser;
        std::vector<AstNodeModule*> mods = parser.parseAll(source.cstr());
        if (mods.empty()) {
            error = parser.error().isEmpty()
                ? String::format("failed to parse '%s'.", filePath.cstr())
                : parser.error();
            return false;
        }
        for (AstNodeModule* mod : mods) {
            if (mod == nullptr || mod->name.isEmpty())
                continue;
            if (!vectorContains(modules, mod->name))
                modules.push_back(mod->name);
        }
    }
    return true;
}

static bool validateEokasSourceLayout(
    const String& sourceDir,
    const std::vector<String>& files,
    String& error)
{
    String absSource = File::absolutePath(sourceDir);
    if (absSource.endsWith("/") || absSource.endsWith("\\"))
        absSource = absSource.substr(0, absSource.length() - 1);

    for (const String& filePath : files) {
        String parent = File::basePath(filePath);
        if (File::absolutePath(parent) != absSource) {
            error = String::format(
                "Source/ must be flat; nested file '%s' is not allowed.",
                filePath.cstr());
            return false;
        }
        String baseName = File::fileName(filePath);
        if (!baseName.endsWith(".eokas")) {
            error = String::format(
                "Source/ may only contain .eokas files; found '%s'.",
                baseName.cstr());
            return false;
        }
        String stem = File::fileNameWithoutExtension(filePath);
        if (!Parser::isValidModulePath(stem)) {
            error = String::format(
                "Source/%s: file name (without .eokas) must be a valid ModulePath.",
                baseName.cstr());
            return false;
        }
    }
    return true;
}

static bool validateEokasModules(
    const PackageManifest& pkg,
    const String& sourceDir,
    const std::vector<String>& files,
    String& error)
{
    if (!pkg.hasEokas())
        return true;

    if (!validateEokasSourceLayout(sourceDir, files, error))
        return false;

    std::vector<String> found;
    if (!collectDeclaredEokasModules(files, found, error))
        return false;

    for (const String& name : found) {
        if (!vectorContains(pkg.eokas.modules, name)) {
            error = String::format(
                "Source/ module '%s' is not listed in eokas.modules.",
                name.cstr());
            return false;
        }
    }
    for (const String& name : pkg.eokas.modules) {
        if (!vectorContains(found, name)) {
            error = String::format(
                "eokas.modules lists '%s' but Source/ has no such module.",
                name.cstr());
            return false;
        }
    }
    return true;
}

static bool isNativePlatformDirName(const String& name) {
    return name == "Windows" || name == "macOS" || name == "Linux" ||
        name == "iOS" || name == "Android";
}

static String hostNativePlatform() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    return "Windows";
#elif _EOKAS_OS == _EOKAS_OS_MACOS
    return "macOS";
#elif _EOKAS_OS == _EOKAS_OS_IOS
    return "iOS";
#elif _EOKAS_OS == _EOKAS_OS_ANDROID
    return "Android";
#else
    return "Linux";
#endif
}

static void collectNativeFilesRecursive(const String& dir, bool skipPlatformDirs, std::vector<String>& out) {
    if (!File::isFolder(dir))
        return;

    auto addExt = [&](const char* ext) {
        StringList files = File::listFileNames(dir, [ext](const String& name) {
            return name.endsWith(ext);
        });
        for (const String& name : files) {
            String path = File::combinePath(dir, name);
            if (File::isFile(path))
                out.push_back(File::absolutePath(path));
        }
    };
    addExt(".cpp");
    addExt(".cc");
    addExt(".cxx");
    addExt(".c");

    StringList folders = File::listFolderNames(dir);
    for (const String& name : folders) {
        if (skipPlatformDirs && isNativePlatformDirName(name))
            continue;
        collectNativeFilesRecursive(File::combinePath(dir, name), false, out);
    }
}

static void collectPackageNativeFiles(const String& pkgRoot, std::vector<String>& out) {
    String nativeRoot = File::combinePath(pkgRoot, "Native");
    collectNativeFilesRecursive(nativeRoot, true, out);
    collectNativeFilesRecursive(File::combinePath(nativeRoot, hostNativePlatform()), false, out);
}

static const char* KERNEL_MODULE_PATH = "eokas.kernel";

static String findLibraryPackageRoot(const char* packageName) {
    std::vector<String> candidates;
#ifdef EOKAS_ELANG_LIBRARY_DIR
    candidates.push_back(File::combinePath(String(EOKAS_ELANG_LIBRARY_DIR), packageName));
#endif
    String exeDir = File::basePath(Process::executingPath());
    if (!exeDir.isEmpty())
        candidates.push_back(File::combinePath(File::combinePath(exeDir, "Library"), packageName));

    for (const String& root : candidates) {
        if (root.isEmpty())
            continue;
        if (File::exists(File::combinePath(root, "eokas.pkg")))
            return root;
    }
    return "";
}

static String findKernelPackageRoot() {
    return findLibraryPackageRoot("eokas.kernel");
}

static bool hasCHeader(const std::vector<CHeaderRef>& headers, const String& modulePath) {
    for (const CHeaderRef& header : headers) {
        if (header.modulePath == modulePath)
            return true;
    }
    return false;
}

static bool appendCxxPackageHeaders(
    const String& pkgRoot,
    const PackageManifest& pkg,
    std::vector<CHeaderRef>& out,
    String& error)
{
    for (const auto& kv : pkg.native.modules) {
        if (hasCHeader(out, kv.first))
            continue;
        CHeaderRef header;
        header.modulePath = kv.first;
        header.headerPath = pkg.nativeHeaderPath(pkgRoot, kv.second);
        if (!File::exists(header.headerPath)) {
            error = String::format(
                "native module '%s' header '%s' is not found.",
                kv.first.cstr(), header.headerPath.cstr());
            return false;
        }
        out.push_back(header);
    }
    return true;
}

static bool collectCxxHeadersFromPackageDeps(
    const String& pkgRoot,
    std::vector<CHeaderRef>& out,
    String& error)
{
    PackageManifest pkg;
    if (!PackageManifest::loadFile(File::combinePath(pkgRoot, "eokas.pkg"), pkg)) {
        error = pkg.error;
        return false;
    }
    if (pkg.hasNative() && !appendCxxPackageHeaders(pkgRoot, pkg, out, error))
        return false;
    for (const PackageDep& dep : pkg.dependencies) {
        String depRoot = File::absolutePath(File::combinePath(pkgRoot, dep.path));
        String depPkgPath = File::combinePath(depRoot, "eokas.pkg");
        if (!File::exists(depPkgPath)) {
            error = String::format(
                "dependency '%s' path '%s' is not a package root (missing eokas.pkg).",
                dep.name.cstr(), dep.path.cstr());
            return false;
        }
        PackageManifest depPkg;
        if (!PackageManifest::loadFile(depPkgPath, depPkg)) {
            error = String::format("dependency '%s': %s", dep.name.cstr(), depPkg.error.cstr());
            return false;
        }
        if (!depPkg.hasNative())
            continue;
        if (!appendCxxPackageHeaders(depRoot, depPkg, out, error))
            return false;
    }
    return true;
}

static bool compileToCpp(
    const std::vector<String>& files,
    const String& entryModule,
    bool requireEntry,
    const std::vector<CHeaderRef>& cHeaders,
    String& cppOut,
    String& error)
{
    cppOut = "";
    error = "";

    std::vector<std::unique_ptr<Parser>> parsers;
    std::map<String, std::vector<AstNodeModule*>> moduleFragments;
    std::map<String, std::vector<AstNodeModule*>> fileModules;

    std::vector<String> filesToParse = files;
    String kernelRoot = findKernelPackageRoot();
    if (kernelRoot.isEmpty()) {
        error = "failed to locate the eokas.kernel package (Library/eokas.kernel).";
        return false;
    }
    std::vector<String> kernelFiles;
    collectEokasFiles(File::combinePath(kernelRoot, "Source"), kernelFiles);
    if (kernelFiles.empty()) {
        error = "eokas.kernel package has no Source/*.eokas files.";
        return false;
    }
    for (size_t i = 0; i < kernelFiles.size(); i++) {
        const String& kf = kernelFiles[kernelFiles.size() - 1 - i];
        if (std::find(filesToParse.begin(), filesToParse.end(), kf) == filesToParse.end())
            filesToParse.insert(filesToParse.begin(), kf);
    }

    std::set<String> parsedFiles;

    for (size_t index = 0; index < filesToParse.size(); index++) {
        String filePath = filesToParse[index];
        if (parsedFiles.find(filePath) != parsedFiles.end())
            continue;
        parsedFiles.insert(filePath);

        String source = readTextFile(filePath);
        parsers.push_back(std::make_unique<Parser>());
        Parser& parser = *parsers.back();
        std::vector<AstNodeModule*> mods = parser.parseAll(source.cstr());
        if (mods.empty()) {
            error = parser.error().isEmpty()
                ? String::format("failed to parse '%s'.", filePath.cstr())
                : parser.error();
            return false;
        }

        fileModules[filePath] = mods;
        for (AstNodeModule* node : mods) {
            moduleFragments[node->name].push_back(node);
            if (node->imports.empty())
                continue;

            String fileHome = File::basePath(filePath);
            for (auto& item : node->imports) {
                String targetPath = item.second->target;
                if (!targetPath.startsWith("."))
                    continue;
                targetPath = File::absolutePath(File::combinePath(fileHome, targetPath));
                auto iter = std::find(filesToParse.begin(), filesToParse.end(), targetPath);
                if (iter == filesToParse.end())
                    filesToParse.push_back(targetPath);
            }
        }
    }

    if (moduleFragments.empty()) {
        error = "no modules were parsed.";
        return false;
    }

    std::vector<String> moduleOrder;
    std::set<String> scheduled;
    std::function<void(const String&)> scheduleModule = [&](const String& path) {
        if (scheduled.find(path) != scheduled.end())
            return;
        auto fragIt = moduleFragments.find(path);
        if (fragIt == moduleFragments.end())
            return;
        for (AstNodeModule* m : fragIt->second) {
            for (auto& imp : m->imports)
                scheduleModule(imp.second->target);
        }
        moduleOrder.push_back(path);
        scheduled.insert(path);
    };
    for (auto& kv : moduleFragments)
        scheduleModule(kv.first);

    String entryName = entryModule;
    if (entryName.isEmpty() && !files.empty()) {
        auto entryIter = fileModules.find(files.front());
        if (entryIter != fileModules.end() && !entryIter->second.empty())
            entryName = entryIter->second.front()->name;
    }
    if (entryName.isEmpty())
        entryName = "<main>";

    SemaProgram program;
    if (requireEntry)
        program.entryModulePath = entryName;

    auto analyzeFragments = [&](const String& modPath) {
        auto fragIt = moduleFragments.find(modPath);
        if (fragIt == moduleFragments.end())
            return;
        std::vector<AstNodeModule*>& frags = fragIt->second;
        for (size_t i = 0; i < frags.size(); i++) {
            SemaAnalyzer analyzer(&program);
            analyzer.analyze(frags[i], i > 0);
        }
    };

    std::vector<CHeaderRef> headers;
    if (!collectCxxHeadersFromPackageDeps(kernelRoot, headers, error))
        return false;
    for (const CHeaderRef& header : cHeaders) {
        if (!hasCHeader(headers, header.modulePath))
            headers.push_back(header);
    }

    CxxMapper mapper;
    std::vector<SemaModule*> cModules;
    for (const CHeaderRef& header : headers) {
        if (!mapper.bindFile(&program, header.modulePath, header.headerPath, error))
            return false;
        SemaModule* cmod = program.getModule(header.modulePath);
        if (cmod != nullptr)
            cModules.push_back(cmod);
    }

    analyzeFragments(KERNEL_MODULE_PATH);
    SemaModule* kernelMod = program.getModule(KERNEL_MODULE_PATH);
    if (kernelMod == nullptr || !kernelMod->ok()) {
        error = kernelMod != nullptr
            ? kernelMod->diagnostics().dump()
            : String("eokas.kernel module was not analyzed.");
        return false;
    }
    String bindError;
    if (!program.builtins().bindFromKernel(kernelMod, bindError)) {
        error = bindError;
        return false;
    }

    for (const String& modPath : moduleOrder) {
        if (modPath == KERNEL_MODULE_PATH)
            continue;
        analyzeFragments(modPath);
    }

    SemaModule* mainModule = program.getModule(entryName);
    if (mainModule == nullptr) {
        error = String::format("main module '%s' was not analyzed.", entryName.cstr());
        return false;
    }

    String allDiags;
    for (auto& kv : program.allModules()) {
        SemaModule* mod = kv.second;
        if (mod == nullptr || mod->ok())
            continue;
        allDiags += mod->diagnostics().dump();
    }
    if (!allDiags.isEmpty()) {
        error = allDiags;
        return false;
    }

    if (requireEntry) {
        bool hasEntry = false;
        for (SemaDecl* decl : mainModule->toplevels()) {
            if (decl != nullptr &&
                decl->kind == SemaDeclKind::FUNC &&
                decl->func != nullptr &&
                decl->func->isMain)
            {
                hasEntry = true;
                break;
            }
        }
        if (!hasEntry) {
            error = String::format(
                "entry module '%s' must define 'func main(val args: Array<String>) -> I32'.",
                entryName.cstr());
            return false;
        }
    }

    std::vector<SemaModule*> ordered;
    if (kernelMod != nullptr)
        ordered.push_back(kernelMod);
    for (SemaModule* cmod : cModules) {
        if (cmod != nullptr)
            ordered.push_back(cmod);
    }
    for (const String& modPath : moduleOrder) {
        if (modPath == KERNEL_MODULE_PATH)
            continue;
        SemaModule* mod = program.getModule(modPath);
        if (mod != nullptr)
            ordered.push_back(mod);
    }

    CppBackend backend;
    cppOut = backend.generateProgram(ordered);
    if (cppOut.isEmpty()) {
        error = backend.error().isEmpty() ? String("failed to generate C++.") : backend.error();
        return false;
    }
    return true;
}

static String findHostCxx() {
    const char* env = std::getenv("EOKAS_CXX");
    if (env != nullptr && env[0] != '\0')
        return env;

#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    const char* NAMES[] = { "cl", "g++", "clang++" };
#else
    const char* NAMES[] = { "g++", "clang++" };
#endif
    for (const char* name : NAMES) {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        String probe = String::format("where %s >nul 2>nul", name);
#else
        String probe = String::format("command -v %s >/dev/null 2>&1", name);
#endif
        if (Process::run(probe) == 0)
            return name;
    }
    return "";
}

static bool toolExists(const char* name) {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    String probe = String::format("where %s >nul 2>nul", name);
#else
    String probe = String::format("command -v %s >/dev/null 2>&1", name);
#endif
    return Process::run(probe) == 0;
}

static String objectExtension() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    return ".obj";
#else
    return ".o";
#endif
}

static String artifactFileName(const String& name, PackageTargetKind kind) {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    if (kind == PackageTargetKind::Executable)
        return name + ".exe";
    if (kind == PackageTargetKind::Static)
        return name + ".lib";
    return name + ".dll";
#elif _EOKAS_OS == _EOKAS_OS_MACOS
    if (kind == PackageTargetKind::Executable)
        return name;
    if (kind == PackageTargetKind::Static)
        return String("lib") + name + ".a";
    return String("lib") + name + ".dylib";
#else
    if (kind == PackageTargetKind::Executable)
        return name;
    if (kind == PackageTargetKind::Static)
        return String("lib") + name + ".a";
    return String("lib") + name + ".so";
#endif
}

static String msvcImportLibPath(const String& sharedPath) {
    if (sharedPath.endsWith(".dll"))
        return sharedPath.substr(0, sharedPath.length() - 4) + ".lib";
    return sharedPath + ".lib";
}

static String nativeObjectPath(const String& srcFile, const String& pkgRoot, const String& outDir) {
    String absSrc = File::absolutePath(srcFile).replace("\\", "/");
    String absRoot = File::absolutePath(pkgRoot).replace("\\", "/");
    if (absRoot.endsWith("/"))
        absRoot = absRoot.substr(0, absRoot.length() - 1);
    String rel;
    String prefix = absRoot + "/";
    if (absSrc.startsWith(prefix))
        rel = absSrc.substr(prefix.length());
    else
        rel = File::fileName(srcFile);
    rel = rel.replace("/", "_");
    return File::combinePath(outDir, File::fileNameWithoutExtension(rel) + objectExtension());
}

static String joinQuoted(const std::vector<String>& items) {
    String extraArgs;
    for (const String& item : items) {
        extraArgs += " ";
        extraArgs += shellQuote(item);
    }
    return extraArgs;
}

static String hostCxxStdFlag(const String& lang, bool msvc) {
    String year = lang.startsWith("cxx@") ? lang.substr(4) : "17";
    if (msvc) {
        if (year == "11" || year == "14")
            return "/std:c++14";
        if (year == "17")
            return "/std:c++17";
        if (year == "20")
            return "/std:c++20";
        return "/std:c++latest";
    }
    return String::format("-std=c++%s", year.cstr());
}

static void addUniquePath(std::vector<String>& dirs, const String& path) {
    if (path.isEmpty())
        return;
    String abs = File::absolutePath(path);
    for (const String& existing : dirs) {
        if (existing == abs)
            return;
    }
    dirs.push_back(abs);
}

static void addNativeIncludeDirs(const String& pkgRoot, std::vector<String>& includeDirs) {
    String nativeRoot = File::combinePath(pkgRoot, "Native");
    addUniquePath(includeDirs, nativeRoot);
    addUniquePath(includeDirs, File::combinePath(nativeRoot, hostNativePlatform()));
    addUniquePath(includeDirs, pkgRoot);
}

static String includeFlags(const std::vector<String>& dirs, bool msvc) {
    String flags;
    for (const String& dir : dirs) {
        if (!File::isFolder(dir))
            continue;
        flags += msvc ? " /I" : " -I";
        flags += shellQuote(dir);
    }
    return flags;
}

static String packageBinaryDir(const String& pkgRoot, const String& profile) {
    return File::combinePath(File::combinePath(pkgRoot, "Binary"), profile);
}

static String msvcCompilerPdb(const String& outDir) {
    return File::combinePath(outDir, "vc140.pdb");
}

static String msvcLinkerPdb(const String& outPath) {
    return File::combinePath(File::basePath(outPath), File::fileNameWithoutExtension(outPath) + ".pdb");
}

static bool compileCxxFiles(
    const std::vector<String>& cxxFiles,
    const String& pkgRoot,
    const String& outDir,
    PackageTargetKind kind,
    const String& lang,
    const std::vector<String>& includeDirs,
    std::vector<String>& objs,
    String& error)
{
    objs.clear();
    if (cxxFiles.empty())
        return true;
    if (!File::ensureDir(outDir)) {
        error = String::format("failed to create '%s'.", outDir.cstr());
        return false;
    }

    String cxx = findHostCxx();
    if (cxx.isEmpty()) {
        error = "no host C++ compiler found (set EOKAS_CXX or add cl/g++/clang++ to PATH).";
        return false;
    }
    String tool = File::fileNameWithoutExtension(cxx);
    bool msvc = tool == "cl";
    String stdFlag = hostCxxStdFlag(lang, msvc);
    String includes = includeFlags(includeDirs, msvc);
    bool dynamicLib = kind == PackageTargetKind::Dynamic;
    const char* dynDef = dynamicLib ? (msvc ? " /DEOKAS_DYNAMIC" : " -DEOKAS_DYNAMIC") : "";

    for (const String& cxxFile : cxxFiles) {
        String objPath = nativeObjectPath(cxxFile, pkgRoot, outDir);
        String cmd;
        if (msvc) {
            const char* asCpp = cxxFile.endsWith(".c") ? " /TP" : "";
            cmd = String::format("%s /nologo %s /EHsc /c%s%s%s /Fo%s /Fd%s %s",
                commandArg(cxx).cstr(),
                stdFlag.cstr(),
                asCpp,
                dynDef,
                includes.cstr(),
                shellQuote(objPath).cstr(),
                shellQuote(msvcCompilerPdb(outDir)).cstr(),
                shellQuote(cxxFile).cstr());
        }
        else {
            cmd = String::format("%s %s -c -fPIC%s%s -o %s %s",
                commandArg(cxx).cstr(),
                stdFlag.cstr(),
                dynDef,
                includes.cstr(),
                shellQuote(objPath).cstr(),
                shellQuote(cxxFile).cstr());
        }
        printf("=> Host %s compile: %s\n", lang.cstr(), cmd.cstr());
        int status = Process::run(cmd);
        if (status != 0) {
            error = String::format("host C++ compiler exited with status %d.", status);
            return false;
        }
        objs.push_back(objPath);
    }
    return true;
}

static bool hostCompile(
    const String& compiler,
    const String& cppPath,
    const String& exePath,
    const std::vector<String>& extra,
    String& error)
{
    String tool = File::fileNameWithoutExtension(compiler);
    String extraArgs = joinQuoted(extra);

    String cmd;
    if (tool == "cl") {
        String objPath = exePath;
        if (objPath.endsWith(".exe"))
            objPath = objPath.substr(0, objPath.length() - 4);
        objPath += ".obj";
        cmd = String::format("%s /nologo /std:c++20 /EHsc /Fe%s /Fo%s %s%s",
            commandArg(compiler).cstr(),
            shellQuote(exePath).cstr(),
            shellQuote(objPath).cstr(),
            shellQuote(cppPath).cstr(),
            extraArgs.cstr());
    }
    else {
        cmd = String::format("%s -std=c++20 -o %s %s%s",
            commandArg(compiler).cstr(),
            shellQuote(exePath).cstr(),
            shellQuote(cppPath).cstr(),
            extraArgs.cstr());
    }

    printf("=> Host compile: %s\n", cmd.cstr());
    int status = Process::run(cmd);
    if (status != 0) {
        error = String::format("host C++ compiler exited with status %d.", status);
        return false;
    }
    return true;
}

static bool hostCompileObject(
    const String& compiler,
    const String& cppPath,
    const String& objPath,
    String& error)
{
    String tool = File::fileNameWithoutExtension(compiler);
    String cmd;
    if (tool == "cl") {
        cmd = String::format("%s /nologo /std:c++20 /EHsc /c /Fo%s /Fd%s %s",
            commandArg(compiler).cstr(),
            shellQuote(objPath).cstr(),
            shellQuote(msvcCompilerPdb(File::basePath(objPath))).cstr(),
            shellQuote(cppPath).cstr());
    }
    else {
        cmd = String::format("%s -std=c++20 -c -fPIC -o %s %s",
            commandArg(compiler).cstr(),
            shellQuote(objPath).cstr(),
            shellQuote(cppPath).cstr());
    }
    printf("=> Host compile object: %s\n", cmd.cstr());
    int status = Process::run(cmd);
    if (status != 0) {
        error = String::format("host C++ compiler exited with status %d.", status);
        return false;
    }
    return true;
}

static String findHostArchiver(const String& compiler) {
    String tool = File::fileNameWithoutExtension(compiler);
    if (tool == "cl") {
        if (toolExists("lib"))
            return "lib";
        return "";
    }
    if (toolExists("ar"))
        return "ar";
    if (toolExists("llvm-ar"))
        return "llvm-ar";
    return "";
}

static bool hostArchiveStatic(
    const String& archiver,
    const std::vector<String>& objs,
    const String& libPath,
    String& error)
{
    if (objs.empty()) {
        error = "cannot create a static library with no object files.";
        return false;
    }
    String cmd;
    if (archiver == "lib") {
        cmd = String::format("%s /nologo /OUT:%s%s",
            commandArg(archiver).cstr(),
            shellQuote(libPath).cstr(),
            joinQuoted(objs).cstr());
    }
    else {
        cmd = String::format("%s rcs %s%s",
            commandArg(archiver).cstr(),
            shellQuote(libPath).cstr(),
            joinQuoted(objs).cstr());
    }
    printf("=> Host archive: %s\n", cmd.cstr());
    int status = Process::run(cmd);
    if (status != 0) {
        error = String::format("host archiver exited with status %d.", status);
        return false;
    }
    return true;
}

static bool hostLinkShared(
    const String& compiler,
    const std::vector<String>& objs,
    const String& outPath,
    const std::vector<String>& extra,
    String& error)
{
    if (objs.empty()) {
        error = "cannot create a dynamic library with no object files.";
        return false;
    }
    String tool = File::fileNameWithoutExtension(compiler);
    String extraArgs = joinQuoted(extra);
    String cmd;
    if (tool == "cl") {
        cmd = String::format("%s /nologo /LD /Fe%s%s%s /link /IMPLIB:%s /PDB:%s",
            commandArg(compiler).cstr(),
            shellQuote(outPath).cstr(),
            joinQuoted(objs).cstr(),
            extraArgs.cstr(),
            shellQuote(msvcImportLibPath(outPath)).cstr(),
            shellQuote(msvcLinkerPdb(outPath)).cstr());
    }
    else {
        cmd = String::format("%s -shared -fPIC -o %s%s%s",
            commandArg(compiler).cstr(),
            shellQuote(outPath).cstr(),
            joinQuoted(objs).cstr(),
            extraArgs.cstr());
    }
    printf("=> Host link shared: %s\n", cmd.cstr());
    int status = Process::run(cmd);
    if (status != 0) {
        error = String::format("host C++ compiler exited with status %d.", status);
        return false;
    }
    return true;
}

static bool hostLinkExecutable(
    const String& compiler,
    const std::vector<String>& objs,
    const String& outPath,
    const std::vector<String>& extra,
    String& error)
{
    if (objs.empty()) {
        error = "cannot create an executable with no object files.";
        return false;
    }
    String tool = File::fileNameWithoutExtension(compiler);
    String extraArgs = joinQuoted(extra);
    String cmd;
    if (tool == "cl") {
        cmd = String::format("%s /nologo /EHsc /Fe%s%s%s /link /PDB:%s",
            commandArg(compiler).cstr(),
            shellQuote(outPath).cstr(),
            joinQuoted(objs).cstr(),
            extraArgs.cstr(),
            shellQuote(msvcLinkerPdb(outPath)).cstr());
    }
    else {
        cmd = String::format("%s -o %s%s%s",
            commandArg(compiler).cstr(),
            shellQuote(outPath).cstr(),
            joinQuoted(objs).cstr(),
            extraArgs.cstr());
    }
    printf("=> Host link executable: %s\n", cmd.cstr());
    int status = Process::run(cmd);
    if (status != 0) {
        error = String::format("host C++ compiler exited with status %d.", status);
        return false;
    }
    return true;
}

static bool linkTarget(
    PackageTargetKind kind,
    const String& compiler,
    const std::vector<String>& objs,
    const std::vector<String>& extra,
    const String& outPath,
    String& error)
{
    if (kind == PackageTargetKind::Executable)
        return hostLinkExecutable(compiler, objs, outPath, extra, error);
    if (kind == PackageTargetKind::Dynamic)
        return hostLinkShared(compiler, objs, outPath, extra, error);

    String archiver = findHostArchiver(compiler);
    if (archiver.isEmpty()) {
        error = "no host archiver found (lib.exe or ar).";
        return false;
    }
    return hostArchiveStatic(archiver, objs, outPath, error);
}

static bool copyFileTo(const String& from, const String& to, String& error) {
    FileStream in(from, "rb");
    if (!in.open()) {
        error = String::format("failed to read '%s'.", from.cstr());
        return false;
    }
    size_t size = in.size();
    MemoryBuffer buffer(size);
    if (size > 0)
        in.read(buffer.data(), buffer.size());
    in.close();

    FileStream out(to, "wb");
    if (!out.open()) {
        error = String::format("failed to write '%s'.", to.cstr());
        return false;
    }
    if (size > 0)
        out.write(buffer.data(), buffer.size());
    out.close();
    return true;
}

struct LibraryArtifact
{
    String linkFile = "";
    String runtimeFile = "";
    std::vector<String> linkClosure = {};
};

static bool copyDynamicRuntime(
    const LibraryArtifact& artifact,
    PackageTargetKind kind,
    const String& destDir,
    String& error)
{
    if (kind != PackageTargetKind::Dynamic || artifact.runtimeFile.isEmpty())
        return true;
    if (!File::ensureDir(destDir)) {
        error = String::format("failed to create '%s'.", destDir.cstr());
        return false;
    }
    return copyFileTo(
        artifact.runtimeFile,
        File::combinePath(destDir, File::fileName(artifact.runtimeFile)),
        error);
}

static void finishCxxArtifact(
    PackageTargetKind kind,
    const String& compiler,
    const String& outPath,
    const std::vector<String>& extraLink,
    LibraryArtifact& artifact)
{
    if (kind == PackageTargetKind::Executable) {
        artifact.runtimeFile = outPath;
        return;
    }
    if (kind == PackageTargetKind::Dynamic) {
        artifact.runtimeFile = outPath;
        String tool = File::fileNameWithoutExtension(compiler);
        artifact.linkFile = tool == "cl" ? msvcImportLibPath(outPath) : outPath;
    }
    else {
        artifact.linkFile = outPath;
    }
    artifact.linkClosure = extraLink;
    artifact.linkClosure.push_back(artifact.linkFile);
}

struct CxxBuildCache
{
    String profile;
    std::set<String> building;
    std::map<String, LibraryArtifact> artifacts;
};

static bool buildCxxPackage(
    const PackageManifest& pkg,
    const String& pkgRoot,
    CxxBuildCache& cache,
    LibraryArtifact& artifact,
    String& error)
{
    artifact = LibraryArtifact();
    String root = File::absolutePath(pkgRoot);
    auto cached = cache.artifacts.find(root);
    if (cached != cache.artifacts.end()) {
        artifact = cached->second;
        return true;
    }
    if (cache.building.find(root) != cache.building.end()) {
        error = String::format("package '%s' has a cyclic dependency.", pkg.name.cstr());
        return false;
    }
    cache.building.insert(root);

    auto failCxx = [&](const String& message) {
        error = message;
        cache.building.erase(root);
        return false;
    };

    std::vector<String> includeDirs;
    addNativeIncludeDirs(root, includeDirs);

    std::vector<String> extraLink;
    for (const PackageDep& dep : pkg.dependencies) {
        String depRoot = File::absolutePath(File::combinePath(root, dep.path));
        String depPkgPath = File::combinePath(depRoot, "eokas.pkg");
        if (!File::exists(depPkgPath)) {
            return failCxx(String::format(
                "dependency '%s' path '%s' is not a package root (missing eokas.pkg).",
                dep.name.cstr(), dep.path.cstr()));
        }

        PackageManifest depPkg;
        if (!PackageManifest::loadFile(depPkgPath, depPkg)) {
            return failCxx(String::format(
                "dependency '%s': %s", dep.name.cstr(), depPkg.error.cstr()));
        }
        if (!depPkg.hasNative()) {
            if (!pkg.hasEokas()) {
                return failCxx(String::format(
                    "native package '%s' can only depend on packages that contain 'native' (dependency '%s').",
                    pkg.name.cstr(), dep.name.cstr()));
            }
            continue;
        }
        if (!depPkg.isLibrary()) {
            return failCxx(String::format(
                "package '%s' cannot depend on executable package '%s'.",
                pkg.name.cstr(), dep.name.cstr()));
        }

        addNativeIncludeDirs(depRoot, includeDirs);

        LibraryArtifact depArtifact;
        if (!buildCxxPackage(depPkg, depRoot, cache, depArtifact, error)) {
            cache.building.erase(root);
            return false;
        }
        extraLink.insert(extraLink.end(), depArtifact.linkClosure.begin(), depArtifact.linkClosure.end());
        String depOutDir = packageBinaryDir(root, cache.profile);
        if (!copyDynamicRuntime(depArtifact, depPkg.target.kind, depOutDir, error)) {
            cache.building.erase(root);
            return false;
        }
    }

    std::vector<String> files;
    collectPackageNativeFiles(root, files);
    if (files.empty()) {
        if (pkg.isExecutable() && !pkg.hasEokas()) {
            return failCxx(String::format(
                "native executable package '%s' has no source files.", pkg.name.cstr()));
        }
        artifact.linkClosure = extraLink;
        cache.building.erase(root);
        cache.artifacts[root] = artifact;
        return true;
    }

    String outDir = packageBinaryDir(root, cache.profile);
    if (!File::ensureDir(outDir)) {
        return failCxx(String::format("failed to create '%s'.", outDir.cstr()));
    }

    PackageTargetKind nativeKind = (pkg.hasEokas() && pkg.isExecutable())
        ? PackageTargetKind::Static
        : pkg.target.kind;

    std::vector<String> objs;
    if (!compileCxxFiles(files, root, outDir, nativeKind, pkg.native.engine, includeDirs, objs, error)) {
        cache.building.erase(root);
        return false;
    }

    String compiler = findHostCxx();
    if (compiler.isEmpty()) {
        return failCxx("no host C++ compiler found (set EOKAS_CXX or add cl/g++/clang++ to PATH).");
    }
    String outPath = File::combinePath(outDir, artifactFileName(pkg.artifactName(), nativeKind));
    if (!linkTarget(nativeKind, compiler, objs, extraLink, outPath, error)) {
        cache.building.erase(root);
        return false;
    }
    finishCxxArtifact(nativeKind, compiler, outPath, extraLink, artifact);
    cache.building.erase(root);
    cache.artifacts[root] = artifact;
    return true;
}

static bool isTopLevelMain(AstNode* item) {
    if (item == nullptr)
        return false;
    if (item->category == AstCategory::FUNC_DEF)
        return static_cast<AstNodeFuncDef*>(item)->name == "main";
    if (item->category == AstCategory::SYMBOL_DEF) {
        auto* sdf = static_cast<AstNodeSymbolDef*>(item);
        return sdf->name == "main"
            && sdf->value != nullptr
            && sdf->value->category == AstCategory::FUNC_DEF;
    }
    return false;
}

static bool findPackageEntryModule(
    const std::vector<String>& files,
    const PackageManifest& pkg,
    String& entryModule,
    String& error)
{
    entryModule = "";
    std::vector<String> found;
    for (const String& filePath : files) {
        String path = filePath;
        String source = readTextFile(path);
        Parser parser;
        std::vector<AstNodeModule*> mods = parser.parseAll(source.cstr());
        if (mods.empty()) {
            error = parser.error().isEmpty()
                ? String::format("failed to parse '%s'.", filePath.cstr())
                : parser.error();
            return false;
        }
        for (AstNodeModule* mod : mods) {
            if (mod == nullptr || !pkg.hasModule(mod->name))
                continue;
            for (AstNode* item : mod->items) {
                if (isTopLevelMain(item))
                    found.push_back(mod->name);
            }
        }
    }
    if (found.empty()) {
        error = "package must define 'func main(val args: Array<String>) -> I32'.";
        return false;
    }
    if (found.size() != 1) {
        error = "package has more than one entry function 'main'.";
        return false;
    }
    entryModule = found[0];
    return true;
}

static bool writeCppSource(const String& cppPath, const String& cpp, String& error) {
    FileStream out(cppPath, "w+");
    if (!out.open()) {
        error = String::format("failed to open output file '%s'.", cppPath.cstr());
        return false;
    }
    out.write((void*) cpp.cstr(), cpp.length());
    out.close();
    printf("=> Generate C++ source:\n");
    printf("------------------------------------------\n");
    printf("%s", cpp.replace("%", "%%").cstr());
    printf("------------------------------------------\n");
    printf("=> Output: %s\n", cppPath.cstr());
    return true;
}

static int spawnProgram(const String& exePath, const std::vector<String>& args) {
    String cmd = shellQuote(exePath);
    for (const String& arg : args) {
        cmd += " ";
        cmd += shellQuote(arg);
    }
    printf("=> Run: %s\n", cmd.cstr());
    return Process::run(exePath, args);
}

static int runFile(const String& file, bool spawn, const std::vector<String>& args) {
    String abs = File::absolutePath(file);
    String cpp;
    String error;
    if (!compileToCpp({ abs }, "", spawn, {}, cpp, error))
        return fail(error);

    String outPath = String::format("%s.cpp", file.cstr());
    FileStream out(outPath, "w+");
    if (!out.open())
        return fail(String::format("failed to open output file '%s'.", outPath.cstr()));
    out.write((void*) cpp.cstr(), cpp.length());
    out.close();

    printf("=> Generate C++ source:\n");
    printf("------------------------------------------\n");
    printf("%s", cpp.replace("%", "%%").cstr());
    printf("------------------------------------------\n");
    printf("=> Output: %s\n", outPath.cstr());

    if (!spawn)
        return 0;

    String compiler = findHostCxx();
    if (compiler.isEmpty())
        return fail("no host C++ compiler found (set EOKAS_CXX or add cl/g++/clang++ to PATH).");

    String exePath = outPath;
    if (exePath.endsWith(".cpp"))
        exePath = exePath.substr(0, exePath.length() - 4);
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    if (!exePath.endsWith(".exe"))
        exePath += ".exe";
#endif
    std::vector<String> extraLink;
    String kernelRoot = findKernelPackageRoot();
    if (!kernelRoot.isEmpty()) {
        PackageManifest kernelPkg;
        if (!PackageManifest::loadFile(File::combinePath(kernelRoot, "eokas.pkg"), kernelPkg))
            return fail(kernelPkg.error);
        if (kernelPkg.hasNative()) {
            CxxBuildCache cache;
            cache.profile = "debug";
            LibraryArtifact artifact;
            String cError;
            if (!buildCxxPackage(kernelPkg, kernelRoot, cache, artifact, cError))
                return fail(cError);
            extraLink = artifact.linkClosure;
        }
    }
    if (!hostCompile(compiler, outPath, exePath, extraLink, error))
        return fail(error);
    return spawnProgram(exePath, args);
}

static bool writePackageLock(const PackageManifest& pkg, const String& pkgRoot, String& error) {
    String lockPath = File::combinePath(pkgRoot, "eokas.lock");
    if (File::exists(lockPath)) {
        PackageLock existing;
        if (PackageLock::loadFile(lockPath, existing) && !existing.matches(pkg, pkgRoot, error))
            return false;
        error = "";
    }
    PackageLock lock = PackageLock::fromDeps(pkg, pkgRoot, error);
    if (!error.isEmpty())
        return false;
    return PackageLock::saveFile(lockPath, lock, error);
}

static bool visitDepPackage(
    const String& depRoot,
    const PackageManifest& depPkg,
    std::set<String>& visiting,
    std::set<String>& visited,
    std::vector<String>& eokasFiles,
    std::vector<CHeaderRef>& cHeaders,
    std::vector<String>& extraLink,
    CxxBuildCache& cxxCache,
    const String& outDir,
    String& error)
{
    String root = File::absolutePath(depRoot);
    if (visited.find(root) != visited.end())
        return true;
    if (visiting.find(root) != visiting.end()) {
        error = String::format("package '%s' has a cyclic dependency.", depPkg.name.cstr());
        return false;
    }
    visiting.insert(root);

    for (const PackageDep& child : depPkg.dependencies) {
        String childRoot = File::absolutePath(File::combinePath(root, child.path));
        String childPkgPath = File::combinePath(childRoot, "eokas.pkg");
        if (!File::exists(childPkgPath)) {
            error = String::format(
                "dependency '%s' path '%s' is not a package root (missing eokas.pkg).",
                child.name.cstr(), child.path.cstr());
            visiting.erase(root);
            return false;
        }
        PackageManifest childPkg;
        if (!PackageManifest::loadFile(childPkgPath, childPkg)) {
            error = String::format("dependency '%s': %s", child.name.cstr(), childPkg.error.cstr());
            visiting.erase(root);
            return false;
        }
        if (!childPkg.isLibrary()) {
            error = String::format(
                "package '%s' cannot depend on executable package '%s'.",
                depPkg.name.cstr(), child.name.cstr());
            visiting.erase(root);
            return false;
        }
        if (!childPkg.hasEokas() && !childPkg.hasNative()) {
            error = String::format("dependency '%s' has neither 'eokas' nor 'native'.", child.name.cstr());
            visiting.erase(root);
            return false;
        }
        if (!visitDepPackage(childRoot, childPkg, visiting, visited, eokasFiles, cHeaders, extraLink, cxxCache, outDir, error)) {
            visiting.erase(root);
            return false;
        }
    }

    visiting.erase(root);
    visited.insert(root);

    if (depPkg.hasEokas())
        collectEokasFiles(File::combinePath(root, "Source"), eokasFiles);
    if (depPkg.hasNative()) {
        if (!appendCxxPackageHeaders(root, depPkg, cHeaders, error))
            return false;
        LibraryArtifact artifact;
        if (!buildCxxPackage(depPkg, root, cxxCache, artifact, error))
            return false;
        extraLink.insert(extraLink.end(), artifact.linkClosure.begin(), artifact.linkClosure.end());
        if (!copyDynamicRuntime(artifact, depPkg.target.kind, outDir, error))
            return false;
    }
    return true;
}

static int buildPackage(bool release, bool spawn, const std::vector<String>& args) {
    String pkgRoot = Process::workingPath();
    String pkgPath = File::combinePath(pkgRoot, "eokas.pkg");
    if (!File::exists(pkgPath))
        return fail("current directory is not a package root (missing eokas.pkg).");

    PackageManifest pkg;
    if (!PackageManifest::loadFile(pkgPath, pkg))
        return fail(pkg.error);

    if (spawn && !pkg.isExecutable())
        return fail("package is not executable: target.kind is not 'executable'.");

    String lockError;
    if (!writePackageLock(pkg, pkgRoot, lockError))
        return fail(lockError);

    String profile = release ? "release" : "debug";
    String outDir = packageBinaryDir(pkgRoot, profile);
    if (!File::ensureDir(outDir))
        return fail(String::format("failed to create '%s'.", outDir.cstr()));

    CxxBuildCache cxxCache;
    cxxCache.profile = profile;

    if (!pkg.hasEokas()) {
        std::vector<String> eokasFiles;
        collectEokasFiles(File::combinePath(pkgRoot, "Source"), eokasFiles);
        if (!eokasFiles.empty())
            return fail("native-only package must not contain Source/*.eokas files.");
        LibraryArtifact artifact;
        String error;
        if (!buildCxxPackage(pkg, pkgRoot, cxxCache, artifact, error))
            return fail(error);
        if (spawn)
            return spawnProgram(artifact.runtimeFile, args);
        return 0;
    }

    if (!pkg.hasNative()) {
        std::vector<String> nativeFiles;
        collectPackageNativeFiles(pkgRoot, nativeFiles);
        if (!nativeFiles.empty())
            return fail("eokas-only package has Native/ sources; add a 'native' object to eokas.pkg.");
    }

    std::vector<String> packageFiles;
    collectEokasFiles(File::combinePath(pkgRoot, "Source"), packageFiles);

    String entryModule;
    String error;
    if (!validateEokasModules(pkg, File::combinePath(pkgRoot, "Source"), packageFiles, error))
        return fail(error);
    if (pkg.isExecutable()) {
        if (!findPackageEntryModule(packageFiles, pkg, entryModule, error))
            return fail(error);
    }

    std::vector<String> files = packageFiles;
    std::vector<CHeaderRef> cHeaders;
    std::vector<String> extraLink;
    String kernelRoot = findKernelPackageRoot();
    if (kernelRoot.isEmpty())
        return fail("failed to locate the eokas.kernel package (Library/eokas.kernel).");

    PackageManifest kernelPkg;
    if (!PackageManifest::loadFile(File::combinePath(kernelRoot, "eokas.pkg"), kernelPkg))
        return fail(kernelPkg.error);
    if (!collectCxxHeadersFromPackageDeps(kernelRoot, cHeaders, error))
        return fail(error);
    if (kernelPkg.hasNative()) {
        LibraryArtifact kernelArtifact;
        if (!buildCxxPackage(kernelPkg, kernelRoot, cxxCache, kernelArtifact, error))
            return fail(error);
        extraLink.insert(extraLink.end(), kernelArtifact.linkClosure.begin(), kernelArtifact.linkClosure.end());
        if (!copyDynamicRuntime(kernelArtifact, kernelPkg.target.kind, outDir, error))
            return fail(error);
    }

    if (pkg.hasNative()) {
        if (!appendCxxPackageHeaders(pkgRoot, pkg, cHeaders, error))
            return fail(error);
        LibraryArtifact selfNative;
        if (!buildCxxPackage(pkg, pkgRoot, cxxCache, selfNative, error))
            return fail(error);
        extraLink.insert(extraLink.end(), selfNative.linkClosure.begin(), selfNative.linkClosure.end());
        if (!copyDynamicRuntime(selfNative, pkg.target.kind, outDir, error))
            return fail(error);
    }

    std::set<String> visiting;
    std::set<String> visited;
    for (const PackageDep& dep : pkg.dependencies) {
        String depRoot = File::absolutePath(File::combinePath(pkgRoot, dep.path));
        String depPkgPath = File::combinePath(depRoot, "eokas.pkg");
        if (!File::exists(depPkgPath)) {
            return fail(String::format(
                "dependency '%s' path '%s' is not a package root (missing eokas.pkg).",
                dep.name.cstr(), dep.path.cstr()));
        }

        PackageManifest depPkg;
        if (!PackageManifest::loadFile(depPkgPath, depPkg))
            return fail(String::format("dependency '%s': %s", dep.name.cstr(), depPkg.error.cstr()));
        if (!depPkg.isLibrary()) {
            return fail(String::format(
                "package '%s' cannot depend on executable package '%s'.",
                pkg.name.cstr(), dep.name.cstr()));
        }
        if (!depPkg.hasEokas() && !depPkg.hasNative()) {
            return fail(String::format("dependency '%s' has neither 'eokas' nor 'native'.", dep.name.cstr()));
        }
        if (!visitDepPackage(depRoot, depPkg, visiting, visited, files, cHeaders, extraLink, cxxCache, outDir, error))
            return fail(error);
    }

    String cpp;
    bool requireEntry = pkg.isExecutable();
    if (!compileToCpp(files, entryModule, requireEntry, cHeaders, cpp, error))
        return fail(error);

    String name = pkg.artifactName();
    String cppPath = File::combinePath(outDir, String::format("%s.cpp", name.cstr()));
    if (!writeCppSource(cppPath, cpp, error))
        return fail(error);

    String compiler = findHostCxx();
    if (compiler.isEmpty())
        return fail("no host C++ compiler found (set EOKAS_CXX or add cl/g++/clang++ to PATH).");

    String objPath = File::combinePath(outDir, name + objectExtension());
    if (!hostCompileObject(compiler, cppPath, objPath, error))
        return fail(error);

    if (pkg.hasNative() && pkg.isLibrary()) {
        return 0;
    }

    std::vector<String> objs = { objPath };
    String outPath = File::combinePath(outDir, artifactFileName(name, pkg.target.kind));
    if (!linkTarget(pkg.target.kind, compiler, objs, extraLink, outPath, error))
        return fail(error);
    if (spawn)
        return spawnProgram(outPath, args);
    return 0;
}

static void about(void) {
    printf("eokas %s\n", _ELANG_VERSION);
}

static void help(void) {
    printf(
        "\nhelp\n"
        "\tPrint command line help message.\n"
        "\ncompile --file <path>\n"
        "\tCompile a single .eokas file to C++.\n"
        "\nbuild [--release]\n"
        "\tBuild the current package according to target.kind.\n"
        "\nrun [--release] [--] [<arg>...]\n"
        "\tBuild and run the current package's entry function.\n"
        "\nrun --file <path> [--] [<arg>...]\n"
        "\tCompile, build, and run a single .eokas file.\n"
    );
}

static String readTextFile(String& filePath) {
    FileStream in(filePath, "rb");
    if (!in.open())
        return "";

    size_t size = in.size();
    MemoryBuffer buffer(size);
    in.read(buffer.data(), buffer.size());
    in.close();

    String content((const char*)buffer.data(), buffer.size());
    return content;
}
