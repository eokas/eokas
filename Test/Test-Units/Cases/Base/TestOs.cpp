#include "Unit.h"

#include <cstdio>

using namespace eokas;

namespace {

bool isHexByte(const String& s) {
    if (s.length() != 2)
        return false;
    for (size_t i = 0; i < 2; ++i) {
        char c = s.at(i);
        bool ok = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
        if (!ok)
            return false;
    }
    return true;
}

bool isMac(const String& mac) {
    if (mac.isEmpty())
        return true;
    StringVector parts = mac.split(":");
    if (parts.size() != 6 && parts.size() != 8)
        return false;
    for (const auto& part : parts) {
        if (!isHexByte(part))
            return false;
    }
    return true;
}

bool isIPv4(const String& s) {
    StringVector parts = s.split(".");
    if (parts.size() != 4)
        return false;
    for (const auto& part : parts) {
        if (part.isEmpty() || part.length() > 3)
            return false;
        if (part.length() > 1 && part.at(0) == '0')
            return false;
        int n = 0;
        for (size_t i = 0; i < part.length(); ++i) {
            char c = part.at(i);
            if (c < '0' || c > '9')
                return false;
            n = n * 10 + (c - '0');
            if (n > 255)
                return false;
        }
    }
    return true;
}

bool isIPv6(const String& s) {
    if (s.isEmpty() || s.length() > 45 || !s.contains(":"))
        return false;
    for (size_t i = 0; i < s.length(); ++i) {
        char c = s.at(i);
        bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')
            || c == ':' || c == '.';
        if (!ok)
            return false;
    }
    return true;
}

bool isLoopbackAddress(const NetInterface& nic) {
    if (nic.family == "IPv4") {
        StringVector parts = nic.address.split(".");
        return parts.size() == 4 && parts[0] == "127";
    }
    if (nic.family == "IPv6")
        return nic.address == "::1" || nic.address == "0:0:0:0:0:0:0:1";
    return false;
}

bool isRootPath(const String& path) {
    if (path == OS::pathSep)
        return true;
    return path.length() == 3 && path.at(1) == ':' && path.endsWith(OS::pathSep);
}

bool envHasKey(const StringMap& envs, const String& key) {
    String upper = key.toUpper();
    for (const auto& kv : envs) {
        if (kv.first.toUpper() == upper)
            return true;
    }
    return false;
}

String envValue(const StringMap& envs, const String& key) {
    String upper = key.toUpper();
    for (const auto& kv : envs) {
        if (kv.first.toUpper() == upper)
            return kv.second;
    }
    return String();
}

bool isVersionLike(const String& s) {
    if (s.isEmpty())
        return false;
    bool digit = false;
    for (size_t i = 0; i < s.length(); ++i) {
        char c = s.at(i);
        if (c >= '0' && c <= '9')
            digit = true;
        else if (c != '.' && c != '-' && c != '_')
            return false;
    }
    return digit;
}

}

EOKAS_TEST_CASE(osConstants) {
    MemoryState memory;
    EOKAS_EXPECT(memory.total == 0);
    EOKAS_EXPECT(memory.available == 0);
    EOKAS_EXPECT(memory.process == 0);

    CpuTimes times;
    EOKAS_EXPECT(times.user == 0);
    EOKAS_EXPECT(times.nice == 0);
    EOKAS_EXPECT(times.sys == 0);
    EOKAS_EXPECT(times.idle == 0);
    EOKAS_EXPECT(times.irq == 0);

    CpuInfo cpu;
    EOKAS_EXPECT(cpu.model.isEmpty());
    EOKAS_EXPECT(cpu.speed == 0);
    EOKAS_EXPECT(cpu.times.user == 0);
    EOKAS_EXPECT(cpu.times.idle == 0);

    UserInfo user;
    EOKAS_EXPECT(user.name.isEmpty());
    EOKAS_EXPECT(user.uid == -1);
    EOKAS_EXPECT(user.gid == -1);
    EOKAS_EXPECT(user.home.isEmpty());
    EOKAS_EXPECT(user.shell.isEmpty());

    NetInterface nic;
    EOKAS_EXPECT(nic.name.isEmpty());
    EOKAS_EXPECT(nic.address.isEmpty());
    EOKAS_EXPECT(nic.netmask.isEmpty());
    EOKAS_EXPECT(nic.family.isEmpty());
    EOKAS_EXPECT(nic.mac.isEmpty());
    EOKAS_EXPECT(!nic.internal);

#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    EOKAS_EXPECT(OS::lineSep == "\r\n");
    EOKAS_EXPECT(OS::pathSep == "\\");
    EOKAS_EXPECT(OS::pathDelim == ";");
    EOKAS_EXPECT(OS::devNull == "NUL");
#else
    EOKAS_EXPECT(OS::lineSep == "\n");
    EOKAS_EXPECT(OS::pathSep == "/");
    EOKAS_EXPECT(OS::pathDelim == ":");
    EOKAS_EXPECT(OS::devNull == "/dev/null");
#endif
    EOKAS_EXPECT(OS::lineSep != OS::pathSep);
    EOKAS_EXPECT(OS::pathSep != OS::pathDelim);
    EOKAS_EXPECT(OS::lineSep != OS::pathDelim);
    EOKAS_EXPECT(!OS::devNull.contains(OS::pathSep) || OS::devNull.startsWith(OS::pathSep));
    return 0;
}

