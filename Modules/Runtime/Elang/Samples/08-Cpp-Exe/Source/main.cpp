#include "math.hpp"
#include "dyn.hpp"

int main()
{
    return cxx_add(cxx_dyn_add(10, 10), cxx_dyn_mul(11, 2));
}
