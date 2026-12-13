
#include "./Process.h"
#include "./String.h"
#include <cstdlib>
#include <cstring>

#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
#include <Windows.h>
#include <direct.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#endif

namespace eokas {
    FileStream Process::open(const eokas::String& command, const eokas::String& mode) {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        FILE* handle = _popen(command.cstr(), mode.cstr());
        return FileStream(handle);
#else
        FILE* handle = popen(command.cstr(), mode.cstr());
        return FileStream(handle);
#endif
    }
    
    u32_t Process::getPID() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        return GetCurrentProcessId();
#else
        return getpid();
#endif
    }
    
    String Process::executingPath() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        char buf[MAX_PATH];
        DWORD ret = GetModuleFileNameA(NULL, buf, MAX_PATH);
        if (ret == 0)
            return "";
        return buf;
#else
        char buf[PATH_MAX];
        size_t ret = readlink("/proc/self/exe", buf, PATH_MAX - 1);
        if (ret <= 0 || (ret > PATH_MAX - 1))
            return "";
        buf[ret] = '\0';
        return buf;
#endif
    }
    
    String Process::workingPath() {
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        char buf[MAX_PATH] = { 0 };
        _getcwd(buf, MAX_PATH);
        return buf;
#else
        char buf[1024] = { 0 };
        getcwd(buf, 1024);
        return buf;
#endif
    }

    int Process::run(const String& command)
    {
        if (command.isEmpty())
            return -1;
        int status = std::system(command.cstr());
#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        return status;
#else
        if (status == -1)
            return -1;
        if (WIFEXITED(status))
            return WEXITSTATUS(status);
        return -1;
#endif
    }

    int Process::run(const String& file, const std::vector<String>& args)
    {
        if (file.isEmpty())
            return -1;

        auto quote = [](const String& value) -> String {
            String escaped = "\"";
            const char* p = value.cstr();
            for (size_t i = 0; p != nullptr && p[i] != '\0'; i++) {
                if (p[i] == '"')
                    escaped += "\\\"";
                else
                    escaped += String::format("%c", p[i]);
            }
            escaped += "\"";
            return escaped;
        };

        String cmd = quote(file);
        for (const String& arg : args) {
            cmd += " ";
            cmd += quote(arg);
        }

#if _EOKAS_OS == _EOKAS_OS_WIN64 || _EOKAS_OS == _EOKAS_OS_WIN32
        STARTUPINFOA si;
        PROCESS_INFORMATION pi;
        ZeroMemory(&si, sizeof(si));
        si.cb = sizeof(si);
        ZeroMemory(&pi, sizeof(pi));

        std::vector<char> buffer(cmd.length() + 1);
        memcpy(buffer.data(), cmd.cstr(), cmd.length() + 1);

        if (!CreateProcessA(file.cstr(), buffer.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi))
            return -1;

        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD code = 1;
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        return (int) code;
#else
        int status = std::system(cmd.cstr());
        if (status == -1)
            return -1;
        if (WIFEXITED(status))
            return WEXITSTATUS(status);
        return -1;
#endif
    }
}
