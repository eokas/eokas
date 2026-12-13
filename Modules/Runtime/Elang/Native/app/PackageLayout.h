#ifndef _EOKAS_ELANG_PACKAGE_LAYOUT_H_
#define _EOKAS_ELANG_PACKAGE_LAYOUT_H_

#include "../pkg/Package.h"

#include <vector>

namespace eokas
{
    struct NativeHeader
    {
        String modulePath = "";
        String headerPath = "";
    };

    class PackageLayout
    {
    public:
        static String hostPlatform();
        static String binaryDir(const String& pkgRoot, const String& profile);
        static String findLibraryRoot(const char* packageName);

        // Reads a source file as bytes. Returns an empty string when the file cannot be opened.
        static String readSourceText(const String& path);

        // Flat Source/: only .eokas files, and each stem is a ModulePath.
        // A missing directory yields an empty list.
        static bool collectEokasSources(const String& sourceDir, std::vector<String>& files, String& error);

        // Every .eokas file under dir, including nested ones. No layout checks.
        static void collectEokasFiles(const String& dir, std::vector<String>& files);

        // Declared ModulePath set must equal eokas.modules. No-op when the package has no eokas section.
        static bool checkEokasModules(
            const PackageManifest& pkg,
            const std::vector<String>& files,
            String& error);

        static void collectNativeSources(const PackageManifest& pkg, const String& pkgRoot, std::vector<String>& files);
        static void addNativeIncludeDirs(const PackageManifest& pkg, const String& pkgRoot, std::vector<String>& includeDirs);

        // Appends this package's native.modules headers. Skips module paths already present.
        static bool appendNativeHeaders(
            const String& pkgRoot,
            const PackageManifest& pkg,
            std::vector<NativeHeader>& headers,
            String& error);
    };
}

#endif //_EOKAS_ELANG_PACKAGE_LAYOUT_H_
