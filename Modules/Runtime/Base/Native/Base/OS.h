#pragma once
#include "./Header.h"
#include "./String.h"

namespace eokas {
    struct MemoryState {
        u64_t total = 0;
        u64_t available = 0;
        u64_t process = 0;
    };

    struct CpuTimes {
        u64_t user = 0;
        u64_t nice = 0;
        u64_t sys = 0;
        u64_t idle = 0;
        u64_t irq = 0;
    };

    struct CpuInfo {
        String model;
        u32_t speed = 0;
        CpuTimes times;
    };

    struct UserInfo {
        String name;
        i32_t uid = -1;
        i32_t gid = -1;
        String home;
        String shell;
    };

    struct NetInterface {
        String name;
        String address;
        String netmask;
        String family;
        String mac;
        bool internal = false;
    };
    
    struct OS {
        static const String lineSep;
        static const String pathSep;
        static const String pathDelim;
        static const String devNull;

        static String getSystemName();
        static String getSystemVersion();
        static String getDeviceName();
        static String getDeviceModel();
        static String getEndianness();
        static u32_t getCpuCount();
        static String getCpuArch();
        static std::vector<CpuInfo> getCpus();
        static void getMemoryState(MemoryState& ms);
        static u64_t getUptime();
        static String getEnv(const String& name);
        static bool setEnv(const String& name, const String& value);
        static bool unsetEnv(const String& name);
        static StringMap getEnvs();
        static String getCurrentUser();
        static UserInfo getUserInfo();
        static String getHomeDir();
        static String getTempDir();
        static std::vector<NetInterface> getNetInterfaces();
    };
}
