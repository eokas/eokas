#include "eokas.base.native.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <WinSock2.h>
#include <WS2tcpip.h>
#include <Windows.h>
#include <iphlpapi.h>
#include <psapi.h>
#include <userenv.h>
#pragma comment(lib, "Advapi32.lib")
#pragma comment(lib, "Iphlpapi.lib")
#pragma comment(lib, "Userenv.lib")
#pragma comment(lib, "Ws2_32.lib")
#elif defined(__ANDROID__)
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netpacket/packet.h>
#include <netinet/in.h>
#include <pwd.h>
#include <sys/socket.h>
#include <sys/sysinfo.h>
#include <sys/system_properties.h>
#include <sys/utsname.h>
#include <unistd.h>
extern char** environ;
#elif defined(__APPLE__)
#include <TargetConditionals.h>
#include <arpa/inet.h>
#include <crt_externs.h>
#include <ifaddrs.h>
#include <mach/mach.h>
#include <mach/mach_host.h>
#include <mach/processor_info.h>
#include <net/if.h>
#include <net/if_dl.h>
#include <net/if_types.h>
#include <netinet/in.h>
#include <pwd.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <linux/if_packet.h>
#include <net/if.h>
#include <netinet/in.h>
#include <pwd.h>
#include <sys/socket.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <unistd.h>
extern char** environ;
#endif

namespace {

struct CpuRec {
    std::string model;
    uint32_t speed = 0;
    uint64_t user = 0;
    uint64_t nice = 0;
    uint64_t sys = 0;
    uint64_t idle = 0;
    uint64_t irq = 0;
};

struct EnvRec {
    std::string key;
    std::string value;
};

struct NicRec {
    std::string name;
    std::string address;
    std::string netmask;
    std::string family;
    std::string mac;
    int32_t internal = 0;
};

thread_local std::string gText;
thread_local uint64_t gMemTotal = 0;
thread_local uint64_t gMemAvail = 0;
thread_local uint64_t gMemProc = 0;

int64_t gNextList = 1;
std::map<int64_t, std::vector<CpuRec>> gCpus;
std::map<int64_t, std::vector<EnvRec>> gEnvs;
std::map<int64_t, std::vector<NicRec>> gNics;

const char* intern(const std::string& s)
{
    gText = s;
    return gText.c_str();
}

const char* pathSep()
{
#ifdef _WIN32
    return "\\";
#else
    return "/";
#endif
}

std::string trim(const std::string& s)
{
    size_t a = 0;
    size_t b = s.size();
    while (a < b && std::isspace((unsigned char)s[a]))
        ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1]))
        --b;
    return s.substr(a, b - a);
}

bool endsWith(const std::string& s, const char* suf)
{
    if (suf == nullptr)
        return false;
    size_t n = std::strlen(suf);
    return s.size() >= n && s.compare(s.size() - n, n, suf) == 0;
}

std::string formatMac(const unsigned char* bytes, size_t len)
{
    if (bytes == nullptr || len == 0)
        return "";
    std::string mac;
    char buf[8];
    for (size_t i = 0; i < len; ++i) {
        std::snprintf(buf, sizeof(buf), i == 0 ? "%02X" : ":%02X", (unsigned int)bytes[i]);
        mac += buf;
    }
    return mac;
}

std::string stripTrailingSep(std::string path)
{
    const char* sep = pathSep();
    while (path.size() > 1 && endsWith(path, sep)) {
#ifdef _WIN32
        if (path.size() == 3 && path[1] == ':')
            break;
#endif
        path.pop_back();
    }
    return path;
}

#ifdef _WIN32
std::string wideToUtf8(LPCWSTR w)
{
    if (w == nullptr || w[0] == L'\0')
        return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (n <= 1)
        return "";
    std::vector<char> buf((size_t)n);
    WideCharToMultiByte(CP_UTF8, 0, w, -1, buf.data(), n, nullptr, nullptr);
    return buf.data();
}

