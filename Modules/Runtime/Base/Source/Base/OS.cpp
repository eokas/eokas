
#include "./OS.h"
#include "./String.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <vector>
#include <map>

#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    #include <WinSock2.h>
    #include <WS2tcpip.h>
    #include <Windows.h>
    #include <psapi.h>
    #include <iphlpapi.h>
    #include <userenv.h>
    #pragma comment(lib, "Iphlpapi.lib")
    #pragma comment(lib, "Userenv.lib")
    #pragma comment(lib, "Ws2_32.lib")
#elif _EOKAS_OS == _EOKAS_OS_ANDROID
    #include <unistd.h>
    #include <pwd.h>
    #include <ifaddrs.h>
    #include <sys/utsname.h>
    #include <sys/sysinfo.h>
    #include <sys/system_properties.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <net/if.h>
    #include <netpacket/packet.h>
    #include <fstream>
    #include <string>
#elif _EOKAS_OS == _EOKAS_OS_LINUX
    #include <unistd.h>
    #include <pwd.h>
    #include <ifaddrs.h>
    #include <sys/utsname.h>
    #include <sys/sysinfo.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <linux/if_packet.h>
    #include <net/if.h>
    #include <fstream>
    #include <string>
#elif _EOKAS_OS == _EOKAS_OS_MACOS || _EOKAS_OS == _EOKAS_OS_IOS
    #include <unistd.h>
    #include <pwd.h>
    #include <ifaddrs.h>
    #include <sys/utsname.h>
    #include <sys/sysctl.h>
    #include <sys/socket.h>
    #include <sys/time.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <net/if.h>
    #include <net/if_dl.h>
    #include <net/if_types.h>
    #include <mach/mach.h>
    #include <mach/mach_host.h>
    #include <mach/processor_info.h>
    #include <crt_externs.h>
    #include <time.h>
#endif

#if _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_ANDROID
extern char** environ;
#endif

namespace eokas {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    const String OS::lineSep = "\r\n";
    const String OS::pathSep = "\\";
    const String OS::pathDelim = ";";
    const String OS::devNull = "NUL";
#else
    const String OS::lineSep = "\n";
    const String OS::pathSep = "/";
    const String OS::pathDelim = ":";
    const String OS::devNull = "/dev/null";
#endif

    namespace {
        String formatMac(const unsigned char* bytes, size_t len) {
            if (bytes == nullptr || len == 0)
                return "";
            String mac;
            for (size_t i = 0; i < len; ++i)
                mac += String::format(i == 0 ? "%02X" : ":%02X", (unsigned int)bytes[i]);
            return mac;
        }

        String stripTrailingSep(String path) {
            while (path.length() > 1 && path.endsWith(OS::pathSep)) {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
                if (path.length() == 3 && path.at(1) == ':')
                    break;
#endif
                path.remove(path.length() - 1, 1);
            }
            return path;
        }

#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        String wideToUtf8(LPCWSTR w) {
            if (w == nullptr || w[0] == L'\0')
                return "";
            int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
            if (n <= 1)
                return "";
            std::vector<char> buf((size_t)n);
            WideCharToMultiByte(CP_UTF8, 0, w, -1, buf.data(), n, nullptr, nullptr);
            return buf.data();
        }

        String prefixToNetmask(int family, UINT8 prefix) {
            char buf[128] = {0};
            if (family == AF_INET) {
                in_addr mask{};
                u32_t bits = prefix >= 32 ? 0xFFFFFFFFu : (prefix == 0 ? 0u : (0xFFFFFFFFu << (32 - prefix)));
                mask.s_addr = htonl(bits);
                InetNtopA(AF_INET, &mask, buf, (DWORD)sizeof(buf));
            } else {
                in6_addr mask6{};
                UINT8 full = prefix / 8;
                for (UINT8 i = 0; i < full && i < 16; ++i)
                    mask6.s6_addr[i] = 0xFF;
                if (full < 16 && (prefix % 8) != 0)
                    mask6.s6_addr[full] = (UCHAR)(0xFF << (8 - (prefix % 8)));
                InetNtopA(AF_INET6, &mask6, buf, (DWORD)sizeof(buf));
            }
            return buf;
        }

