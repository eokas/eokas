#ifndef _EOKAS_ELANG_PACKAGE_BUILD_H_
#define _EOKAS_ELANG_PACKAGE_BUILD_H_

#include "Base/String.h"

#include <vector>

namespace eokas
{
    struct BuildRequest
    {
        bool release = false;
        bool run = false;
        std::vector<String> args = {};
    };

    // exitCode is the child process status when run is set and the build succeeds.
    // On failure, error is set and the return value is false.
    bool buildCurrentPackage(const BuildRequest& request, int& exitCode, String& error);
    bool compileSourceFile(
        const String& file,
        bool run,
        const std::vector<String>& args,
        int& exitCode,
        String& error);
}

#endif //_EOKAS_ELANG_PACKAGE_BUILD_H_