std::string prefixToNetmask(int family, UINT8 prefix)
{
    char buf[128] = {0};
    if (family == AF_INET) {
        in_addr mask{};
        uint32_t bits = prefix >= 32 ? 0xFFFFFFFFu : (prefix == 0 ? 0u : (0xFFFFFFFFu << (32 - prefix)));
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

std::string adapterName(IP_ADAPTER_ADDRESSES* a)
{
    std::string name = wideToUtf8(a->FriendlyName);
    return name.empty() ? std::string(a->AdapterName ? a->AdapterName : "") : name;
}
#endif

#if defined(__ANDROID__)
std::string androidProp(const char* key)
{
    char value[PROP_VALUE_MAX] = {0};
    if (__system_property_get(key, value) <= 0)
        return "";
    return value;
}
#endif

#if defined(__APPLE__)
std::string sysctlString(const char* name)
{
    size_t len = 0;
    if (sysctlbyname(name, nullptr, &len, nullptr, 0) != 0 || len == 0)
        return "";
    std::vector<char> buf(len);
    if (sysctlbyname(name, buf.data(), &len, nullptr, 0) != 0 || buf[0] == '\0')
        return "";
    return buf.data();
}
#endif

#if !defined(_WIN32)
void fillIp(NicRec& nic, const struct ifaddrs* p)
{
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

#if defined(__linux__) || defined(__ANDROID__)
std::string readFirstLine(const char* path)
{
    std::ifstream file(path);
    std::string line;
    if (!file || !std::getline(file, line))
        return "";
    return trim(line);
}
#endif

std::string querySystemName()
{
#ifdef _WIN32
    return "Windows";
#elif defined(__linux__) && !defined(__ANDROID__)
    return "Linux";
#elif defined(__APPLE__)
#if TARGET_OS_IPHONE
    return "iOS";
#else
    return "macOS";
#endif
#elif defined(__ANDROID__)
    return "Android";
#else
    return "Unknown";
#endif
}

std::string querySystemVersion()
{
#ifdef _WIN32
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    auto fn = ntdll ? (RtlGetVersionFn)GetProcAddress(ntdll, "RtlGetVersion") : nullptr;
    OSVERSIONINFOW info = {};
    info.dwOSVersionInfoSize = sizeof(info);
    if (fn == nullptr || fn(&info) != 0)
        return "";
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%u.%u.%u", info.dwMajorVersion, info.dwMinorVersion, info.dwBuildNumber);
    return buf;
#elif defined(__ANDROID__)
    return androidProp("ro.build.version.release");
#elif defined(__APPLE__)
    {
        std::string version = sysctlString("kern.osproductversion");
        if (!version.empty())
            return version;
        struct utsname u = {};
        if (uname(&u) != 0)
            return "";
        return u.release;
    }
#else
    struct utsname u = {};
    if (uname(&u) != 0)
        return "";
    return u.release;
#endif
}

std::string queryDeviceName()
{
#ifdef _WIN32
    CHAR buffer[256] = {0};
    DWORD count = sizeof(buffer);
    if (!GetComputerNameA(buffer, &count))
        return "";
    return std::string(buffer, count);
#elif defined(__ANDROID__)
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

std::string queryDeviceModel()
{
#ifdef _WIN32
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
#elif defined(__ANDROID__)
    return androidProp("ro.product.model");
#elif defined(__APPLE__)
#if TARGET_OS_IPHONE
    return sysctlString("hw.machine");
#else
    return sysctlString("hw.model");
#endif
#else
    return readFirstLine("/sys/devices/virtual/dmi/id/product_name");
#endif
}

std::string queryEndianness()
{
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    return "BE";
#else
    const uint16_t word = 1;
    return *reinterpret_cast<const uint8_t*>(&word) == 1 ? "LE" : "BE";
#endif
}

uint32_t queryCpuCount()
{
#ifdef _WIN32
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    return sysInfo.dwNumberOfProcessors == 0 ? 1 : sysInfo.dwNumberOfProcessors;
#else
    long cpuCount = sysconf(_SC_NPROCESSORS_ONLN);
    if (cpuCount > 0)
        return (uint32_t)cpuCount;
#if defined(__APPLE__)
    int ncpu = 0;
    size_t len = sizeof(ncpu);
    if (sysctlbyname("hw.ncpu", &ncpu, &len, nullptr, 0) == 0 && ncpu > 0)
        return (uint32_t)ncpu;
#endif
    return 1;
#endif
}

std::string queryCpuArch()
{
#if defined(i386) || defined(__i386__) || defined(__i386) || defined(_M_IX86)
    return "x86";
#elif defined(_M_X64) || defined(__amd64__) || defined(__x86_64__)
    return "x64";
#elif defined(__arm__) || defined(_M_ARM)
    return "armv7";
#elif defined(__aarch64__) || defined(_M_ARM64)
    return "arm64";
#elif defined(mips) || defined(__mips__) || defined(__mips)
    return "mips";
#elif defined(__sh__)
    return "superh";
#elif defined(__powerpc) || defined(__powerpc__) || defined(__POWERPC__) || defined(__ppc__) || defined(__PPC__) || defined(_ARCH_PPC)
    return "ppc";
#elif defined(__PPC64__) || defined(__ppc64__) || defined(_ARCH_PPC64)
    return "ppc64";
#elif defined(__sparc__) || defined(__sparc)
    return "sparc";
#elif defined(__m68k__)
    return "m68k";
#else
    return "unknown";
#endif
}

std::vector<CpuRec> queryCpus()
{
    std::vector<CpuRec> cpus;
#ifdef _WIN32
    CpuRec proto;
    HKEY key = nullptr;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &key)
        == ERROR_SUCCESS) {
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
    uint32_t ncpu = queryCpuCount();
    cpus.assign(ncpu, proto);
    using NtQueryFn = LONG(WINAPI*)(ULONG, PVOID, ULONG, PULONG);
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
            for (uint32_t i = 0; i < ncpu; ++i) {
                cpus[i].user = (uint64_t)(perf[i].UserTime.QuadPart / 10000);
                cpus[i].sys = (uint64_t)((perf[i].KernelTime.QuadPart - perf[i].IdleTime.QuadPart) / 10000);
                cpus[i].idle = (uint64_t)(perf[i].IdleTime.QuadPart / 10000);
                cpus[i].irq = (uint64_t)(perf[i].InterruptTime.QuadPart / 10000);
            }
        }
    }
#elif defined(__APPLE__)
    CpuRec proto;
#if TARGET_OS_IPHONE
    proto.model = sysctlString("hw.machine");
#else
    proto.model = sysctlString("machdep.cpu.brand_string");
#endif
    uint64_t freq = 0;
    size_t len = sizeof(freq);
    if (sysctlbyname("hw.cpufrequency", &freq, &len, nullptr, 0) == 0)
        proto.speed = (uint32_t)(freq / 1000000ull);
    uint32_t ncpu = queryCpuCount();
    cpus.assign(ncpu == 0 ? 1 : ncpu, proto);
    natural_t count = 0;
    processor_info_array_t info = nullptr;
    mach_msg_type_number_t infoCount = 0;
    mach_port_t host = mach_host_self();
    if (host_processor_info(host, PROCESSOR_CPU_LOAD_INFO, &count, &info, &infoCount) == KERN_SUCCESS) {
        auto* load = (processor_cpu_load_info_t)info;
        for (natural_t i = 0; i < count && i < cpus.size(); ++i) {
            cpus[i].user = load[i].cpu_ticks[CPU_STATE_USER];
            cpus[i].nice = load[i].cpu_ticks[CPU_STATE_NICE];
            cpus[i].sys = load[i].cpu_ticks[CPU_STATE_SYSTEM];
            cpus[i].idle = load[i].cpu_ticks[CPU_STATE_IDLE];
        }
        vm_deallocate(mach_task_self(), (vm_address_t)info, infoCount * sizeof(integer_t));
    }
    mach_port_deallocate(mach_task_self(), host);
#else
    CpuRec current;
    bool hasCurrent = false;
    std::ifstream cpuinfo("/proc/cpuinfo");
    std::string line;
    while (std::getline(cpuinfo, line)) {
        auto colon = line.find(':');
        if (colon == std::string::npos)
            continue;
        std::string key = trim(line.substr(0, colon));
        std::string value = trim(line.substr(colon + 1));
        if (key == "processor") {
            if (hasCurrent)
                cpus.push_back(current);
            current = CpuRec();
            hasCurrent = true;
            continue;
        }
        if (key == "model name" || key == "Hardware")
            current.model = value;
        else if (key == "cpu MHz")
            current.speed = (uint32_t)std::atof(value.c_str());
    }
    if (hasCurrent)
        cpus.push_back(current);
    if (cpus.empty()) {
        uint32_t ncpu = queryCpuCount();
        cpus.assign(ncpu == 0 ? 1 : ncpu, CpuRec());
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
        if (std::sscanf(statLine.c_str(), "cpu%u %llu %llu %llu %llu %llu %llu", &idx, &user, &nice, &sys, &idle,
                &iowait, &irq)
            < 5)
            continue;
        if (idx >= cpus.size())
            continue;
        cpus[idx].user = user;
        cpus[idx].nice = nice;
        cpus[idx].sys = sys;
        cpus[idx].idle = idle;
        cpus[idx].irq = irq;
    }
#endif
    return cpus;
}

void queryMemory(uint64_t& total, uint64_t& available, uint64_t& process)
{
    total = 0;
    available = 0;
    process = 0;
#ifdef _WIN32
    MEMORYSTATUSEX memoryStatus;
    memoryStatus.dwLength = sizeof(MEMORYSTATUSEX);
    if (GlobalMemoryStatusEx(&memoryStatus)) {
        total = memoryStatus.ullTotalPhys;
        available = memoryStatus.ullAvailPhys;
    }
    PROCESS_MEMORY_COUNTERS pmc{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
        process = pmc.WorkingSetSize;
#elif defined(__linux__) || defined(__ANDROID__)
    std::string line;
    std::ifstream meminfo("/proc/meminfo");
    while (std::getline(meminfo, line)) {
        unsigned long long kb = 0;
        if (line.find("MemTotal:") != std::string::npos) {
            if (std::sscanf(line.c_str(), "MemTotal: %llu", &kb) == 1)
                total = kb * 1024ull;
        } else if (line.find("MemAvailable:") != std::string::npos) {
            if (std::sscanf(line.c_str(), "MemAvailable: %llu", &kb) == 1)
                available = kb * 1024ull;
        }
        if (total > 0 && available > 0)
            break;
    }
    std::ifstream status("/proc/self/status");
    while (std::getline(status, line)) {
        if (line.find("VmRSS:") != std::string::npos) {
            unsigned long long kb = 0;
            if (std::sscanf(line.c_str(), "VmRSS: %llu", &kb) == 1)
                process = kb * 1024ull;
            break;
        }
    }
#elif defined(__APPLE__)
    uint64_t memsize = 0;
    size_t len = sizeof(memsize);
    if (sysctlbyname("hw.memsize", &memsize, &len, nullptr, 0) == 0)
        total = memsize;
    mach_port_t host_port = mach_host_self();
    mach_msg_type_number_t host_size = HOST_VM_INFO_COUNT;
    vm_size_t pagesize = 0;
    host_page_size(host_port, &pagesize);
    vm_statistics_data_t vm_stat;
    if (host_statistics(host_port, HOST_VM_INFO, (host_info_t)&vm_stat, &host_size) == KERN_SUCCESS) {
        available = (uint64_t)vm_stat.free_count * (uint64_t)pagesize;
        if (total == 0)
            total = available
                + (uint64_t)(vm_stat.active_count + vm_stat.inactive_count + vm_stat.wire_count) * (uint64_t)pagesize;
    }
    mach_port_deallocate(mach_task_self(), host_port);
#ifdef MACH_TASK_BASIC_INFO
    mach_task_basic_info_data_t t_info;
    mach_msg_type_number_t t_info_count = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&t_info, &t_info_count) == KERN_SUCCESS)
        process = (uint64_t)t_info.resident_size;
#else
    struct task_basic_info t_info;
    mach_msg_type_number_t t_info_count = TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), TASK_BASIC_INFO, (task_info_t)&t_info, &t_info_count) == KERN_SUCCESS)
        process = (uint64_t)t_info.resident_size;
