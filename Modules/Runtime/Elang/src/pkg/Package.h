#ifndef _EOKAS_ELANG_PACKAGE_H_
#define _EOKAS_ELANG_PACKAGE_H_

#include "Base/Header.h"
#include "Base/String.h"

#include <map>

namespace eokas
{
    struct package_bin_t
    {
        String name = "";
        String path = "";
        String module = "";
    };

    struct package_dep_t
    {
        String name = "";
        String path = "";
    };

    struct package_manifest_t
    {
        String name = "";
        String version = "";
        String lang = "";
        std::vector<String> modules = {};
        std::map<String, String> cModules = {};
        std::vector<package_dep_t> dependencies = {};
        std::vector<package_bin_t> bins = {};
        String error = "";

        static bool load_file(const String& path, package_manifest_t& out);
        static bool load_json(const String& source, package_manifest_t& out);

        bool is_eokas() const { return lang == "Eokas@01"; }
        bool is_c11() const { return lang == "C@11"; }
        bool has_module(const String& modulePath) const;
        const package_bin_t* select_bin(const String& name, String& error) const;
    };
}

#endif //_EOKAS_ELANG_PACKAGE_H_
