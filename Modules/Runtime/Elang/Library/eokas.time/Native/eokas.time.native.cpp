#include "eokas.time.native.hpp"
#include <ctime>

extern "C" int64_t unixNow()
{
    return static_cast<int64_t>(std::time(nullptr));
}
