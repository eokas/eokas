#include "PackageBuild.h"

#include "EokasCompile.h"
#include "HostToolchain.h"
#include "NativeBuild.h"
#include "PackageGraph.h"
#include "PackageLayout.h"

#include "../compiler/Parser.h"

#include "Base/IO.h"
#include "Base/Process.h"

#include <cstdio>
#include <map>

namespace eokas
{
    namespace
    {
        struct NativeRecord
        {
            NativeArtifact artifact;
            PackageTargetKind manifestKind = PackageTargetKind::Static;
        };

        struct NativeCache
        {
            String profile;
            std::map<String, NativeRecord> records;
        };

        void appendLinks(std::vector<String>& dest, const std::vector<String>& more)
        {
            dest.insert(dest.end(), more.begin(), more.end());
        }

        bool isTopLevelMain(AstNode* item)
        {
            if (item == nullptr)
                return false;
            if (item->category == AstCategory::FUNC_DEF)
                return static_cast<AstNodeFuncDef*>(item)->name == "main";
            if (item->category == AstCategory::SYMBOL_DEF)
            {
                auto* sdf = static_cast<AstNodeSymbolDef*>(item);
                return sdf->name == "main"
                    && sdf->value != nullptr
                    && sdf->value->category == AstCategory::FUNC_DEF;
            }
            return false;
        }

        bool findPackageEntryModule(
            const std::vector<String>& files,
            const PackageManifest& pkg,
            String& entryModule,
            String& error)
        {
            entryModule = "";
            std::vector<String> found;
            for (const String& filePath : files)
            {
                String source = PackageLayout::readSourceText(filePath);
                Parser parser;
                std::vector<AstNodeModule*> mods = parser.parseAll(source.cstr());
                if (mods.empty())
                {
                    error = parser.error().isEmpty()
                        ? String::format("failed to parse '%s'.", filePath.cstr())
                        : parser.error();
                    return false;
                }
                for (AstNodeModule* mod : mods)
                {
                    if (mod == nullptr || !pkg.hasModule(mod->name))
                        continue;
                    for (AstNode* item : mod->items)
                    {
                        if (isTopLevelMain(item))
                            found.push_back(mod->name);
                    }
                }
            }
            if (found.empty())
            {
                error = "package must define 'func main(val args: Array<String>) -> I32'.";
                return false;
            }
            if (found.size() != 1)
            {
                error = "package has more than one entry function 'main'.";
                return false;
            }
            entryModule = found[0];
            return true;
        }

