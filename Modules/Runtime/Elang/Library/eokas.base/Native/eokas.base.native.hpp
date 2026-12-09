#pragma once
#include <stdint.h>

extern "C" {

int64_t unixNow();
const char* f64ToString(double v);
double stringToF64(const char* s);

}