        String adapterName(IP_ADAPTER_ADDRESSES* a) {
            String name = wideToUtf8(a->FriendlyName);
            return name.isEmpty() ? String(a->AdapterName) : name;
        }
#endif

#if _EOKAS_OS == _EOKAS_OS_ANDROID
        String androidProp(const char* key) {
            char value[PROP_VALUE_MAX] = {0};
            if (__system_property_get(key, value) <= 0)
                return "";
            return value;
        }
#endif

#if _EOKAS_OS == _EOKAS_OS_MACOS || _EOKAS_OS == _EOKAS_OS_IOS
        String sysctlString(const char* name) {
            size_t len = 0;
            if (sysctlbyname(name, nullptr, &len, nullptr, 0) != 0 || len == 0)
                return "";
            std::vector<char> buf(len);
            if (sysctlbyname(name, buf.data(), &len, nullptr, 0) != 0 || buf[0] == '\0')
                return "";
            return buf.data();
        }
#endif

#if _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_ANDROID
        String readFirstLine(const char* path) {
            std::ifstream file(path);
            std::string line;
            if (!file || !std::getline(file, line))
                return "";
            return String(line.c_str()).trim();
        }
#endif

#if _EOKAS_OS != _EOKAS_OS_WIN64 && _EOKAS_OS != _EOKAS_OS_WIN32
        void fillIp(NetInterface& nic, const struct ifaddrs* p) {
            if (p == nullptr || p->ifa_addr == nullptr)
                return;
            int family = p->ifa_addr->sa_family;
            nic.family = family == AF_INET6 ? "IPv6" : "IPv4";
            char ip[128] = {0};
            char mask[128] = {0};
            const void* addrPtr = family == AF_INET
                ? (const void*)&((sockaddr_in*)p->ifa_addr)->sin_addr
                : (const void*)&((sockaddr_in6*)p->ifa_addr)->sin6_addr;
            inet_ntop(family, addrPtr, ip, sizeof(ip));
            nic.address = ip;
            if (p->ifa_netmask != nullptr) {
                const void* maskPtr = family == AF_INET
                    ? (const void*)&((sockaddr_in*)p->ifa_netmask)->sin_addr
                    : (const void*)&((sockaddr_in6*)p->ifa_netmask)->sin6_addr;
                inet_ntop(family, maskPtr, mask, sizeof(mask));
                nic.netmask = mask;
            }
        }
#endif
    }

    String OS::getSystemName() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        return "Windows";
#elif _EOKAS_OS == _EOKAS_OS_LINUX
        return "Linux";
#elif _EOKAS_OS == _EOKAS_OS_MACOS
        return "macOS";
#elif _EOKAS_OS == _EOKAS_OS_IOS
        return "iOS";
#elif _EOKAS_OS == _EOKAS_OS_ANDROID
        return "Android";
#else
        return "Unknown";
#endif
    }
    
    String OS::getSystemVersion() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        using RtlGetVersionFn = LONG (WINAPI*)(OSVERSIONINFOW*);
        HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        auto fn = ntdll ? (RtlGetVersionFn)GetProcAddress(ntdll, "RtlGetVersion") : nullptr;
        OSVERSIONINFOW info = {};
        info.dwOSVersionInfoSize = sizeof(info);
        if (fn == nullptr || fn(&info) != 0)
            return "";
        return String::format("%u.%u.%u", info.dwMajorVersion, info.dwMinorVersion, info.dwBuildNumber);
#elif _EOKAS_OS == _EOKAS_OS_ANDROID
        return androidProp("ro.build.version.release");
#elif _EOKAS_OS == _EOKAS_OS_MACOS || _EOKAS_OS == _EOKAS_OS_IOS
        String version = sysctlString("kern.osproductversion");
        if (!version.isEmpty())
            return version;
        struct utsname u = {};
        if (uname(&u) != 0)
            return "";
        return u.release;
