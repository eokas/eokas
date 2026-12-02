// Target standard: C++20 (sema-driven backend)
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <utility>
#include <iostream>

extern "C" {
    // C module: stdio
    std::int32_t printf(const char* format, ...);
    // C module: stdlib
    std::int32_t system(const char* command);
}

namespace eokas_rt {

    // Generated from eokas module: app.main
    std::int32_t eokas_entry(const std::vector<std::string>& args) {
        printf(std::string("Hello, Eokas C interop.\n").c_str());
        system(std::string("pause").c_str());
        return 0LL;
        return 0;
    }


} // namespace eokas_rt

int main(int argc, char** argv) {
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i)
        args.emplace_back(argv[i]);
    return static_cast<int>(eokas_rt::eokas_entry(args));
}

