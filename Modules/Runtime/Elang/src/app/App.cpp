#include "App.h"
#include "./Parser.h"
#include "../sema/SemaAnalyzer.h"
#include "../cpp/CppBackend.h"
#include "../pkg/Package.h"
#include "../pkg/CHeaderBinder.h"

using namespace eokas;

#include <stdio.h>
#include <functional>
#include <set>
#include <cstdlib>
#include <algorithm>

static void about(void);
static void help(void);
static String read_text_file(String& filePath);
static int fail(const String& message);
static String shell_quote(const String& value);
struct c_header_ref_t
{
    String modulePath = "";
    String headerPath = "";
};

static void collect_eokas_files(const String& dir, std::vector<String>& out);
static void collect_c_files(const String& dir, std::vector<String>& out);
static bool compile_to_cpp(
    const std::vector<String>& files,
    const String& entryModule,
    bool requireEntry,
    const std::vector<c_header_ref_t>& cHeaders,
    String& cppOut,
    String& error);
static String find_host_cxx();
static bool compile_c11_files(const std::vector<String>& cFiles, const String& outDir, std::vector<String>& objs, String& error);
static bool host_compile(
    const String& compiler,
    const String& cppPath,
    const String& exePath,
    const std::vector<String>& extra,
    String& error);
static int spawn_program(const String& exePath, const std::vector<String>& args);
static int run_file(const String& file, bool spawn, const std::vector<String>& args);
static int run_package(const String& binName, bool release, const std::vector<String>& args);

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
            exitCode = run_file(file, false, {});
        });

    program.subCommand("run", "")
        .option("--file,-f", "", "")
        .option("--bin", "", "")
        .option("--release", "", "")
        .action([&](const cli::Command& cmd) -> void {
            auto file = cmd.fetchValue("--file").string();
            bool release = cmd.fetchValue("--release").string() == "true";
            auto binName = cmd.fetchValue("--bin").string();
            const std::vector<String>& args = cmd.remaining();

            if (!file.isEmpty()) {
                if (!File::exists(file))
                    throw std::invalid_argument(
                        String::format("The source file '%s' is not found.", file.cstr()).cstr());
                printf("=> Source file: %s\n", file.cstr());
                exitCode = run_file(file, true, args);
                return;
            }

            exitCode = run_package(binName, release, args);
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

static String command_arg(const String& value) {
    if (value.contains(" ") || value.contains("\t"))
        return shell_quote(value);
    return value;
}

static String shell_quote(const String& value) {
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

static void collect_source_files(const String& dir, const char* ext, std::vector<String>& out) {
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
        collect_source_files(File::combinePath(dir, name), ext, out);
}

static void collect_eokas_files(const String& dir, std::vector<String>& out) {
    collect_source_files(dir, ".eokas", out);
}

static void collect_c_files(const String& dir, std::vector<String>& out) {
    collect_source_files(dir, ".c", out);
}

static bool compile_to_cpp(
    const std::vector<String>& files,
    const String& entryModule,
    bool requireEntry,
    const std::vector<c_header_ref_t>& cHeaders,
    String& cppOut,
    String& error)
{
    cppOut = "";
    error = "";

    std::vector<std::unique_ptr<parser_t>> parsers;
    std::map<String, std::vector<ast_node_module_t*>> moduleFragments;
    std::map<String, std::vector<ast_node_module_t*>> fileModules;

    std::vector<String> filesToParse = files;
    std::set<String> parsedFiles;

    for (size_t index = 0; index < filesToParse.size(); index++) {
        String filePath = filesToParse[index];
        if (parsedFiles.find(filePath) != parsedFiles.end())
            continue;
        parsedFiles.insert(filePath);

        String source = read_text_file(filePath);
        parsers.push_back(std::make_unique<parser_t>());
        parser_t& parser = *parsers.back();
        std::vector<ast_node_module_t*> mods = parser.parse_all(source.cstr());
        if (mods.empty()) {
            error = parser.error().isEmpty()
                ? String::format("failed to parse '%s'.", filePath.cstr())
                : parser.error();
            return false;
        }

        fileModules[filePath] = mods;
        for (ast_node_module_t* node : mods) {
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
        for (ast_node_module_t* m : fragIt->second) {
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

    sema_program_t program;
    if (requireEntry)
        program.entryModulePath = entryName;

    c_header_binder_t binder;
    std::vector<sema_module_t*> cModules;
    for (const c_header_ref_t& header : cHeaders) {
        if (!binder.bind_file(&program, header.modulePath, header.headerPath, error))
            return false;
        sema_module_t* cmod = program.get_module(header.modulePath);
        if (cmod != nullptr)
            cModules.push_back(cmod);
    }

    for (const String& modPath : moduleOrder) {
        std::vector<ast_node_module_t*>& frags = moduleFragments[modPath];
        for (size_t i = 0; i < frags.size(); i++) {
            sema_analyzer_t analyzer(&program);
            analyzer.analyze(frags[i], i > 0);
        }
    }

    sema_module_t* mainModule = program.get_module(entryName);
    if (mainModule == nullptr) {
        error = String::format("main module '%s' was not analyzed.", entryName.cstr());
        return false;
    }

    String allDiags;
    for (auto& kv : program.all_modules()) {
        sema_module_t* mod = kv.second;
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
        for (sema_decl_t* decl : mainModule->toplevels()) {
            if (decl != nullptr &&
                decl->kind == sema_decl_kind_t::FUNC &&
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

    std::vector<sema_module_t*> ordered;
    for (sema_module_t* cmod : cModules) {
        if (cmod != nullptr)
            ordered.push_back(cmod);
    }
    for (const String& modPath : moduleOrder) {
        sema_module_t* mod = program.get_module(modPath);
        if (mod != nullptr)
            ordered.push_back(mod);
    }

    cpp_backend_t backend;
    cppOut = backend.generate_program(ordered);
    if (cppOut.isEmpty()) {
        error = backend.error().isEmpty() ? String("failed to generate C++.") : backend.error();
        return false;
    }
    return true;
}

static String find_host_cxx() {
    const char* env = std::getenv("EOKAS_CXX");
    if (env != nullptr && env[0] != '\0')
        return env;

#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    const char* names[] = { "cl", "g++", "clang++" };
#else
    const char* names[] = { "g++", "clang++" };
#endif
    for (const char* name : names) {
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

static bool compile_c11_files(const std::vector<String>& cFiles, const String& outDir, std::vector<String>& objs, String& error) {
    objs.clear();
    if (cFiles.empty())
        return true;
    if (!File::ensureDir(outDir)) {
        error = String::format("failed to create '%s'.", outDir.cstr());
        return false;
    }

    String cxx = find_host_cxx();
    if (cxx.isEmpty()) {
        error = "no host C compiler found (set EOKAS_CXX or add cl/g++/clang++ to PATH).";
        return false;
    }
    String tool = File::fileNameWithoutExtension(cxx);

    for (const String& cFile : cFiles) {
        String base = File::fileNameWithoutExtension(cFile);
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        String objPath = File::combinePath(outDir, String::format("%s.obj", base.cstr()));
#else
        String objPath = File::combinePath(outDir, String::format("%s.o", base.cstr()));
#endif
        String cmd;
        if (tool == "cl") {
            cmd = String::format("%s /nologo /std:c11 /TC /c /Fo%s %s",
                command_arg(cxx).cstr(),
                shell_quote(objPath).cstr(),
                shell_quote(cFile).cstr());
        }
        else {
            String cc = cxx;
            if (tool == "g++")
                cc = "gcc";
            else if (tool == "clang++")
                cc = "clang";
            cmd = String::format("%s -std=c11 -c -o %s %s",
                command_arg(cc).cstr(),
                shell_quote(objPath).cstr(),
                shell_quote(cFile).cstr());
        }
        printf("=> Host C11 compile: %s\n", cmd.cstr());
        int status = Process::run(cmd);
        if (status != 0) {
            error = String::format("host C compiler exited with status %d.", status);
            return false;
        }
        objs.push_back(objPath);
    }
    return true;
}

static bool host_compile(
    const String& compiler,
    const String& cppPath,
    const String& exePath,
    const std::vector<String>& extra,
    String& error)
{
    String tool = File::fileNameWithoutExtension(compiler);
    String extraArgs;
    for (const String& item : extra) {
        extraArgs += " ";
        extraArgs += shell_quote(item);
    }

    String cmd;
    if (tool == "cl") {
        String objPath = exePath;
        if (objPath.endsWith(".exe"))
            objPath = objPath.substr(0, objPath.length() - 4);
        objPath += ".obj";
        cmd = String::format("%s /nologo /std:c++20 /EHsc /Fe%s /Fo%s %s%s",
            command_arg(compiler).cstr(),
            shell_quote(exePath).cstr(),
            shell_quote(objPath).cstr(),
            shell_quote(cppPath).cstr(),
            extraArgs.cstr());
    }
    else {
        cmd = String::format("%s -std=c++20 -o %s %s%s",
            command_arg(compiler).cstr(),
            shell_quote(exePath).cstr(),
            shell_quote(cppPath).cstr(),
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

static int spawn_program(const String& exePath, const std::vector<String>& args) {
    String cmd = shell_quote(exePath);
    for (const String& arg : args) {
        cmd += " ";
        cmd += shell_quote(arg);
    }
    printf("=> Run: %s\n", cmd.cstr());
    return Process::run(exePath, args);
}

static int run_file(const String& file, bool spawn, const std::vector<String>& args) {
    String abs = File::absolutePath(file);
    String cpp;
    String error;
    if (!compile_to_cpp({ abs }, "", spawn, {}, cpp, error))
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

    String compiler = find_host_cxx();
    if (compiler.isEmpty())
        return fail("no host C++ compiler found (set EOKAS_CXX or add cl/g++/clang++ to PATH).");

    String exePath = outPath;
    if (exePath.endsWith(".cpp"))
        exePath = exePath.substr(0, exePath.length() - 4);
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    if (!exePath.endsWith(".exe"))
        exePath += ".exe";
#endif
    if (!host_compile(compiler, outPath, exePath, {}, error))
        return fail(error);
    return spawn_program(exePath, args);
}

static int run_package(const String& binName, bool release, const std::vector<String>& args) {
    String pkgPath = File::combinePath(Process::workingPath(), "eokas.pkg");
    if (!File::exists(pkgPath))
        return fail("current directory is not a package root (missing eokas.pkg).");

    package_manifest_t pkg;
    if (!package_manifest_t::load_file(pkgPath, pkg))
        return fail(pkg.error);

    if (pkg.is_c11())
        return fail("C@11 packages are not executable; run an Eokas@01 package that depends on them.");

    String selectError;
    const package_bin_t* bin = pkg.select_bin(binName, selectError);
    if (bin == nullptr)
        return fail(selectError);

    String entryPath = File::combinePath(Process::workingPath(), bin->path);
    if (!File::exists(entryPath))
        return fail(String::format("entry file '%s' is not found.", bin->path.cstr()));

    std::vector<String> files;
    collect_eokas_files(File::combinePath(Process::workingPath(), "Source"), files);
    String absEntry = File::absolutePath(entryPath);
    if (std::find(files.begin(), files.end(), absEntry) == files.end())
        files.insert(files.begin(), absEntry);

    String source = read_text_file(entryPath);
    parser_t entryParser;
    std::vector<ast_node_module_t*> entryMods = entryParser.parse_all(source.cstr());
    if (entryMods.empty())
        return fail(entryParser.error().isEmpty()
            ? String::format("failed to parse entry file '%s'.", bin->path.cstr())
            : entryParser.error());

    bool declared = false;
    for (ast_node_module_t* node : entryMods) {
        if (node->name == bin->module) {
            declared = true;
            break;
        }
    }
    if (!declared) {
        return fail(String::format(
            "entry file '%s' must contain module '%s'.",
            bin->path.cstr(), bin->module.cstr()));
    }

    String profile = release ? "release" : "dev";
    std::vector<c_header_ref_t> cHeaders;
    std::vector<String> extraLink;
    for (const package_dep_t& dep : pkg.dependencies) {
        String depRoot = File::absolutePath(File::combinePath(Process::workingPath(), dep.path));
        String depPkgPath = File::combinePath(depRoot, "eokas.pkg");
        if (!File::exists(depPkgPath)) {
            return fail(String::format(
                "dependency '%s' path '%s' is not a package root (missing eokas.pkg).",
                dep.name.cstr(), dep.path.cstr()));
        }

        package_manifest_t depPkg;
        if (!package_manifest_t::load_file(depPkgPath, depPkg))
            return fail(String::format("dependency '%s': %s", dep.name.cstr(), depPkg.error.cstr()));

        if (depPkg.is_c11()) {
            for (const auto& kv : depPkg.cModules) {
                c_header_ref_t header;
                header.modulePath = kv.first;
                header.headerPath = File::combinePath(depRoot, kv.second);
                if (!File::exists(header.headerPath)) {
                    return fail(String::format(
                        "C module '%s' header '%s' is not found.",
                        kv.first.cstr(), header.headerPath.cstr()));
                }
                cHeaders.push_back(header);
            }

            std::vector<String> cFiles;
            collect_c_files(File::combinePath(depRoot, "Source"), cFiles);
            if (!cFiles.empty()) {
                String depOut = File::combinePath(File::combinePath(depRoot, "Binary"), profile);
                String cError;
                std::vector<String> objs;
                if (!compile_c11_files(cFiles, depOut, objs, cError))
                    return fail(cError);
                extraLink.insert(extraLink.end(), objs.begin(), objs.end());
            }
        }
        else if (depPkg.is_eokas()) {
            collect_eokas_files(File::combinePath(depRoot, "Source"), files);
        }
        else {
            return fail(String::format("dependency '%s' has unsupported package.lang.", dep.name.cstr()));
        }
    }

    String cpp;
    String error;
    if (!compile_to_cpp(files, bin->module, true, cHeaders, cpp, error))
        return fail(error);

    String outDir = File::combinePath(File::combinePath(Process::workingPath(), "Binary"), profile);
    if (!File::ensureDir(outDir))
        return fail(String::format("failed to create '%s'.", outDir.cstr()));

    String cppPath = File::combinePath(outDir, String::format("%s.cpp", bin->name.cstr()));
    FileStream out(cppPath, "w+");
    if (!out.open())
        return fail(String::format("failed to open output file '%s'.", cppPath.cstr()));
    out.write((void*) cpp.cstr(), cpp.length());
    out.close();

    printf("=> Generate C++ source:\n");
    printf("------------------------------------------\n");
    printf("%s", cpp.replace("%", "%%").cstr());
    printf("------------------------------------------\n");
    printf("=> Output: %s\n", cppPath.cstr());

    String compiler = find_host_cxx();
    if (compiler.isEmpty())
        return fail("no host C++ compiler found (set EOKAS_CXX or add cl/g++/clang++ to PATH).");

    String exePath = File::combinePath(outDir, bin->name);
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    exePath += ".exe";
#endif
    if (!host_compile(compiler, cppPath, exePath, extraLink, error))
        return fail(error);
    return spawn_program(exePath, args);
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
        "\nrun [--release] [--bin <name>] [--] [<arg>...]\n"
        "\tBuild and run the current package's entry function.\n"
        "\nrun --file <path> [--] [<arg>...]\n"
        "\tCompile, build, and run a single .eokas file.\n"
    );
}

static String read_text_file(String& filePath) {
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