#else
        struct utsname u = {};
        if (uname(&u) != 0)
            return "";
        return u.release;
#endif
    }
    
    String OS::getDeviceName() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        CHAR buffer[256] = {0};
        DWORD count = sizeof(buffer);
        if (!GetComputerNameA(buffer, &count))
            return "";
        return String{buffer, count};
#elif _EOKAS_OS == _EOKAS_OS_ANDROID
        char buffer[256] = {0};
        if (gethostname(buffer, sizeof(buffer)) == 0 && buffer[0] != '\0') {
            buffer[sizeof(buffer) - 1] = '\0';
            return buffer;
        }
        return androidProp("ro.product.device");
#else
        char buffer[256] = {0};
        if (gethostname(buffer, sizeof(buffer)) != 0)
            return "";
        buffer[sizeof(buffer) - 1] = '\0';
        return buffer;
#endif
    }
    
    String OS::getDeviceModel() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        HKEY key = nullptr;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_READ, &key) != ERROR_SUCCESS)
            return "";
        char model[256] = {0};
        DWORD size = sizeof(model);
        DWORD type = 0;
        LONG status = RegQueryValueExA(key, "SystemProductName", nullptr, &type, (LPBYTE)model, &size);
        RegCloseKey(key);
        if (status != ERROR_SUCCESS)
            return "";
        return model;
#elif _EOKAS_OS == _EOKAS_OS_ANDROID
        return androidProp("ro.product.model");
#elif _EOKAS_OS == _EOKAS_OS_MACOS
        return sysctlString("hw.model");
#elif _EOKAS_OS == _EOKAS_OS_IOS
        return sysctlString("hw.machine");
#else
        return readFirstLine("/sys/devices/virtual/dmi/id/product_name");
#endif
    }

    String OS::getEndianness() {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        return "BE";
#else
        const u16_t word = 1;
        return *reinterpret_cast<const u8_t*>(&word) == 1 ? "LE" : "BE";
#endif
    }
    
    u32_t OS::getCpuCount() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        return sysInfo.dwNumberOfProcessors == 0 ? 1 : sysInfo.dwNumberOfProcessors;
#else
        long cpuCount = sysconf(_SC_NPROCESSORS_ONLN);
        if (cpuCount > 0)
            return (u32_t)cpuCount;
#if _EOKAS_OS == _EOKAS_OS_MACOS || _EOKAS_OS == _EOKAS_OS_IOS
        int ncpu = 0;
        size_t len = sizeof(ncpu);
        if (sysctlbyname("hw.ncpu", &ncpu, &len, nullptr, 0) == 0 && ncpu > 0)
            return (u32_t)ncpu;
#endif
        return 1;
