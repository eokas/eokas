#ifndef _EOKAS_ELANG_PACKAGE_H_
#define _EOKAS_ELANG_PACKAGE_H_

#include "Base/Header.h"
#include "Base/String.h"

#include <map>
#include <vector>

namespace eokas
{
    enum class PackageTargetKind
    {
        Static,
        Dynamic,
        Executable
    };

    struct PackageTarget
    {
        String name = "";
        PackageTargetKind kind = PackageTargetKind::Static;
    };

    struct PackageDep
    {
        String name = "";
        String path = "";
    };

    struct PackageEokasSection
    {
        bool present = false;
        String engine = "";
        String source = "./Source/";
        std::vector<String> modules = {};
    };

    struct PackageNativeSection
    {
        bool present = false;
        String engine = "";
        String source = "./Native/";
        std::map<String, String> modules = {};
    };

    struct PackageManifest
    {
        String name = "";
        String version = "";
        String description = "";
        PackageEokasSection eokas;
        PackageNativeSection native;
        std::vector<PackageDep> dependencies = {};
        std::vector<PackageDep> devDependencies = {};
        PackageTarget target;
        String error = "";

        static bool loadFile(const String& path, PackageManifest& out);
        static bool loadJson(const String& source, PackageManifest& out);

        bool hasEokas() const { return eokas.present; }
        bool hasNative() const { return native.present; }
        bool isMixed() const { return eokas.present && native.present; }
        String cxxYear() const;
        bool hasModule(const String& modulePath) const;
        bool isExecutable() const { return target.kind == PackageTargetKind::Executable; }
        bool isLibrary() const {
            return target.kind == PackageTargetKind::Static || target.kind == PackageTargetKind::Dynamic;
        }
        String artifactName() const;
        String eokasSourceRoot(const String& pkgRoot) const;
        String nativeSourceRoot(const String& pkgRoot) const;
        String nativeHeaderPath(const String& pkgRoot, const String& header) const;
    };

    struct PackageLockEntry
    {
        String name = "";
        String version = "";
        String path = "";
    };

    struct PackageLock
    {
        int lockVersion = 1;
        std::vector<PackageLockEntry> packages = {};
        String error = "";

        static bool loadFile(const String& path, PackageLock& out);
        static bool loadJson(const String& source, PackageLock& out);
        static bool saveFile(const String& path, const PackageLock& lock, String& error);
        static PackageLock fromDeps(const PackageManifest& pkg, const String& pkgRoot, String& error);
        bool matches(const PackageManifest& pkg, const String& pkgRoot, String& error) const;
    };
}

#endif //_EOKAS_ELANG_PACKAGE_H_