#endif
#endif
}

uint64_t queryUptime()
{
#ifdef _WIN32
    return GetTickCount64() / 1000ull;
#elif defined(__linux__) || defined(__ANDROID__)
    struct sysinfo info = {};
    if (sysinfo(&info) != 0)
        return 0;
    return (uint64_t)info.uptime;
#else
    struct timeval boot = {};
    size_t len = sizeof(boot);
    int mib[2] = {CTL_KERN, KERN_BOOTTIME};
    if (sysctl(mib, 2, &boot, &len, nullptr, 0) != 0)
        return 0;
    time_t now = time(nullptr);
    if (now < boot.tv_sec)
        return 0;
    return (uint64_t)(now - boot.tv_sec);
#endif
}

std::string queryEnv(const char* name)
{
    const char* value = std::getenv(name);
    return value != nullptr ? std::string(value) : std::string();
}

bool applySetEnv(const char* name, const char* value)
{
#ifdef _WIN32
    return _putenv_s(name, value) == 0;
#else
    return setenv(name, value, 1) == 0;
#endif
}

bool applyUnsetEnv(const char* name)
{
#ifdef _WIN32
    return _putenv_s(name, "") == 0;
#else
    return unsetenv(name) == 0;
#endif
}

std::vector<EnvRec> queryEnvs()
{
    std::vector<EnvRec> envs;
#ifdef _WIN32
    LPCH block = GetEnvironmentStringsA();
    if (block == nullptr)
        return envs;
    struct EnvBlock {
        LPCH p;
        ~EnvBlock() { if (p) FreeEnvironmentStringsA(p); }
    } guard{block};
    for (LPCSTR cur = block; *cur != '\0'; cur += std::strlen(cur) + 1) {
        if (*cur == '=')
            continue;
        const char* eq = std::strchr(cur, '=');
        if (eq == nullptr)
            continue;
        EnvRec rec;
        rec.key.assign(cur, (size_t)(eq - cur));
        rec.value = eq + 1;
        envs.push_back(rec);
    }
#else
    char** envp = nullptr;
#if defined(__APPLE__)
    envp = *_NSGetEnviron();
#else
    envp = environ;
#endif
    if (envp != nullptr) {
        for (char** cur = envp; *cur != nullptr; ++cur) {
            const char* eq = std::strchr(*cur, '=');
            if (eq == nullptr)
                continue;
            EnvRec rec;
            rec.key.assign(*cur, (size_t)(eq - *cur));
            rec.value = eq + 1;
            envs.push_back(rec);
        }
    }
#endif
    return envs;
}

