#include "eokas.base.native.hpp"

#include <cstdio>
#include <cstdlib>
#include <ctime>

extern "C" {

int64_t unixNow()
{
    return static_cast<int64_t>(std::time(nullptr));
}

const char* f64ToString(double v)
{
    static char buf[64];
    std::snprintf(buf, sizeof(buf), "%.17g", v);
    return buf;
}

double stringToF64(const char* s)
{
    if (s == nullptr || s[0] == '\0')
        return 0.0;
    return std::strtod(s, nullptr);
}

}