#endif
    }
    
    String OS::getCpuArch() {
#if _EOKAS_ARCH == _EOKAS_ARCH_X86
        return "x86";
#elif _EOKAS_ARCH == _EOKAS_ARCH_X64
        return "x64";
#elif _EOKAS_ARCH == _EOKAS_ARCH_ARM32
        return "armv7";
#elif _EOKAS_ARCH == _EOKAS_ARCH_ARM64
        return "arm64";
#elif _EOKAS_ARCH == _EOKAS_ARCH_MIPS
        return "mips";
#elif _EOKAS_ARCH == _EOKAS_ARCH_SUPERH
        return "superh";
#elif _EOKAS_ARCH == _EOKAS_ARCH_POWERPC
        return "ppc";
#elif _EOKAS_ARCH == _EOKAS_ARCH_POWERPC64
        return "ppc64";
#elif _EOKAS_ARCH == _EOKAS_ARCH_SPARC
        return "sparc";
#elif _EOKAS_ARCH == _EOKAS_ARCH_M68K
        return "m68k";
#else
        return "unknown";
#endif
    }

    std::vector<CpuInfo> OS::getCpus() {
        std::vector<CpuInfo> cpus;
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        CpuInfo proto;
        HKEY key = nullptr;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                          "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                          0, KEY_READ, &key) == ERROR_SUCCESS) {
            char name[256] = {0};
            DWORD size = sizeof(name);
            if (RegQueryValueExA(key, "ProcessorNameString", nullptr, nullptr, (LPBYTE)name, &size) == ERROR_SUCCESS)
                proto.model = name;
            DWORD mhz = 0;
            size = sizeof(mhz);
            if (RegQueryValueExA(key, "~MHz", nullptr, nullptr, (LPBYTE)&mhz, &size) == ERROR_SUCCESS)
                proto.speed = mhz;
            RegCloseKey(key);
        }
        u32_t ncpu = OS::getCpuCount();
        cpus.assign(ncpu, proto);
        using NtQueryFn = LONG (WINAPI*)(ULONG, PVOID, ULONG, PULONG);
        struct CpuPerf {
            LARGE_INTEGER IdleTime, KernelTime, UserTime, DpcTime, InterruptTime;
            ULONG InterruptCount;
        };
        HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        auto ntq = ntdll ? (NtQueryFn)GetProcAddress(ntdll, "NtQuerySystemInformation") : nullptr;
        if (ntq != nullptr && ncpu > 0) {
            std::vector<CpuPerf> perf(ncpu);
            ULONG got = 0;
            if (ntq(8, perf.data(), (ULONG)(perf.size() * sizeof(CpuPerf)), &got) == 0) {
                for (u32_t i = 0; i < ncpu; ++i) {
                    cpus[i].times.user = (u64_t)(perf[i].UserTime.QuadPart / 10000);
                    cpus[i].times.sys = (u64_t)((perf[i].KernelTime.QuadPart - perf[i].IdleTime.QuadPart) / 10000);
                    cpus[i].times.idle = (u64_t)(perf[i].IdleTime.QuadPart / 10000);
                    cpus[i].times.irq = (u64_t)(perf[i].InterruptTime.QuadPart / 10000);
                }
            }
        }
#elif _EOKAS_OS == _EOKAS_OS_MACOS || _EOKAS_OS == _EOKAS_OS_IOS
        CpuInfo proto;
#if _EOKAS_OS == _EOKAS_OS_MACOS
        proto.model = sysctlString("machdep.cpu.brand_string");
#else
        proto.model = sysctlString("hw.machine");
#endif
        u64_t freq = 0;
        size_t len = sizeof(freq);
        if (sysctlbyname("hw.cpufrequency", &freq, &len, nullptr, 0) == 0)
            proto.speed = (u32_t)(freq / 1000000ull);
        u32_t ncpu = OS::getCpuCount();
        cpus.assign(ncpu == 0 ? 1 : ncpu, proto);
        natural_t count = 0;
        processor_info_array_t info = nullptr;
        mach_msg_type_number_t infoCount = 0;
        if (host_processor_info(mach_host_self(), PROCESSOR_CPU_LOAD_INFO, &count, &info, &infoCount) == KERN_SUCCESS) {
            auto* load = (processor_cpu_load_info_t)info;
            for (natural_t i = 0; i < count && i < cpus.size(); ++i) {
                cpus[i].times.user = load[i].cpu_ticks[CPU_STATE_USER];
                cpus[i].times.nice = load[i].cpu_ticks[CPU_STATE_NICE];
                cpus[i].times.sys = load[i].cpu_ticks[CPU_STATE_SYSTEM];
                cpus[i].times.idle = load[i].cpu_ticks[CPU_STATE_IDLE];
            }
            vm_deallocate(mach_task_self(), (vm_address_t)info, infoCount * sizeof(integer_t));
        }
