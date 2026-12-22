#include "PackageLayout.h"

#include "Base/IO.h"
#include "Base/Memory.h"
#include "Base/Process.h"
#include "../compiler/Parser.h"

namespace eokas
{
    namespace
    {
        bool contains(const std::vector<String>& items, const String& value)
        {
            for (const String& item : items)
            {
                if (item == value)
                    return true;
            }
            return false;
        }

        bool isPlatformDir(const String& name)
        {
            return name == "Windows" || name == "macOS" || name == "Linux" ||
                name == "iOS" || name == "Android";
        }

        void addUniquePath(std::vector<String>& dirs, const String& path)
        {
            if (path.isEmpty())
                return;
            String abs = File::absolutePath(path);
            for (const String& existing : dirs)
            {
                if (existing == abs)
                    return;
            }
            dirs.push_back(abs);
        }

        void collectNativeRecursive(const String& dir, bool skipPlatformDirs, std::vector<String>& out)
        {
            if (!File::isFolder(dir))
                return;

            auto addExt = [&](const char* ext) {
                StringList files = File::listFileNames(dir, [ext](const String& name) {
                    return name.endsWith(ext);
                });
                for (const String& name : files)
                {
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
            for (const String& name : folders)
            {
                if (skipPlatformDirs && isPlatformDir(name))
                    continue;
                collectNativeRecursive(File::combinePath(dir, name), false, out);
            }
        }

        void collectEokasRecursive(const String& dir, std::vector<String>& out)
        {
            if (!File::isFolder(dir))
                return;

            StringList files = File::listFileNames(dir, [](const String& name) {
                return name.endsWith(".eokas");
            });
            for (const String& name : files)
            {
                String path = File::combinePath(dir, name);
                if (File::isFile(path))
                    out.push_back(File::absolutePath(path));
            }

            StringList folders = File::listFolderNames(dir);
            for (const String& name : folders)
                collectEokasRecursive(File::combinePath(dir, name), out);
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
    }

    String PackageLayout::hostPlatform()
    {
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

    String PackageLayout::binaryDir(const String& pkgRoot, const String& profile)
    {
        return File::combinePath(File::combinePath(pkgRoot, "Binary"), profile);
    }

    String PackageLayout::findLibraryRoot(const char* packageName)
    {
        std::vector<String> candidates;
#ifdef EOKAS_ELANG_LIBRARY_DIR
        candidates.push_back(File::combinePath(String(EOKAS_ELANG_LIBRARY_DIR), packageName));
#endif
        String exeDir = File::basePath(Process::executingPath());
        if (!exeDir.isEmpty())
        {
            // Prefer Elang/Library (../../Library from Binary/<profile>/) over a copy beside the exe.
            String treeLibrary =
                File::combinePath(File::combinePath(exeDir, ".."), File::combinePath("..", "Library"));
            candidates.push_back(File::combinePath(treeLibrary, packageName));
            candidates.push_back(File::combinePath(File::combinePath(exeDir, "Library"), packageName));
        }

        for (const String& root : candidates)
        {
            if (root.isEmpty())
                continue;
            if (File::exists(File::combinePath(root, "eokas.pkg")))
                return root;
        }
        return "";
    }

    String PackageLayout::readSourceText(const String& path)
    {
        FileStream in(path, "rb");
        if (!in.open())
            return "";

        size_t size = in.size();
        MemoryBuffer buffer(size);
        in.read(buffer.data(), buffer.size());
        in.close();
        return String((const char*)buffer.data(), buffer.size());
    }

    bool PackageLayout::collectEokasSources(const String& sourceDir, std::vector<String>& files, String& error)
    {
        files.clear();
        if (!File::isFolder(sourceDir))
            return true;

        StringList folders = File::listFolderNames(sourceDir);
        for (const String& name : folders)
        {
            error = String::format(
                "eokas source directory must be flat; nested file '%s' is not allowed.",
                File::combinePath(sourceDir, name).cstr());
            return false;
        }

        StringList names = File::listFileNames(sourceDir);
        for (const String& name : names)
        {
            if (!name.endsWith(".eokas"))
            {
                error = String::format(
                    "eokas source directory may only contain .eokas files; found '%s'.",
                    name.cstr());
                return false;
            }
            String path = File::absolutePath(File::combinePath(sourceDir, name));
            String stem = File::fileNameWithoutExtension(path);
            if (!Parser::isValidModulePath(stem))
            {
                error = String::format(
                    "'%s': file name (without .eokas) must be a valid ModulePath.",
                    name.cstr());
                return false;
            }
            if (File::isFile(path))
                files.push_back(path);
        }
        return true;
    }

    void PackageLayout::collectEokasFiles(const String& dir, std::vector<String>& files)
    {
        collectEokasRecursive(dir, files);
    }

    bool PackageLayout::checkEokasModules(
        const PackageManifest& pkg,
        const std::vector<String>& files,
        String& error)
    {
        if (!pkg.hasEokas())
            return true;

        std::vector<String> found;
        for (const String& filePath : files)
        {
            String source = readSourceText(filePath);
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
                if (mod == nullptr || mod->name.isEmpty())
                    continue;
                if (!contains(found, mod->name))
                    found.push_back(mod->name);
            }
        }

        for (const String& name : found)
        {
            if (!contains(pkg.eokas.modules, name))
            {
                error = String::format(
                    "eokas source module '%s' is not listed in eokas.modules.",
                    name.cstr());
                return false;
            }
        }
        for (const String& name : pkg.eokas.modules)
        {
            if (!contains(found, name))
            {
                error = String::format(
                    "eokas.modules lists '%s' but the eokas source directory has no such module.",
                    name.cstr());
                return false;
            }
        }
        return true;
    }

    void PackageLayout::collectNativeSources(const PackageManifest& pkg, const String& pkgRoot, std::vector<String>& files)
    {
        String nativeRoot = pkg.nativeSourceRoot(pkgRoot);
        collectNativeRecursive(nativeRoot, true, files);
        collectNativeRecursive(File::combinePath(nativeRoot, hostPlatform()), false, files);
    }

    void PackageLayout::addNativeIncludeDirs(const PackageManifest& pkg, const String& pkgRoot, std::vector<String>& includeDirs)
    {
        String nativeRoot = pkg.nativeSourceRoot(pkgRoot);
        addUniquePath(includeDirs, nativeRoot);
        addUniquePath(includeDirs, File::combinePath(nativeRoot, hostPlatform()));
        addUniquePath(includeDirs, pkgRoot);
    }

    bool PackageLayout::appendNativeHeaders(
        const String& pkgRoot,
        const PackageManifest& pkg,
        std::vector<NativeHeader>& headers,
        String& error)
    {
        for (const auto& kv : pkg.native.modules)
        {
            if (hasHeader(headers, kv.first))
                continue;
            NativeHeader header;
            header.modulePath = kv.first;
            header.headerPath = pkg.nativeHeaderPath(pkgRoot, kv.second);
            if (!File::exists(header.headerPath))
            {
                error = String::format(
                    "native module '%s' header '%s' is not found.",
                    kv.first.cstr(), header.headerPath.cstr());
                return false;
            }
            headers.push_back(header);
        }
        return true;
    }
}