EOKAS_TEST_CASE(osSystem) {
    String name = OS::getSystemName();
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    EOKAS_EXPECT(name == "Windows");
#elif _EOKAS_OS == _EOKAS_OS_LINUX
    EOKAS_EXPECT(name == "Linux");
#elif _EOKAS_OS == _EOKAS_OS_MACOS
    EOKAS_EXPECT(name == "macOS");
#elif _EOKAS_OS == _EOKAS_OS_IOS
    EOKAS_EXPECT(name == "iOS");
#elif _EOKAS_OS == _EOKAS_OS_ANDROID
    EOKAS_EXPECT(name == "Android");
#else
    EOKAS_EXPECT(name == "Unknown");
#endif
    EOKAS_EXPECT(OS::getSystemName() == name);

    String version = OS::getSystemVersion();
    String device = OS::getDeviceName();
    String model = OS::getDeviceModel();
    EOKAS_EXPECT(version.cstr() != nullptr);
    EOKAS_EXPECT(device.cstr() != nullptr);
    EOKAS_EXPECT(model.cstr() != nullptr);
    EOKAS_EXPECT(!version.contains("\n") && !version.contains("\r"));
    EOKAS_EXPECT(!device.contains("\n") && !device.contains("\r"));
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    EOKAS_EXPECT(isVersionLike(version));
    EOKAS_EXPECT(version.split(".").size() >= 3);
    EOKAS_EXPECT(!device.isEmpty());
#elif _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_MACOS
    EOKAS_EXPECT(isVersionLike(version));
    EOKAS_EXPECT(!device.isEmpty());
#endif

    const u16_t word = 1;
    bool little = *reinterpret_cast<const u8_t*>(&word) == 1;
    String endian = OS::getEndianness();
    EOKAS_EXPECT(endian == (little ? "LE" : "BE"));
    EOKAS_EXPECT(OS::getEndianness() == endian);
    return 0;
}