#else
        CpuInfo current;
        bool hasCurrent = false;
        std::ifstream cpuinfo("/proc/cpuinfo");
        std::string line;
        while (std::getline(cpuinfo, line)) {
            auto colon = line.find(':');
            if (colon == std::string::npos)
                continue;
            String key = String(line.substr(0, colon).c_str()).trim();
            String value = String(line.c_str() + colon + 1).trim();
            if (key == "processor") {
                if (hasCurrent)
                    cpus.push_back(current);
                current = CpuInfo();
                hasCurrent = true;
                continue;
            }
            if (key == "model name" || key == "Hardware")
                current.model = value;
            else if (key == "cpu MHz")
                current.speed = (u32_t)std::atof(value.cstr());
        }
        if (hasCurrent)
            cpus.push_back(current);
        if (cpus.empty()) {
            u32_t ncpu = OS::getCpuCount();
            cpus.assign(ncpu == 0 ? 1 : ncpu, CpuInfo());
        }
        std::ifstream procStat("/proc/stat");
        std::string statLine;
        while (std::getline(procStat, statLine)) {
            if (statLine.compare(0, 3, "cpu") != 0)
                continue;
            if (statLine.size() > 3 && statLine[3] == ' ')
                continue;
            unsigned idx = 0;
            unsigned long long user = 0, nice = 0, sys = 0, idle = 0, iowait = 0, irq = 0;
            if (sscanf(statLine.c_str(), "cpu%u %llu %llu %llu %llu %llu %llu",
                       &idx, &user, &nice, &sys, &idle, &iowait, &irq) < 5)
                continue;
            if (idx >= cpus.size())
                continue;
            cpus[idx].times.user = user;
            cpus[idx].times.nice = nice;
            cpus[idx].times.sys = sys;
            cpus[idx].times.idle = idle;
            cpus[idx].times.irq = irq;
        }
#endif
        return cpus;
    }
    
    void OS::getMemoryState(MemoryState& ms) {
        ms.total = 0;
        ms.available = 0;
        ms.process = 0;
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        MEMORYSTATUSEX memoryStatus;
        memoryStatus.dwLength = sizeof(MEMORYSTATUSEX);
        if (GlobalMemoryStatusEx(&memoryStatus)) {
            ms.total = memoryStatus.ullTotalPhys;
            ms.available = memoryStatus.ullAvailPhys;
        }
        PROCESS_MEMORY_COUNTERS pmc{};
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
            ms.process = pmc.WorkingSetSize;
#elif _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_ANDROID
        std::string line;
        std::ifstream meminfo("/proc/meminfo");
        while (std::getline(meminfo, line)) {
            unsigned long long kb = 0;
            if (line.find("MemTotal:") != std::string::npos) {
                if (sscanf(line.c_str(), "MemTotal: %llu", &kb) == 1)
                    ms.total = kb * 1024ull;
            } else if (line.find("MemAvailable:") != std::string::npos) {
                if (sscanf(line.c_str(), "MemAvailable: %llu", &kb) == 1)
                    ms.available = kb * 1024ull;
            }
            if (ms.total > 0 && ms.available > 0)
                break;
        }
    
        std::ifstream status("/proc/self/status");
        while (std::getline(status, line)) {
            if (line.find("VmRSS:") != std::string::npos) {
                unsigned long long kb = 0;
                if (sscanf(line.c_str(), "VmRSS: %llu", &kb) == 1)
                    ms.process = kb * 1024ull;
                break;
            }
        }
#elif _EOKAS_OS == _EOKAS_OS_MACOS || _EOKAS_OS == _EOKAS_OS_IOS
        u64_t memsize = 0;
        size_t len = sizeof(memsize);
        if (sysctlbyname("hw.memsize", &memsize, &len, nullptr, 0) == 0)
            ms.total = memsize;

        mach_port_t host_port = mach_host_self();
        mach_msg_type_number_t host_size = HOST_VM_INFO_COUNT;
        vm_size_t pagesize = 0;
        host_page_size(host_port, &pagesize);
        vm_statistics_data_t vm_stat;
        if (host_statistics(host_port, HOST_VM_INFO, (host_info_t)&vm_stat, &host_size) == KERN_SUCCESS) {
            ms.available = (u64_t)vm_stat.free_count * (u64_t)pagesize;
            if (ms.total == 0)
                ms.total = ms.available + (u64_t)(vm_stat.active_count + vm_stat.inactive_count + vm_stat.wire_count) * (u64_t)pagesize;
        }

#ifdef MACH_TASK_BASIC_INFO
        mach_task_basic_info_data_t t_info;
        mach_msg_type_number_t t_info_count = MACH_TASK_BASIC_INFO_COUNT;
        if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&t_info, &t_info_count) == KERN_SUCCESS)
            ms.process = (u64_t)t_info.resident_size;
