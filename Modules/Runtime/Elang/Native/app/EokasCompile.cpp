#include "EokasCompile.h"

#include "../compiler/Parser.h"
#include "../cpp/CppBackend.h"
#include "../pkg/CxxMapper.h"
#include "../sema/SemaAnalyzer.h"

#include "Base/IO.h"

#include <functional>
#include <map>
#include <memory>
#include <set>
#include <vector>

namespace eokas
{
    namespace
    {
        const char* KERNEL_MODULE_PATH = "eokas.kernel";

        String canonSourcePath(const String& path)
        {
            return File::absolutePath(path).replace("\\", "/");
        }

        bool hasHeader(const std::vector<NativeHeader>& headers, const String& modulePath)
        {
            for (const NativeHeader& header : headers)
            {
                if (header.modulePath == modulePath)
                    return true;
            }
            return false;
        }

        bool appendDirectNativeHeaders(const String& pkgRoot, std::vector<NativeHeader>& headers, String& error)
        {
            PackageManifest pkg;
            if (!PackageManifest::loadFile(File::combinePath(pkgRoot, "eokas.pkg"), pkg))
            {
                error = pkg.error;
                return false;
            }
            if (pkg.hasNative() && !PackageLayout::appendNativeHeaders(pkgRoot, pkg, headers, error))
                return false;

            for (const PackageDep& dep : pkg.dependencies)
            {
                String depRoot = File::absolutePath(File::combinePath(pkgRoot, dep.path));
                String depPkgPath = File::combinePath(depRoot, "eokas.pkg");
                if (!File::exists(depPkgPath))
                {
                    error = String::format(
                        "dependency '%s' path '%s' is not a package root (missing eokas.pkg).",
                        dep.name.cstr(), dep.path.cstr());
                    return false;
                }
                PackageManifest depPkg;
                if (!PackageManifest::loadFile(depPkgPath, depPkg))
                {
                    error = String::format("dependency '%s': %s", dep.name.cstr(), depPkg.error.cstr());
                    return false;
                }
                if (!depPkg.hasNative())
                    continue;
                if (!PackageLayout::appendNativeHeaders(depRoot, depPkg, headers, error))
                    return false;
            }
            return true;
        }
    }

