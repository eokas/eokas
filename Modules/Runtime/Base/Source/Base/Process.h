#pragma once
#include "./Header.h"
#include "./IO.h"

namespace eokas {
    /*
    =================================================================
    == Process interface
    =================================================================
    */
    class Process {
    public:
        static FileStream open(const String& command, const String& mode);
        static u32_t getPID();
        static String executingPath();
        static String workingPath();
        static int run(const String& command);
        static int run(const String& file, const std::vector<String>& args);
    };
}