#else
        struct task_basic_info t_info;
        mach_msg_type_number_t t_info_count = TASK_BASIC_INFO_COUNT;
        if (task_info(mach_task_self(), TASK_BASIC_INFO, (task_info_t)&t_info, &t_info_count) == KERN_SUCCESS)
            ms.process = (u64_t)t_info.resident_size;
#endif
#endif
    }

    u64_t OS::getUptime() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        return GetTickCount64() / 1000ull;
#elif _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_ANDROID
        struct sysinfo info = {};
        if (sysinfo(&info) != 0)
            return 0;
        return (u64_t)info.uptime;
#else
        struct timeval boot = {};
        size_t len = sizeof(boot);
        int mib[2] = {CTL_KERN, KERN_BOOTTIME};
        if (sysctl(mib, 2, &boot, &len, nullptr, 0) != 0)
            return 0;
        time_t now = time(nullptr);
        if (now < boot.tv_sec)
            return 0;
        return (u64_t)(now - boot.tv_sec);
#endif
    }
    
    String OS::getEnv(const String& name) {
        const char* value = std::getenv(name.cstr());
        return value != nullptr ? String(value) : String();
    }
    
    bool OS::setEnv(const String& name, const String& value) {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        return _putenv_s(name.cstr(), value.cstr()) == 0;
#else
        return setenv(name.cstr(), value.cstr(), 1) == 0;
#endif
    }

    bool OS::unsetEnv(const String& name) {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        return _putenv_s(name.cstr(), "") == 0;
#else
        return unsetenv(name.cstr()) == 0;
#endif
    }

    StringMap OS::getEnvs() {
        StringMap envs;
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        LPCH block = GetEnvironmentStringsA();
        if (block == nullptr)
            return envs;
        for (LPCSTR cur = block; *cur != '\0'; cur += std::strlen(cur) + 1) {
            if (*cur == '=')
                continue;
            const char* eq = std::strchr(cur, '=');
            if (eq == nullptr)
                continue;
            envs[String(cur, (size_t)(eq - cur))] = String(eq + 1);
        }
        FreeEnvironmentStringsA(block);
#else
#if _EOKAS_OS == _EOKAS_OS_MACOS || _EOKAS_OS == _EOKAS_OS_IOS
        char** envp = *_NSGetEnviron();
#else
        char** envp = environ;
#endif
        if (envp != nullptr) {
            for (char** cur = envp; *cur != nullptr; ++cur) {
                const char* eq = std::strchr(*cur, '=');
                if (eq == nullptr)
                    continue;
                envs[String(*cur, (size_t)(eq - *cur))] = String(eq + 1);
            }
        }
#endif
        return envs;
    }
    
    String OS::getCurrentUser() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        CHAR buffer[256] = {0};
        DWORD count = sizeof(buffer);
        if (!GetUserNameA(buffer, &count))
            return "";
        if (count > 0)
            count -= 1;
        return String(buffer, count);
#else
        uid_t uid = geteuid();
        struct passwd* pw = getpwuid(uid);
        if (pw == nullptr || pw->pw_name == nullptr)
            return "";
        return pw->pw_name;