    bool compileToCpp(const EokasCompileInput& input, String& cpp, String& error)
    {
        cpp = "";
        error = "";

        std::vector<std::unique_ptr<Parser>> parsers;
        std::map<String, std::vector<AstNodeModule*>> moduleFragments;
        std::map<String, std::vector<AstNodeModule*>> fileModules;

        std::vector<String> filesToParse = input.files;
        String kernelRoot = PackageLayout::findLibraryRoot("eokas.kernel");
        if (kernelRoot.isEmpty())
        {
            error = "failed to locate the eokas.kernel package (Library/eokas.kernel).";
            return false;
        }
        PackageManifest kernelPkg;
        if (!PackageManifest::loadFile(File::combinePath(kernelRoot, "eokas.pkg"), kernelPkg))
        {
            error = kernelPkg.error;
            return false;
        }
        std::vector<String> kernelFiles;
        PackageLayout::collectEokasFiles(kernelPkg.eokasSourceRoot(kernelRoot), kernelFiles);
        if (kernelFiles.empty())
        {
            error = "eokas.kernel package has no .eokas files in its eokas source directory.";
            return false;
        }
        for (size_t i = 0; i < kernelFiles.size(); i++)
        {
            const String& kf = kernelFiles[kernelFiles.size() - 1 - i];
            const String kfCanon = canonSourcePath(kf);
            bool present = false;
            for (const String& existing : filesToParse)
            {
                if (canonSourcePath(existing) == kfCanon)
                {
                    present = true;
                    break;
                }
            }
            if (!present)
                filesToParse.insert(filesToParse.begin(), kf);
        }

        std::set<String> parsedFiles;
        for (const String& filePath : filesToParse)
        {
            const String pathCanon = canonSourcePath(filePath);
            if (parsedFiles.find(pathCanon) != parsedFiles.end())
                continue;
            parsedFiles.insert(pathCanon);

            String source = PackageLayout::readSourceText(filePath);
            parsers.push_back(std::make_unique<Parser>());
            Parser& parser = *parsers.back();
            parser.setSourceFile(pathCanon);
            std::vector<AstNodeModule*> mods = parser.parseAll(source.cstr());
            if (mods.empty())
            {
                error = parser.error().isEmpty()
                    ? String::format("failed to parse '%s'.", filePath.cstr())
                    : parser.error();
                return false;
            }

            fileModules[filePath] = mods;
            for (AstNodeModule* node : mods)
                moduleFragments[node->name].push_back(node);
        }

        if (moduleFragments.empty())
        {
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
            for (AstNodeModule* m : fragIt->second)
            {
                for (auto& imp : m->imports)
                    scheduleModule(imp.second->target);
            }
            moduleOrder.push_back(path);
            scheduled.insert(path);
        };
        for (auto& kv : moduleFragments)
            scheduleModule(kv.first);

        String entryName = input.entryModule;
        if (entryName.isEmpty() && !input.files.empty())
        {
            auto entryIter = fileModules.find(input.files.front());
            if (entryIter != fileModules.end() && !entryIter->second.empty())
                entryName = entryIter->second.front()->name;
        }
        if (entryName.isEmpty())
            entryName = "<main>";

        SemaProgram program;
        if (input.requireEntry)
            program.entryModulePath = entryName;

        auto analyzeFragments = [&](const String& modPath) {
            auto fragIt = moduleFragments.find(modPath);
            if (fragIt == moduleFragments.end())
                return;
            std::vector<AstNodeModule*>& frags = fragIt->second;
            for (size_t i = 0; i < frags.size(); i++)
            {
                SemaAnalyzer analyzer(&program);
                analyzer.analyze(frags[i], i > 0);
            }
        };

        std::vector<NativeHeader> headers;
        if (!appendDirectNativeHeaders(kernelRoot, headers, error))
            return false;
        for (const NativeHeader& header : input.headers)
        {
            if (!hasHeader(headers, header.modulePath))
                headers.push_back(header);
        }

        CxxMapper mapper;
        std::vector<SemaModule*> cModules;
        for (const NativeHeader& header : headers)
        {
            if (!mapper.bindFile(&program, header.modulePath, header.headerPath, error))
                return false;
            SemaModule* cmod = program.getModule(header.modulePath);
            if (cmod != nullptr)
                cModules.push_back(cmod);
        }

        analyzeFragments(KERNEL_MODULE_PATH);
        SemaModule* kernelMod = program.getModule(KERNEL_MODULE_PATH);
        if (kernelMod == nullptr || !kernelMod->ok())
        {
            error = kernelMod != nullptr
                ? kernelMod->diagnostics().dump()
                : String("eokas.kernel module was not analyzed.");
            return false;
        }
        String bindError;
        if (!program.builtins().bindFromKernel(kernelMod, bindError))
        {
            error = bindError;
            return false;
        }

        for (const String& modPath : moduleOrder)
        {
            if (modPath == KERNEL_MODULE_PATH)
                continue;
            analyzeFragments(modPath);
        }

        SemaModule* mainModule = program.getModule(entryName);
        if (mainModule == nullptr)
        {
            error = String::format("main module '%s' was not analyzed.", entryName.cstr());
            return false;
        }

        String allDiags;
        for (auto& kv : program.allModules())
        {
            SemaModule* mod = kv.second;
            if (mod == nullptr || mod->ok())
                continue;
            allDiags += mod->diagnostics().dump();
        }
        if (!allDiags.isEmpty())
        {
            error = allDiags;
            return false;
        }

        if (input.requireEntry)
        {
            bool hasEntry = false;
            for (SemaDecl* decl : mainModule->toplevels())
            {
                if (decl != nullptr &&
                    decl->kind == SemaDeclKind::FUNC &&
                    decl->func != nullptr &&
                    decl->func->isMain)
                {
                    hasEntry = true;
                    break;
                }
            }
            if (!hasEntry)
            {
                error = String::format(
                    "entry module '%s' must define 'func main(val args: Ref<String>) -> I32'.",
                    entryName.cstr());
                return false;
            }
        }

        std::vector<SemaModule*> ordered;
        if (kernelMod != nullptr)
            ordered.push_back(kernelMod);
        for (SemaModule* cmod : cModules)
        {
            if (cmod != nullptr)
                ordered.push_back(cmod);
        }
        for (const String& modPath : moduleOrder)
        {
            if (modPath == KERNEL_MODULE_PATH)
                continue;
            SemaModule* mod = program.getModule(modPath);
            if (mod != nullptr)
                ordered.push_back(mod);
        }

        CppBackend backend;
        cpp = backend.generateProgram(ordered);
        if (cpp.isEmpty())
        {
            String genDiags;
            for (SemaModule* mod : ordered)
            {
                if (mod == nullptr || mod->diagnostics().count() == 0)
                    continue;
                genDiags += mod->diagnostics().dump();
            }
            error = !genDiags.isEmpty()
                ? genDiags
                : (backend.error().isEmpty() ? String("failed to generate C++.") : backend.error());
            return false;
        }
        return true;
    }
}
