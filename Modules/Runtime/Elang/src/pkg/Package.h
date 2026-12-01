#ifndef _EOKAS_ELANG_PACKAGE_H_
#define _EOKAS_ELANG_PACKAGE_H_

#include "Base/Header.h"
#include "Base/String.h"

namespace eokas
{
    struct package_bin_t
    {
        String name = "";
        String path = "";
        String module = "";
    };

    struct package_manifest_t
    {
        String name = "";
        std::vector<String> modules = {};
        std::vector<package_bin_t> bins = {};
        String error = "";

        static bool load_file(const String& path, package_manifest_t& out);
        static bool load_json(const String& source, package_manifest_t& out);

        bool has_module(const String& modulePath) const;
        const package_bin_t* select_bin(const String& name, String& error) const;
    };
}

#endif //_EOKAS_ELANG_PACKAGE_H_