std::string queryCurrentUser()
{
#ifdef _WIN32
    CHAR buffer[256] = {0};
    DWORD count = sizeof(buffer);
    if (!GetUserNameA(buffer, &count))
        return "";
    if (count > 0)
        count -= 1;
    return std::string(buffer, count);
#else
    uid_t uid = geteuid();
    struct passwd* pw = getpwuid(uid);
    if (pw == nullptr || pw->pw_name == nullptr)
        return "";
    return pw->pw_name;
#endif
}

std::string queryHomeDir()
{
#ifdef _WIN32
    std::string home = queryEnv("USERPROFILE");
    if (!home.empty())
        return stripTrailingSep(home);
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
        return "";
    struct TokenGuard {
        HANDLE h;
        ~TokenGuard() { if (h) CloseHandle(h); }
    } guard{token};
    char buf[MAX_PATH] = {0};
    DWORD size = MAX_PATH;
    BOOL ok = GetUserProfileDirectoryA(token, buf, &size);
    if (!ok && GetLastError() == ERROR_INSUFFICIENT_BUFFER && size > 0) {
        std::vector<char> big(size);
        ok = GetUserProfileDirectoryA(token, big.data(), &size);
        return ok ? stripTrailingSep(big.data()) : std::string();
    }
    return ok ? stripTrailingSep(buf) : std::string();
#else
    std::string home = queryEnv("HOME");
    if (!home.empty())
        return stripTrailingSep(home);
#if !defined(__ANDROID__)
    struct passwd* pw = getpwuid(geteuid());
    if (pw != nullptr && pw->pw_dir != nullptr)
        return pw->pw_dir;
#endif
    return "";
#endif
}