EOKAS_TEST_CASE(osCpu) {
    u32_t ncpu = OS::getCpuCount();
    EOKAS_EXPECT(ncpu > 0);
    EOKAS_EXPECT(OS::getCpuCount() == ncpu);

    String arch = OS::getCpuArch();
#if _EOKAS_ARCH == _EOKAS_ARCH_X86
    EOKAS_EXPECT(arch == "x86");
#elif _EOKAS_ARCH == _EOKAS_ARCH_X64
    EOKAS_EXPECT(arch == "x64");
#elif _EOKAS_ARCH == _EOKAS_ARCH_ARM32
    EOKAS_EXPECT(arch == "armv7");
#elif _EOKAS_ARCH == _EOKAS_ARCH_ARM64
    EOKAS_EXPECT(arch == "arm64");
#elif _EOKAS_ARCH == _EOKAS_ARCH_MIPS
    EOKAS_EXPECT(arch == "mips");
#elif _EOKAS_ARCH == _EOKAS_ARCH_SUPERH
    EOKAS_EXPECT(arch == "superh");
#elif _EOKAS_ARCH == _EOKAS_ARCH_POWERPC
    EOKAS_EXPECT(arch == "ppc");
#elif _EOKAS_ARCH == _EOKAS_ARCH_POWERPC64
    EOKAS_EXPECT(arch == "ppc64");
#elif _EOKAS_ARCH == _EOKAS_ARCH_SPARC
    EOKAS_EXPECT(arch == "sparc");
#elif _EOKAS_ARCH == _EOKAS_ARCH_M68K
    EOKAS_EXPECT(arch == "m68k");
#else
    EOKAS_EXPECT(arch == "unknown");
#endif
    EOKAS_EXPECT(OS::getCpuArch() == arch);

    auto cpus = OS::getCpus();
    auto cpusAgain = OS::getCpus();
    EOKAS_EXPECT(!cpus.empty());
    EOKAS_EXPECT(cpusAgain.size() == cpus.size());
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32 || _EOKAS_OS == _EOKAS_OS_MACOS || _EOKAS_OS == _EOKAS_OS_IOS || _EOKAS_OS == _EOKAS_OS_LINUX
    EOKAS_EXPECT(cpus.size() == ncpu);
#endif
    for (size_t i = 0; i < cpus.size(); ++i) {
        EOKAS_EXPECT(cpus[i].model.cstr() != nullptr);
        EOKAS_EXPECT(cpusAgain[i].model == cpus[i].model);
        EOKAS_EXPECT(cpusAgain[i].speed == cpus[i].speed);
    }
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32 || _EOKAS_OS == _EOKAS_OS_MACOS
    EOKAS_EXPECT(!cpus[0].model.isEmpty());
#endif
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32 || _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_MACOS
    bool hasTicks = false;
    for (const auto& cpu : cpus) {
        if (cpu.times.user + cpu.times.sys + cpu.times.idle > 0)
            hasTicks = true;
    }
    EOKAS_EXPECT(hasTicks);
#endif
    return 0;
}

EOKAS_TEST_CASE(osMemory) {
    MemoryState dirty;
    dirty.total = 1;
    dirty.available = 2;
    dirty.process = 3;
    OS::getMemoryState(dirty);
    EOKAS_EXPECT(dirty.total > 0);
    EOKAS_EXPECT(dirty.process > 0);
    EOKAS_EXPECT(dirty.available <= dirty.total);
    EOKAS_EXPECT(dirty.process <= dirty.total);
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32 || _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_MACOS
    EOKAS_EXPECT(dirty.available > 0);
#endif

    MemoryState memory;
    OS::getMemoryState(memory);
    EOKAS_EXPECT(memory.total == dirty.total);
    EOKAS_EXPECT(memory.process > 0);
    EOKAS_EXPECT(memory.available <= memory.total);
    return 0;
}

EOKAS_TEST_CASE(osUptime) {
    u64_t a = OS::getUptime();
    u64_t b = OS::getUptime();
    EOKAS_EXPECT(a > 0);
    EOKAS_EXPECT(b >= a);
    EOKAS_EXPECT(b - a < 5);
    EOKAS_EXPECT(b < 365ull * 24ull * 3600ull * 80ull);
    return 0;
}