#endif
    }

    String OS::getHomeDir() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        String home = OS::getEnv("USERPROFILE");
        if (!home.isEmpty())
            return stripTrailingSep(home);
        HANDLE token = nullptr;
        if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
            return "";
        char buf[MAX_PATH] = {0};
        DWORD size = MAX_PATH;
        BOOL ok = GetUserProfileDirectoryA(token, buf, &size);
        if (!ok && GetLastError() == ERROR_INSUFFICIENT_BUFFER && size > 0) {
            std::vector<char> big(size);
            ok = GetUserProfileDirectoryA(token, big.data(), &size);
            CloseHandle(token);
            return ok ? stripTrailingSep(String(big.data())) : String();
        }
        CloseHandle(token);
        return ok ? stripTrailingSep(String(buf)) : String();
#else
        String home = OS::getEnv("HOME");
        if (!home.isEmpty())
            return stripTrailingSep(home);
#if _EOKAS_OS != _EOKAS_OS_ANDROID
        struct passwd* pw = getpwuid(geteuid());
        if (pw != nullptr && pw->pw_dir != nullptr)
            return pw->pw_dir;
#endif
        return "";
#endif
    }

    String OS::getTempDir() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        char buf[MAX_PATH] = {0};
        DWORD n = GetTempPathA(MAX_PATH, buf);
        if (n == 0)
            return "";
        if (n < MAX_PATH)
            return stripTrailingSep(String(buf, n));
        std::vector<char> big(n);
        n = GetTempPathA((DWORD)big.size(), big.data());
        if (n == 0 || n >= big.size())
            return "";
        return stripTrailingSep(String(big.data(), n));
#else
        String tmp = OS::getEnv("TMPDIR");
        if (!tmp.isEmpty())
            return stripTrailingSep(tmp);
#if _EOKAS_OS == _EOKAS_OS_IOS
        return "";
#elif _EOKAS_OS == _EOKAS_OS_ANDROID
        return "/data/local/tmp";
#else
        return "/tmp";