std::string queryTempDir()
{
#ifdef _WIN32
    char buf[MAX_PATH] = {0};
    DWORD n = GetTempPathA(MAX_PATH, buf);
    if (n == 0)
        return "";
    if (n < MAX_PATH)
        return stripTrailingSep(std::string(buf, n));
    std::vector<char> big(n);
    n = GetTempPathA((DWORD)big.size(), big.data());
    if (n == 0 || n >= big.size())
        return "";
    return stripTrailingSep(std::string(big.data(), n));
#else
    std::string tmp = queryEnv("TMPDIR");
    if (!tmp.empty())
        return stripTrailingSep(tmp);
#if defined(__APPLE__) && TARGET_OS_IPHONE
    return "";
#elif defined(__ANDROID__)
    return "/data/local/tmp";
#else
    return "/tmp";
#endif
#endif
}

int32_t queryUserUid()
{
#ifdef _WIN32
    return -1;
#else
    return (int32_t)geteuid();
#endif
}

int32_t queryUserGid()
{
#ifdef _WIN32
    return -1;
#else
    return (int32_t)getegid();
#endif
}

std::string queryUserShell()
{
#ifdef _WIN32
    return "";
#else
    struct passwd* pw = getpwuid(geteuid());
    if (pw == nullptr || pw->pw_shell == nullptr)
        return "";
    return pw->pw_shell;
#endif
}

