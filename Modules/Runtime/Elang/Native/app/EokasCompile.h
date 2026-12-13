#ifndef _EOKAS_ELANG_EOKAS_COMPILE_H_
#define _EOKAS_ELANG_EOKAS_COMPILE_H_

#include "PackageLayout.h"

#include <vector>

namespace eokas
{
    struct EokasCompileInput
    {
        // Package and dependency sources. Kernel sources are added by the compiler.
        std::vector<String> files = {};
        String entryModule = "";
        bool requireEntry = false;
        // Package and dependency native headers. Kernel headers are added by the compiler.
        std::vector<NativeHeader> headers = {};
    };

    bool compileToCpp(const EokasCompileInput& input, String& cpp, String& error);
}

#endif //_EOKAS_ELANG_EOKAS_COMPILE_H_
