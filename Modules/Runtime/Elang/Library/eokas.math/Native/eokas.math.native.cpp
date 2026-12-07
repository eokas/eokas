#include "eokas.math.native.hpp"

#include <cmath>
#include <cstdlib>
#include <ctime>

extern "C" {

float mathSin(float x)
{
    return std::sin(x);
}

float mathCos(float x)
{
    return std::cos(x);
}

float mathTan(float x)
{
    return std::tan(x);
}

float mathAcos(float x)
{
    return std::acos(x);
}

float mathAsin(float x)
{
    return std::asin(x);
}

float mathAtan2(float y, float x)
{
    return std::atan2(y, x);
}

float mathSqrt(float x)
{
    return std::sqrt(x);
}

float mathRandom()
{
    static bool seeded = false;
    if (!seeded)
    {
        std::srand(static_cast<unsigned>(std::time(nullptr) % 1024));
        seeded = true;
    }
    return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
}

}