std::vector<NicRec> queryNics()
{
    std::vector<NicRec> list;
#ifdef _WIN32
    ULONG flags = GAA_FLAG_INCLUDE_PREFIX;
    ULONG size = 15000;
    std::vector<uint8_t> buf(size);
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
        std::string mac = formatMac(a->PhysicalAddress, a->PhysicalAddressLength);
        bool internal = (a->IfType == IF_TYPE_SOFTWARE_LOOPBACK);
        std::string name = adapterName(a);
        if (a->FirstUnicastAddress == nullptr) {
            NicRec nic;
            nic.name = name;
            nic.mac = mac;
            nic.internal = internal ? 1 : 0;
            list.push_back(nic);
            continue;
        }
        for (auto* u = a->FirstUnicastAddress; u != nullptr; u = u->Next) {
            if (u->Address.lpSockaddr == nullptr)
                continue;
            int family = u->Address.lpSockaddr->sa_family;
            if (family != AF_INET && family != AF_INET6)
                continue;
            NicRec nic;
            nic.name = name;
            nic.mac = mac;
            nic.internal = internal ? 1 : 0;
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
#elif defined(__linux__) || defined(__ANDROID__)
    struct ifaddrs* addrs = nullptr;
    if (getifaddrs(&addrs) != 0)
        return list;
    struct IfAddrsGuard {
        ifaddrs* p;
        ~IfAddrsGuard() { if (p) freeifaddrs(p); }
    } guard{addrs};
    std::map<std::string, std::string> macs;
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
        NicRec nic;
        nic.name = p->ifa_name ? p->ifa_name : "";
        nic.internal = (p->ifa_flags & IFF_LOOPBACK) != 0 ? 1 : 0;
        fillIp(nic, p);
        auto it = macs.find(nic.name);
        if (it != macs.end())
            nic.mac = it->second;
        list.push_back(nic);
    }
#elif defined(__APPLE__)
    struct ifaddrs* addrs = nullptr;
    if (getifaddrs(&addrs) != 0)
        return list;
    struct IfAddrsGuard {
        ifaddrs* p;
        ~IfAddrsGuard() { if (p) freeifaddrs(p); }
    } guard{addrs};
    std::map<std::string, std::string> macs;
#if !TARGET_OS_IPHONE
    for (auto* p = addrs; p != nullptr; p = p->ifa_next) {
        if (p->ifa_addr == nullptr || p->ifa_addr->sa_family != AF_LINK)
            continue;
        auto* sdl = (sockaddr_dl*)p->ifa_addr;
        if (sdl->sdl_type != IFT_ETHER || sdl->sdl_alen == 0)
            continue;
        macs[p->ifa_name ? p->ifa_name : ""] = formatMac((unsigned char*)LLADDR(sdl), sdl->sdl_alen);
    }
#endif
    for (auto* p = addrs; p != nullptr; p = p->ifa_next) {
        if (p->ifa_addr == nullptr)
            continue;
        if (p->ifa_addr->sa_family != AF_INET && p->ifa_addr->sa_family != AF_INET6)
            continue;
        NicRec nic;
        nic.name = p->ifa_name ? p->ifa_name : "";
        nic.internal = (p->ifa_flags & IFF_LOOPBACK) != 0 ? 1 : 0;
        fillIp(nic, p);
#if !TARGET_OS_IPHONE
        auto it = macs.find(nic.name);
        if (it != macs.end())
            nic.mac = it->second;
#endif
        list.push_back(nic);
    }
#endif
    return list;
}

