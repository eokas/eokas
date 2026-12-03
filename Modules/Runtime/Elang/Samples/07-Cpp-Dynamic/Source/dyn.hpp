#pragma once
#include <cstdint>

#if defined(_WIN32) && defined(EOKAS_DYNAMIC)
#  define CXX_DYN_API __declspec(dllexport)
#elif defined(_WIN32)
#  define CXX_DYN_API __declspec(dllimport)
#else
#  define CXX_DYN_API
#endif

CXX_DYN_API int32_t cxx_dyn_add(int32_t a, int32_t b);
CXX_DYN_API int32_t cxx_dyn_mul(int32_t a, int32_t b);