        bool writePackageLock(const PackageManifest& pkg, const String& pkgRoot, String& error)
        {
            String lockPath = File::combinePath(pkgRoot, "eokas.lock");
            if (File::exists(lockPath))
            {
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

        bool writeCppSource(const String& cppPath, const String& cpp, String& error)
        {
            FileStream out(cppPath, "w+");
            if (!out.open())
            {
                error = String::format("failed to open output file '%s'.", cppPath.cstr());
                return false;
            }
            out.write((void*)cpp.cstr(), cpp.length());
            out.close();
            printf("=> Generate C++ source:\n");
            printf("------------------------------------------\n");
            printf("%s", cpp.replace("%", "%%").cstr());
            printf("------------------------------------------\n");
            printf("=> Output: %s\n", cppPath.cstr());
            return true;
        }

        int spawnProgram(const String& exePath, const std::vector<String>& args)
        {
            String cmd = shellQuote(exePath);
            for (const String& arg : args)
            {
                cmd += " ";
                cmd += shellQuote(arg);
            }
            printf("=> Run: %s\n", cmd.cstr());
            return Process::run(exePath, args);
        }

        bool ensureNative(
            const PackageManifest& pkg,
            const String& pkgRoot,
            const std::vector<PackageDep>& deps,
            PackageTargetKind linkKind,
            NativeCache& cache,
            NativeArtifact& artifact,
            String& error)
        {
            String root = File::absolutePath(pkgRoot);
            auto cached = cache.records.find(root);
            if (cached != cache.records.end())
            {
                artifact = cached->second.artifact;
                return true;
            }

            std::vector<String> includeDirs;
            PackageLayout::addNativeIncludeDirs(pkg, root, includeDirs);
            std::vector<String> extraLink;
            String bin = PackageLayout::binaryDir(root, cache.profile);
            for (const PackageDep& dep : deps)
            {
                String depRoot = File::absolutePath(File::combinePath(root, dep.path));
                auto it = cache.records.find(depRoot);
                if (it == cache.records.end())
                    continue;
                PackageManifest depPkg;
                if (!PackageManifest::loadFile(File::combinePath(depRoot, "eokas.pkg"), depPkg))
                {
                    error = String::format("dependency '%s': %s", dep.name.cstr(), depPkg.error.cstr());
                    return false;
                }
                PackageLayout::addNativeIncludeDirs(depPkg, depRoot, includeDirs);
                appendLinks(extraLink, it->second.artifact.linkClosure);
                if (!copyDynamicRuntime(it->second.artifact, it->second.manifestKind, bin, error))
                    return false;
            }

            if (!buildNative(pkg, root, bin, linkKind, includeDirs, extraLink, artifact, error))
                return false;

            NativeRecord record;
            record.artifact = artifact;
            record.manifestKind = pkg.target.kind;
            cache.records[root] = record;
            return true;
        }

        bool buildNativeClosure(const std::vector<ResolvedPackage>& order, NativeCache& cache, String& error)
        {
            for (const ResolvedPackage& node : order)
            {
                if (!node.manifest.hasNative())
                    continue;
                NativeArtifact artifact;
                if (!ensureNative(
                        node.manifest,
                        node.root,
                        node.manifest.dependencies,
                        node.manifest.target.kind,
                        cache,
                        artifact,
                        error))
                    return false;
            }
            return true;
        }

        bool buildKernelNative(NativeCache& cache, NativeArtifact& artifact, PackageTargetKind& kind, String& error)
        {
            artifact = NativeArtifact();
            kind = PackageTargetKind::Static;
            String root = PackageLayout::findLibraryRoot("eokas.kernel");
            if (root.isEmpty())
            {
                error = "failed to locate the eokas.kernel package (Library/eokas.kernel).";
                return false;
            }
            PackageManifest pkg;
            if (!PackageManifest::loadFile(File::combinePath(root, "eokas.pkg"), pkg))
            {
                error = pkg.error;
                return false;
            }
            std::vector<ResolvedPackage> libs;
            if (!resolveLibraries(root, pkg, libs, error))
                return false;
            if (!buildNativeClosure(libs, cache, error))
                return false;
            kind = pkg.target.kind;
            if (!pkg.hasNative())
                return true;
            return ensureNative(pkg, root, pkg.dependencies, pkg.target.kind, cache, artifact, error);
        }

        bool copyClosureRuntimes(
            const std::vector<ResolvedPackage>& order,
            const NativeCache& cache,
            const String& destDir,
            String& error)
        {
            for (const ResolvedPackage& node : order)
            {
                auto it = cache.records.find(node.root);
                if (it == cache.records.end())
                    continue;
                if (!copyDynamicRuntime(it->second.artifact, it->second.manifestKind, destDir, error))
                    return false;
            }
            return true;
        }

        String singleFileExecutable(const String& cppPath)
        {
            String exe = cppPath;
            if (exe.endsWith(".cpp"))
                exe = exe.substr(0, exe.length() - 4);
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
            if (!exe.endsWith(".exe"))
                exe += ".exe";
#endif
            return exe;
        }

        String singleFileObject(const String& exePath)
        {
            String stem = exePath;
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
            if (stem.endsWith(".exe"))
                stem = stem.substr(0, stem.length() - 4);
#endif
            return stem + HostToolchain::objectExtension();
        }
    }

    bool compileSourceFile(
        const String& file,
        bool run,
        const std::vector<String>& args,
        int& exitCode,
        String& error)
    {
        exitCode = 0;
        printf("=> Source file: %s\n", file.cstr());

        EokasCompileInput input;
        input.files.push_back(File::absolutePath(file));
        input.requireEntry = run;
        String cpp;
        if (!compileToCpp(input, cpp, error))
            return false;

        String cppPath = String::format("%s.cpp", file.cstr());
        if (!writeCppSource(cppPath, cpp, error))
            return false;
        if (!run)
            return true;

        HostCxx cxx;
        if (!HostToolchain::find(cxx, error))
            return false;

        NativeCache cache;
        cache.profile = "debug";
        NativeArtifact kernel;
        PackageTargetKind kernelKind = PackageTargetKind::Static;
        if (!buildKernelNative(cache, kernel, kernelKind, error))
            return false;

        String exePath = singleFileExecutable(cppPath);
        HostCompileUnit unit;
        unit.source = cppPath;
        unit.object = singleFileObject(exePath);
        HostCompileOptions options;
        options.standard = "20";
        if (!HostToolchain::compile(cxx, options, { unit }, error))
            return false;
        if (!HostToolchain::link(
                cxx,
                PackageTargetKind::Executable,
                { unit.object },
                kernel.linkClosure,
                exePath,
                error))
            return false;

        exitCode = spawnProgram(exePath, args);
        return true;
    }

    bool buildCurrentPackage(const BuildRequest& request, int& exitCode, String& error)
    {
        exitCode = 0;
        String pkgRoot = Process::workingPath();
        String pkgPath = File::combinePath(pkgRoot, "eokas.pkg");
        if (!File::exists(pkgPath))
        {
            error = "current directory is not a package root (missing eokas.pkg).";
            return false;
        }

        PackageManifest pkg;
        if (!PackageManifest::loadFile(pkgPath, pkg))
        {
            error = pkg.error;
            return false;
        }
        if (request.run && !pkg.isExecutable())
        {
            error = "package is not executable: target.kind is not 'executable'.";
            return false;
        }
        if (!writePackageLock(pkg, pkgRoot, error))
            return false;

        String profile = request.release ? "release" : "debug";
        String outDir = PackageLayout::binaryDir(pkgRoot, profile);
        if (!File::ensureDir(outDir))
        {
            error = String::format("failed to create '%s'.", outDir.cstr());
            return false;
        }

        std::vector<PackageDep> rootDeps = pkg.dependencies;
        rootDeps.insert(rootDeps.end(), pkg.devDependencies.begin(), pkg.devDependencies.end());

        if (!pkg.hasEokas())
        {
            std::vector<String> eokasFiles;
            PackageLayout::collectEokasFiles(pkg.eokasSourceRoot(pkgRoot), eokasFiles);
            if (!eokasFiles.empty())
            {
                error = "native-only package must not contain .eokas files in the default eokas source directory.";
                return false;
            }
            std::vector<ResolvedPackage> libs;
            if (!resolveLibraries(pkgRoot, pkg, libs, error))
                return false;
            NativeCache cache;
            cache.profile = profile;
            if (!buildNativeClosure(libs, cache, error))
                return false;
            NativeArtifact artifact;
            if (!ensureNative(pkg, pkgRoot, rootDeps, pkg.target.kind, cache, artifact, error))
                return false;
            if (!copyClosureRuntimes(libs, cache, outDir, error))
                return false;
            if (request.run)
                exitCode = spawnProgram(artifact.runtimeFile, request.args);
            return true;
        }

        if (!pkg.hasNative())
        {
            std::vector<String> nativeFiles;
            PackageLayout::collectNativeSources(pkg, pkgRoot, nativeFiles);
            if (!nativeFiles.empty())
            {
                error = "eokas-only package has native sources; add a 'native' object to eokas.pkg.";
                return false;
            }
        }

        std::vector<String> packageFiles;
        String sourceDir = pkg.eokasSourceRoot(pkgRoot);
        if (!PackageLayout::collectEokasSources(sourceDir, packageFiles, error))
            return false;
        if (!PackageLayout::checkEokasModules(pkg, packageFiles, error))
            return false;

        String entryModule;
        if (pkg.isExecutable() && !findPackageEntryModule(packageFiles, pkg, entryModule, error))
            return false;

        std::vector<ResolvedPackage> libs;
        if (!resolveLibraries(pkgRoot, pkg, libs, error))
            return false;

        NativeCache cache;
        cache.profile = profile;
        NativeArtifact kernel;
        PackageTargetKind kernelKind = PackageTargetKind::Static;
        if (!buildKernelNative(cache, kernel, kernelKind, error))
            return false;
        if (!buildNativeClosure(libs, cache, error))
            return false;

        NativeArtifact selfNative;
        bool builtSelfNative = false;
        if (pkg.hasNative())
        {
            PackageTargetKind nativeKind = pkg.isExecutable()
                ? PackageTargetKind::Static
                : pkg.target.kind;
            if (!ensureNative(pkg, pkgRoot, rootDeps, nativeKind, cache, selfNative, error))
                return false;
            builtSelfNative = true;
            if (!copyDynamicRuntime(selfNative, pkg.target.kind, outDir, error))
                return false;
        }

        if (!copyDynamicRuntime(kernel, kernelKind, outDir, error))
            return false;
        if (!copyClosureRuntimes(libs, cache, outDir, error))
            return false;

        std::vector<String> files = packageFiles;
        std::vector<NativeHeader> headers;
        if (pkg.hasNative() && !PackageLayout::appendNativeHeaders(pkgRoot, pkg, headers, error))
            return false;
        for (const ResolvedPackage& node : libs)
        {
            if (node.manifest.hasEokas())
                PackageLayout::collectEokasFiles(node.manifest.eokasSourceRoot(node.root), files);
            if (node.manifest.hasNative() &&
                !PackageLayout::appendNativeHeaders(node.root, node.manifest, headers, error))
                return false;
        }

        EokasCompileInput input;
        input.files = files;
        input.entryModule = entryModule;
        input.requireEntry = pkg.isExecutable();
        input.headers = headers;
        String cpp;
        if (!compileToCpp(input, cpp, error))
            return false;

        String name = pkg.artifactName();
        String cppPath = File::combinePath(outDir, String::format("%s.cpp", name.cstr()));
        if (!writeCppSource(cppPath, cpp, error))
            return false;

        HostCxx cxx;
        if (!HostToolchain::find(cxx, error))
            return false;

        HostCompileUnit unit;
        unit.source = cppPath;
        unit.object = File::combinePath(outDir, name + HostToolchain::objectExtension());
        HostCompileOptions options;
        options.standard = "20";
        if (!HostToolchain::compile(cxx, options, { unit }, error))
            return false;

        if (pkg.hasNative() && pkg.isLibrary())
            return true;

        std::vector<String> extraLink;
        appendLinks(extraLink, kernel.linkClosure);
        if (builtSelfNative)
            appendLinks(extraLink, selfNative.linkClosure);
        for (const ResolvedPackage& node : libs)
        {
            auto it = cache.records.find(node.root);
            if (it == cache.records.end())
                continue;
            appendLinks(extraLink, it->second.artifact.linkClosure);
        }

        String outPath = File::combinePath(outDir, HostToolchain::artifactFileName(name, pkg.target.kind));
        if (!HostToolchain::link(cxx, pkg.target.kind, { unit.object }, extraLink, outPath, error))
            return false;
        if (request.run)
            exitCode = spawnProgram(outPath, request.args);
        return true;
    }
}
