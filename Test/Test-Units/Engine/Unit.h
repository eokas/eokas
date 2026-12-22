#pragma once

#include "Base/Main.h"

#include <cstdio>
#include <string>

namespace eokas {
namespace unit {

using CaseFunc = std::function<int()>;

class Suite {
public:
    static Suite& instance() {
        static Suite suite;
        return suite;
    }

    void add(const char* name, CaseFunc func) {
        cases.emplace(name, std::move(func));
    }

    int execAll() {
        int failed = 0;
        printf("eokas unit tests: %zu cases\n", cases.size());
        for (auto& item : cases) {
            printf("case: %s\n", item.first.c_str());
            int ret = item.second();
            if (ret == 0) {
                printf("case: %s [ok]\n", item.first.c_str());
            }
            else {
                printf("case: %s [failed] %d\n", item.first.c_str(), ret);
                failed += 1;
            }
            fflush(stdout);
        }
        printf("eokas unit tests: %d failed\n", failed);
        return failed == 0 ? 0 : 1;
    }

    int execOne(const char* name) {
        if (name == nullptr || name[0] == '\0') {
            printf("unknown unit case: (empty)\n");
            return 2;
        }
        auto iter = cases.find(name);
        if (iter == cases.end()) {
            printf("unknown unit case: %s\n", name);
            return 2;
        }
        printf("case: %s\n", name);
        fflush(stdout);
        int ret = iter->second();
        if (ret == 0) {
            printf("case: %s [ok]\n", name);
        }
        else {
            printf("case: %s [failed] %d\n", name, ret);
        }
        fflush(stdout);
        return ret == 0 ? 0 : 1;
    }

private:
    Suite() = default;

    std::map<std::string, CaseFunc> cases;
};

struct Registrar {
    Registrar(const char* name, CaseFunc func) {
        Suite::instance().add(name, func);
    }
};

}
}

#define EOKAS_TEST_CASE(name) \
    static int eokas_test_case_##name(); \
    static const eokas::unit::Registrar eokas_test_registrar_##name("test_" #name, eokas_test_case_##name); \
    static int eokas_test_case_##name()

#define EOKAS_EXPECT(expr) \
    do { \
        if (!(expr)) { \
            printf("unit check failed: %s:%d: %s\n", __FILE__, __LINE__, #expr); \
            return 1; \
        } \
    } while (0)