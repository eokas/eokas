#pragma once
#include "./Hom.h"

namespace eokas {
    struct JSON {
        static String stringify(const HomNode& json);
        static HomNode parse(const String& source);
        static bool isValid(const String& source);
    };
}
