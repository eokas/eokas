#ifndef _EOKAS_ELANG_PACKAGE_H_
#define _EOKAS_ELANG_PACKAGE_H_

#include "Base/Header.h"
#include "Base/String.h"

#include <map>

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

    struct PackageManifest
    {
        String name = "";
        String version = "";
        String lang = "";
        std::vector<String> modules = {};
        std::map<String, String> cModules = {};
        std::vector<PackageDep> dependencies = {};
        PackageTarget target;
        String error = "";

        static bool loadFile(const String& path, PackageManifest& out);
        static bool loadJson(const String& source, PackageManifest& out);

        bool isEokas() const { return lang == "Eokas@01"; }
        bool isCxx() const;
        String cxxYear() const;
        bool hasModule(const String& modulePath) const;
        bool isExecutable() const { return target.kind == PackageTargetKind::Executable; }
        bool isLibrary() const {
            return target.kind == PackageTargetKind::Static || target.kind == PackageTargetKind::Dynamic;
        }
        String artifactName() const;
    };
}

#endif //_EOKAS_ELANG_PACKAGE_H_
