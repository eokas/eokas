#include "NativeBuild.h"

#include "HostToolchain.h"
#include "PackageLayout.h"

#include "Base/IO.h"
#include "Base/Memory.h"

namespace eokas
{
    namespace
    {
        bool copyFileTo(const String& from, const String& to, String& error)
        {
            FileStream in(from, "rb");
            if (!in.open())
            {
                error = String::format("failed to read '%s'.", from.cstr());
                return false;
            }
            size_t size = in.size();
            MemoryBuffer buffer(size);
            if (size > 0)
                in.read(buffer.data(), buffer.size());
            in.close();

            FileStream out(to, "wb");
            if (!out.open())
            {
                error = String::format("failed to write '%s'.", to.cstr());
                return false;
            }
            if (size > 0)
                out.write(buffer.data(), buffer.size());
            out.close();
            return true;
        }

        String nativeObjectPath(const String& srcFile, const String& pkgRoot, const String& outDir)
        {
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
            return File::combinePath(outDir, File::fileNameWithoutExtension(rel) + HostToolchain::objectExtension());
        }

        void finishArtifact(
            PackageTargetKind kind,
            const HostCxx& cxx,
            const String& outPath,
            const std::vector<String>& extraLink,
            NativeArtifact& artifact)
        {
            if (kind == PackageTargetKind::Executable)
            {
                artifact.runtimeFile = outPath;
                return;
            }
            if (kind == PackageTargetKind::Dynamic)
            {
                artifact.runtimeFile = outPath;
                if (!cxx.msvc)
                    artifact.linkFile = outPath;
                else if (outPath.endsWith(".dll"))
                    artifact.linkFile = outPath.substr(0, outPath.length() - 4) + ".lib";
                else
                    artifact.linkFile = outPath + ".lib";
            }
            else
            {
                artifact.linkFile = outPath;
            }
            artifact.linkClosure = extraLink;
            artifact.linkClosure.push_back(artifact.linkFile);
        }
    }

    bool copyDynamicRuntime(
        const NativeArtifact& artifact,
        PackageTargetKind kind,
        const String& destDir,
        String& error)
    {
        if (kind != PackageTargetKind::Dynamic || artifact.runtimeFile.isEmpty())
            return true;
        if (!File::ensureDir(destDir))
        {
            error = String::format("failed to create '%s'.", destDir.cstr());
            return false;
        }
        return copyFileTo(
            artifact.runtimeFile,
            File::combinePath(destDir, File::fileName(artifact.runtimeFile)),
            error);
    }

    bool buildNative(
        const PackageManifest& pkg,
        const String& pkgRoot,
        const String& outDir,
        PackageTargetKind linkKind,
        const std::vector<String>& includeDirs,
        const std::vector<String>& extraLink,
        NativeArtifact& artifact,
        String& error)
    {
        artifact = NativeArtifact();
        std::vector<String> files;
        PackageLayout::collectNativeSources(pkg, pkgRoot, files);
        if (files.empty())
        {
            if (pkg.isExecutable() && !pkg.hasEokas())
            {
                error = String::format(
                    "native executable package '%s' has no source files.", pkg.name.cstr());
                return false;
            }
            artifact.linkClosure = extraLink;
            return true;
        }

        if (!File::ensureDir(outDir))
        {
            error = String::format("failed to create '%s'.", outDir.cstr());
            return false;
        }

        HostCxx cxx;
        if (!HostToolchain::find(cxx, error))
            return false;

        std::vector<HostCompileUnit> units;
        for (const String& file : files)
        {
            HostCompileUnit unit;
            unit.source = file;
            unit.object = nativeObjectPath(file, pkgRoot, outDir);
            units.push_back(unit);
        }

        HostCompileOptions options;
        options.standard = pkg.cxxYear();
        options.includeDirs = includeDirs;
        options.dynamicLibrary = linkKind == PackageTargetKind::Dynamic;
        options.label = pkg.native.engine;
        if (!HostToolchain::compile(cxx, options, units, error))
            return false;

        std::vector<String> objects;
        for (const HostCompileUnit& unit : units)
            objects.push_back(unit.object);

        String outPath = File::combinePath(outDir, HostToolchain::artifactFileName(pkg.artifactName(), linkKind));
        if (!HostToolchain::link(cxx, linkKind, objects, extraLink, outPath, error))
            return false;

        finishArtifact(linkKind, cxx, outPath, extraLink, artifact);
        return true;
    }
}