#endif
#endif
    }

    UserInfo OS::getUserInfo() {
        UserInfo info;
        info.home = OS::getHomeDir();
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        info.name = OS::getCurrentUser();
#else
        info.uid = (i32_t)geteuid();
        info.gid = (i32_t)getegid();
        struct passwd* pw = getpwuid((uid_t)info.uid);
        if (pw != nullptr) {
            info.name = pw->pw_name ? pw->pw_name : "";
            if (info.home.isEmpty() && pw->pw_dir != nullptr)
                info.home = pw->pw_dir;
            info.shell = pw->pw_shell ? pw->pw_shell : "";
        }
#endif
        return info;
    }
    
    std::vector<NetInterface> OS::getNetInterfaces() {
        std::vector<NetInterface> list;
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        ULONG flags = GAA_FLAG_INCLUDE_PREFIX;
        ULONG size = 15000;
        std::vector<byte> buf(size);
        auto* addrs = (IP_ADAPTER_ADDRESSES*)buf.data();
        ULONG status = GetAdaptersAddresses(AF_UNSPEC, flags, nullptr, addrs, &size);
        if (status == ERROR_BUFFER_OVERFLOW) {
            buf.assign(size, 0);
            addrs = (IP_ADAPTER_ADDRESSES*)buf.data();
            status = GetAdaptersAddresses(AF_UNSPEC, flags, nullptr, addrs, &size);
        }
        if (status != ERROR_SUCCESS)
            return list;
        for (auto* a = addrs; a != nullptr; a = a->Next) {
            String mac = formatMac(a->PhysicalAddress, a->PhysicalAddressLength);
            bool internal = (a->IfType == IF_TYPE_SOFTWARE_LOOPBACK);
            String name = adapterName(a);
            if (a->FirstUnicastAddress == nullptr) {
                NetInterface nic;
                nic.name = name;
                nic.mac = mac;
                nic.internal = internal;
                list.push_back(nic);
                continue;
            }
            for (auto* u = a->FirstUnicastAddress; u != nullptr; u = u->Next) {
                if (u->Address.lpSockaddr == nullptr)
                    continue;
                int family = u->Address.lpSockaddr->sa_family;
                if (family != AF_INET && family != AF_INET6)
                    continue;
                NetInterface nic;
                nic.name = name;
                nic.mac = mac;
                nic.internal = internal;
                nic.family = family == AF_INET6 ? "IPv6" : "IPv4";
                char ip[128] = {0};
                const void* addrPtr = family == AF_INET
                    ? (const void*)&((sockaddr_in*)u->Address.lpSockaddr)->sin_addr
                    : (const void*)&((sockaddr_in6*)u->Address.lpSockaddr)->sin6_addr;
                InetNtopA(family, addrPtr, ip, (DWORD)sizeof(ip));
                nic.address = ip;
                nic.netmask = prefixToNetmask(family, u->OnLinkPrefixLength);
                list.push_back(nic);
            }
        }
#elif _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_ANDROID
        struct ifaddrs* addrs = nullptr;
        if (getifaddrs(&addrs) != 0)
            return list;
        std::map<String, String> macs;
        for (auto* p = addrs; p != nullptr; p = p->ifa_next) {
            if (p->ifa_addr == nullptr)
                continue;
            if (p->ifa_addr->sa_family != AF_PACKET)
                continue;
            auto* ll = (sockaddr_ll*)p->ifa_addr;
            macs[p->ifa_name ? p->ifa_name : ""] = formatMac(ll->sll_addr, (size_t)ll->sll_halen);
        }
        for (auto* p = addrs; p != nullptr; p = p->ifa_next) {
            if (p->ifa_addr == nullptr)
                continue;
            if (p->ifa_addr->sa_family != AF_INET && p->ifa_addr->sa_family != AF_INET6)
                continue;
            NetInterface nic;
            nic.name = p->ifa_name ? p->ifa_name : "";
            nic.internal = (p->ifa_flags & IFF_LOOPBACK) != 0;
            fillIp(nic, p);
            auto it = macs.find(nic.name);
            if (it != macs.end())
                nic.mac = it->second;
            list.push_back(nic);
        }
        freeifaddrs(addrs);
#elif _EOKAS_OS == _EOKAS_OS_MACOS
        struct ifaddrs* addrs = nullptr;
        if (getifaddrs(&addrs) != 0)
            return list;
        std::map<String, String> macs;
        for (auto* p = addrs; p != nullptr; p = p->ifa_next) {
            if (p->ifa_addr == nullptr || p->ifa_addr->sa_family != AF_LINK)
                continue;
            auto* sdl = (sockaddr_dl*)p->ifa_addr;
            if (sdl->sdl_type != IFT_ETHER || sdl->sdl_alen == 0)
                continue;
            macs[p->ifa_name ? p->ifa_name : ""] = formatMac((unsigned char*)LLADDR(sdl), sdl->sdl_alen);
        }
        for (auto* p = addrs; p != nullptr; p = p->ifa_next) {
            if (p->ifa_addr == nullptr)
                continue;
            if (p->ifa_addr->sa_family != AF_INET && p->ifa_addr->sa_family != AF_INET6)
                continue;
            NetInterface nic;
            nic.name = p->ifa_name ? p->ifa_name : "";
            nic.internal = (p->ifa_flags & IFF_LOOPBACK) != 0;
            fillIp(nic, p);
            auto it = macs.find(nic.name);
            if (it != macs.end())
                nic.mac = it->second;
            list.push_back(nic);
        }
        freeifaddrs(addrs);
#elif _EOKAS_OS == _EOKAS_OS_IOS
        struct ifaddrs* addrs = nullptr;
        if (getifaddrs(&addrs) != 0)
            return list;
        for (auto* p = addrs; p != nullptr; p = p->ifa_next) {
            if (p->ifa_addr == nullptr)
                continue;
            if (p->ifa_addr->sa_family != AF_INET && p->ifa_addr->sa_family != AF_INET6)
                continue;
            NetInterface nic;
            nic.name = p->ifa_name ? p->ifa_name : "";
            nic.internal = (p->ifa_flags & IFF_LOOPBACK) != 0;
            fillIp(nic, p);
            list.push_back(nic);
        }
        freeifaddrs(addrs);
#endif
        return list;
    }
}