EOKAS_TEST_CASE(osEnv) {
    const String missing = "EOKAS_UNIT_OS_MISSING_KEY_XYZ";
    EOKAS_EXPECT(OS::getEnv(missing).isEmpty());

    StringMap before = OS::getEnvs();
    EOKAS_EXPECT(!before.empty());
    EOKAS_EXPECT(!envHasKey(before, missing));

    String path = OS::getEnv("PATH");
    EOKAS_EXPECT(!path.isEmpty());
    EOKAS_EXPECT(envHasKey(before, "PATH"));
    EOKAS_EXPECT(envValue(before, "PATH") == path);
    if (path.contains(OS::pathDelim)) {
        StringVector dirs = path.split(OS::pathDelim);
        EOKAS_EXPECT(dirs.size() >= 2);
        bool anyDir = false;
        for (const auto& dir : dirs) {
            if (!dir.isEmpty())
                anyDir = true;
        }
        EOKAS_EXPECT(anyDir);
    }

    for (const auto& kv : before) {
        EOKAS_EXPECT(!kv.first.isEmpty());
        EOKAS_EXPECT(kv.first.at(0) != '=');
        EOKAS_EXPECT(!kv.first.contains("="));
        EOKAS_EXPECT(OS::getEnv(kv.first) == kv.second);
    }

    const String key = "EOKAS_UNIT_OS_ENV";
    OS::unsetEnv(key);
    EOKAS_EXPECT(OS::getEnv(key).isEmpty());

    EOKAS_EXPECT(OS::setEnv(key, "eokas"));
    EOKAS_EXPECT(OS::getEnv(key) == "eokas");
    StringMap afterSet = OS::getEnvs();
    EOKAS_EXPECT(envHasKey(afterSet, key));
    EOKAS_EXPECT(envValue(afterSet, key) == "eokas");
    EOKAS_EXPECT(afterSet.find(key) != afterSet.end());
    EOKAS_EXPECT(afterSet.find(key)->second == "eokas");

    EOKAS_EXPECT(OS::setEnv(key, "rewrite"));
    EOKAS_EXPECT(OS::getEnv(key) == "rewrite");
    EOKAS_EXPECT(envValue(OS::getEnvs(), key) == "rewrite");

    EOKAS_EXPECT(OS::setEnv(key, "a=b;c"));
    EOKAS_EXPECT(OS::getEnv(key) == "a=b;c");
    EOKAS_EXPECT(envValue(OS::getEnvs(), key) == "a=b;c");

#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    EOKAS_EXPECT(OS::setEnv(key, ""));
    EOKAS_EXPECT(OS::getEnv(key).isEmpty());
    EOKAS_EXPECT(!envHasKey(OS::getEnvs(), key));
#else
    EOKAS_EXPECT(OS::setEnv(key, ""));
    EOKAS_EXPECT(OS::getEnv(key).isEmpty());
    EOKAS_EXPECT(envHasKey(OS::getEnvs(), key));
    EOKAS_EXPECT(envValue(OS::getEnvs(), key).isEmpty());
    EOKAS_EXPECT(OS::unsetEnv(key));
    EOKAS_EXPECT(!envHasKey(OS::getEnvs(), key));
#endif

    EOKAS_EXPECT(OS::unsetEnv(key));
    EOKAS_EXPECT(OS::getEnv(key).isEmpty());
    EOKAS_EXPECT(!envHasKey(OS::getEnvs(), key));
    EOKAS_EXPECT(OS::unsetEnv(key));
    return 0;
}

EOKAS_TEST_CASE(osUser) {
    String user = OS::getCurrentUser();
    EOKAS_EXPECT(user.cstr() != nullptr);
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32 || _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_MACOS
    EOKAS_EXPECT(!user.isEmpty());
    EOKAS_EXPECT(!user.contains("\n"));
    EOKAS_EXPECT(OS::getCurrentUser() == user);
#endif

    String home = OS::getHomeDir();
    UserInfo info = OS::getUserInfo();
    EOKAS_EXPECT(info.home == home);
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
    EOKAS_EXPECT(!home.isEmpty());
    EOKAS_EXPECT(File::isFolder(home));
    EOKAS_EXPECT(isRootPath(home) || !home.endsWith(OS::pathSep));
    EOKAS_EXPECT(info.name == user);
    EOKAS_EXPECT(info.uid == -1);
    EOKAS_EXPECT(info.gid == -1);
    EOKAS_EXPECT(info.shell.isEmpty());
    String profile = OS::getEnv("USERPROFILE");
    if (!profile.isEmpty()) {
        while (profile.length() > 1 && profile.endsWith(OS::pathSep)) {
            if (profile.length() == 3 && profile.at(1) == ':')
                break;
            profile.remove(profile.length() - 1, 1);
        }
        EOKAS_EXPECT(home == profile);
    }
#elif _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_MACOS || _EOKAS_OS == _EOKAS_OS_IOS
    EOKAS_EXPECT(!home.isEmpty());
    EOKAS_EXPECT(File::isFolder(home));
    EOKAS_EXPECT(isRootPath(home) || !home.endsWith(OS::pathSep));
    EOKAS_EXPECT(info.uid >= 0);
    EOKAS_EXPECT(info.gid >= 0);
    if (!info.name.isEmpty())
        EOKAS_EXPECT(info.name == user);
    String homeEnv = OS::getEnv("HOME");
    if (!homeEnv.isEmpty()) {
        while (homeEnv.length() > 1 && homeEnv.endsWith(OS::pathSep))
            homeEnv.remove(homeEnv.length() - 1, 1);
        EOKAS_EXPECT(home == homeEnv);
    }
#endif
    EOKAS_EXPECT(OS::getHomeDir() == home);
    return 0;
}

