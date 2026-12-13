#ifndef _EOKAS_ELANG_HOST_TOOLCHAIN_H_
#define _EOKAS_ELANG_HOST_TOOLCHAIN_H_

#include "../pkg/Package.h"

#include <vector>

namespace eokas
{
    struct HostCxx
    {
        String command = "";
        bool msvc = false;
    };

    struct HostCompileUnit
    {
        String source = "";
        String object = "";
    };

    struct HostCompileOptions
    {
        // ISO C++ year: "11", "14", "17", "20", "23". Generated Eokas code uses "20".
        String standard = "17";
        std::vector<String> includeDirs = {};
        bool dynamicLibrary = false;
        // Empty prints "Host compile object". Otherwise "Host <label> compile".
        String label = "";
    };

    String shellQuote(const String& value);

    class HostToolchain
    {
    public:
        static bool find(HostCxx& out, String& error);
        static String objectExtension();
        static String artifactFileName(const String& name, PackageTargetKind kind);

        static bool compile(
            const HostCxx& cxx,
            const HostCompileOptions& options,
            const std::vector<HostCompileUnit>& units,
            String& error);

        static bool link(
            const HostCxx& cxx,
            PackageTargetKind kind,
            const std::vector<String>& objects,
            const std::vector<String>& extra,
            const String& output,
            String& error);
    };
}

#endif //_EOKAS_ELANG_HOST_TOOLCHAIN_H_