const CpuRec* cpuAt(int64_t list, int32_t i)
{
    auto it = gCpus.find(list);
    if (it == gCpus.end() || i < 0 || (size_t)i >= it->second.size())
        return nullptr;
    return &it->second[(size_t)i];
}

const EnvRec* envAt(int64_t list, int32_t i)
{
    auto it = gEnvs.find(list);
    if (it == gEnvs.end() || i < 0 || (size_t)i >= it->second.size())
        return nullptr;
    return &it->second[(size_t)i];
}

const NicRec* nicAt(int64_t list, int32_t i)
{
    auto it = gNics.find(list);
    if (it == gNics.end() || i < 0 || (size_t)i >= it->second.size())
        return nullptr;
    return &it->second[(size_t)i];
}

} // namespace

extern "C" {

const char* osGetSystemName()
{
    return intern(querySystemName());
}
const char* osGetSystemVersion()
{
    return intern(querySystemVersion());
}
const char* osGetDeviceName()
{
    return intern(queryDeviceName());
}
const char* osGetDeviceModel()
{
    return intern(queryDeviceModel());
}
const char* osGetEndianness()
{
    return intern(queryEndianness());
}
uint64_t osGetCpuCount()
{
    return queryCpuCount();
}
const char* osGetCpuArch()
{
    return intern(queryCpuArch());
}
uint64_t osGetUptime()
{
    return queryUptime();
}

void osQueryMemory()
{
    queryMemory(gMemTotal, gMemAvail, gMemProc);
}
uint64_t osMemoryTotal()
{
    return gMemTotal;
}
uint64_t osMemoryAvailable()
{
    return gMemAvail;
}
uint64_t osMemoryProcess()
{
    return gMemProc;
}

const char* osGetEnv(const char* name)
{
    return intern(queryEnv(name == nullptr ? "" : name));
}
int32_t osSetEnv(const char* name, const char* value)
{
    return applySetEnv(name ? name : "", value ? value : "") ? 1 : 0;
}
int32_t osUnsetEnv(const char* name)
{
    return applyUnsetEnv(name ? name : "") ? 1 : 0;
}

const char* osGetCurrentUser()
{
    return intern(queryCurrentUser());
}
const char* osGetHomeDir()
{
    return intern(queryHomeDir());
}
const char* osGetTempDir()
{
    return intern(queryTempDir());
}
int32_t osUserUid()
{
    return queryUserUid();
}
int32_t osUserGid()
{
    return queryUserGid();
}
const char* osUserShell()
{
    return intern(queryUserShell());
}

int64_t osCpuListOpen()
{
    int64_t id = gNextList++;
    gCpus[id] = queryCpus();
    return id;
}
uint64_t osCpuListCount(int64_t list)
{
    auto it = gCpus.find(list);
    return it == gCpus.end() ? 0 : (uint64_t)it->second.size();
}
const char* osCpuListModel(int64_t list, int32_t i)
{
    const CpuRec* r = cpuAt(list, i);
    return r == nullptr ? intern("") : intern(r->model);
}
uint32_t osCpuListSpeed(int64_t list, int32_t i)
{
    const CpuRec* r = cpuAt(list, i);
    return r == nullptr ? 0u : r->speed;
}
uint64_t osCpuListUser(int64_t list, int32_t i)
{
    const CpuRec* r = cpuAt(list, i);
    return r == nullptr ? 0ull : r->user;
}
uint64_t osCpuListNice(int64_t list, int32_t i)
{
    const CpuRec* r = cpuAt(list, i);
    return r == nullptr ? 0ull : r->nice;
}
uint64_t osCpuListSys(int64_t list, int32_t i)
{
    const CpuRec* r = cpuAt(list, i);
    return r == nullptr ? 0ull : r->sys;
}
uint64_t osCpuListIdle(int64_t list, int32_t i)
{
    const CpuRec* r = cpuAt(list, i);
    return r == nullptr ? 0ull : r->idle;
}
uint64_t osCpuListIrq(int64_t list, int32_t i)
{
    const CpuRec* r = cpuAt(list, i);
    return r == nullptr ? 0ull : r->irq;
}
void osCpuListClose(int64_t list)
{
    gCpus.erase(list);
}

int64_t osEnvListOpen()
{
    int64_t id = gNextList++;
    gEnvs[id] = queryEnvs();
    return id;
}
uint64_t osEnvListCount(int64_t list)
{
    auto it = gEnvs.find(list);
    return it == gEnvs.end() ? 0 : (uint64_t)it->second.size();
}
const char* osEnvListKey(int64_t list, int32_t i)
{
    const EnvRec* r = envAt(list, i);
    return r == nullptr ? intern("") : intern(r->key);
}
const char* osEnvListValue(int64_t list, int32_t i)
{
    const EnvRec* r = envAt(list, i);
    return r == nullptr ? intern("") : intern(r->value);
}
void osEnvListClose(int64_t list)
{
    gEnvs.erase(list);
}

int64_t osNicListOpen()
{
    int64_t id = gNextList++;
    gNics[id] = queryNics();
    return id;
}
uint64_t osNicListCount(int64_t list)
{
    auto it = gNics.find(list);
    return it == gNics.end() ? 0 : (uint64_t)it->second.size();
}
const char* osNicListName(int64_t list, int32_t i)
{
    const NicRec* r = nicAt(list, i);
    return r == nullptr ? intern("") : intern(r->name);
}
const char* osNicListAddress(int64_t list, int32_t i)
{
    const NicRec* r = nicAt(list, i);
    return r == nullptr ? intern("") : intern(r->address);
}
const char* osNicListNetmask(int64_t list, int32_t i)
{
    const NicRec* r = nicAt(list, i);
    return r == nullptr ? intern("") : intern(r->netmask);
}
const char* osNicListFamily(int64_t list, int32_t i)
{
    const NicRec* r = nicAt(list, i);
    return r == nullptr ? intern("") : intern(r->family);
}
const char* osNicListMac(int64_t list, int32_t i)
{
    const NicRec* r = nicAt(list, i);
    return r == nullptr ? intern("") : intern(r->mac);
}
int32_t osNicListInternal(int64_t list, int32_t i)
{
    const NicRec* r = nicAt(list, i);
    return r == nullptr ? 0 : r->internal;
}
void osNicListClose(int64_t list)
{
    gNics.erase(list);
}

}