EOKAS_TEST_CASE(osTemp) {
    String tmp = OS::getTempDir();
    EOKAS_EXPECT(tmp.cstr() != nullptr);
#if _EOKAS_OS == _EOKAS_OS_IOS
    EOKAS_EXPECT(tmp.isEmpty() || File::isFolder(tmp));
#elif _EOKAS_OS == _EOKAS_OS_ANDROID
    EOKAS_EXPECT(tmp == "/data/local/tmp" || !tmp.isEmpty());
#else
    EOKAS_EXPECT(!tmp.isEmpty());
    EOKAS_EXPECT(File::isFolder(tmp));
    EOKAS_EXPECT(isRootPath(tmp) || !tmp.endsWith(OS::pathSep));
    EOKAS_EXPECT(OS::getTempDir() == tmp);

    String path = tmp + OS::pathSep + "eokas-os-unit.tmp";
    String content = "eokas-os-temp";
    EOKAS_EXPECT(File::writeText(path, content));
    EOKAS_EXPECT(File::exists(path));
    EOKAS_EXPECT(File::isFile(path));
    String loaded;
    EOKAS_EXPECT(File::readText(path, loaded));
    EOKAS_EXPECT(loaded == content);
    std::remove(path.cstr());
    EOKAS_EXPECT(!File::exists(path));
#endif
    return 0;
}

EOKAS_TEST_CASE(osNet) {
    auto ifs = OS::getNetInterfaces();
    auto again = OS::getNetInterfaces();
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32 || _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_MACOS
    EOKAS_EXPECT(!ifs.empty());
    EOKAS_EXPECT(again.size() == ifs.size());
#endif
    bool hasLoopback = false;
    bool hasLoopbackV4 = false;
    for (const auto& nic : ifs) {
        EOKAS_EXPECT(!nic.name.isEmpty());
        EOKAS_EXPECT(!nic.name.contains("\n"));
        EOKAS_EXPECT(!nic.name.startsWith("{"));
        EOKAS_EXPECT(isMac(nic.mac));
        EOKAS_EXPECT(nic.family.isEmpty() || nic.family == "IPv4" || nic.family == "IPv6");
        if (nic.family == "IPv4") {
            EOKAS_EXPECT(isIPv4(nic.address));
            if (!nic.netmask.isEmpty())
                EOKAS_EXPECT(isIPv4(nic.netmask));
            if (isLoopbackAddress(nic)) {
                EOKAS_EXPECT(!nic.netmask.isEmpty());
                EOKAS_EXPECT(isIPv4(nic.netmask));
                hasLoopbackV4 = true;
            }
        } else if (nic.family == "IPv6") {
            EOKAS_EXPECT(isIPv6(nic.address));
            if (!nic.netmask.isEmpty())
                EOKAS_EXPECT(isIPv6(nic.netmask));
        } else {
            EOKAS_EXPECT(nic.address.isEmpty());
            EOKAS_EXPECT(nic.netmask.isEmpty());
        }
        if (isLoopbackAddress(nic)) {
            EOKAS_EXPECT(nic.internal);
            hasLoopback = true;
        }
        if (nic.internal && nic.family == "IPv4")
            EOKAS_EXPECT(isLoopbackAddress(nic) || nic.address.startsWith("127."));
    }
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32 || _EOKAS_OS == _EOKAS_OS_LINUX || _EOKAS_OS == _EOKAS_OS_MACOS
    EOKAS_EXPECT(hasLoopback);
    EOKAS_EXPECT(hasLoopbackV4);
#endif
    return 0;
}
