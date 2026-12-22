#include "eokas.io.native.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <conio.h>
#include <direct.h>
#include <io.h>
#else
#include <dirent.h>
#include <termios.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#endif

namespace {
    thread_local std::vector<uint8_t> gBuf;
    thread_local std::string gText;

    FILE* asFile(int64_t h) {
        return reinterpret_cast<FILE*>(static_cast<intptr_t>(h));
    }
    int64_t toHandle(FILE* f) {
        return static_cast<int64_t>(reinterpret_cast<intptr_t>(f));
    }
    const char* intern(const std::string& s) {
        gText = s;
        return gText.c_str();
    }

    struct FileRec {
        std::string name;
        uint64_t size = 0;
        int32_t isFile = 0;
        int32_t isHidden = 0;
        int64_t atime = 0;
        int64_t mtime = 0;
        int64_t ctime = 0;
    };

    int64_t gNextList = 1;
    std::map<int64_t, std::vector<FileRec>> gInfos;
    std::map<int64_t, std::vector<std::string>> gNames;

    int64_t storeNames(std::vector<std::string> names) {
        int64_t id = gNextList++;
        gNames[id] = std::move(names);
        return id;
    }

#ifdef _WIN32
    struct FindGuard {
        HANDLE h;
        ~FindGuard() { if (h != INVALID_HANDLE_VALUE) FindClose(h); }
    };
#else
    struct DirGuard {
        DIR* d;
        ~DirGuard() { if (d) closedir(d); }
    };
#endif

#ifdef _WIN32
    void fileTimeToUnix(FILETIME* ft, int64_t* out) {
        ULARGE_INTEGER uln;
        uln.LowPart = ft->dwLowDateTime;
        uln.HighPart = ft->dwHighDateTime;
        *out = (int64_t)((uln.QuadPart - 116444736000000000ULL) / 10000000ULL);
    }
#else
    uint32_t consoleExtended(uint32_t scan) {
        return 0xE000u | scan;
    }

    uint32_t mapPosixEscape(const unsigned char* seq, int len) {
        if (seq == nullptr || len <= 0)
            return 0;

        if (seq[0] == 'O' && len >= 2) {
            switch (seq[1]) {
                case 'P': return consoleExtended(0x3B);
                case 'Q': return consoleExtended(0x3C);
                case 'R': return consoleExtended(0x3D);
                case 'S': return consoleExtended(0x3E);
                case 'H': return consoleExtended(0x47);
                case 'F': return consoleExtended(0x4F);
                default: return 0;
            }
        }

        if (seq[0] != '[')
            return 0;

        if (len == 2) {
            switch (seq[1]) {
                case 'A': return consoleExtended(0x48);
                case 'B': return consoleExtended(0x50);
                case 'C': return consoleExtended(0x4D);
                case 'D': return consoleExtended(0x4B);
                case 'H': return consoleExtended(0x47);
                case 'F': return consoleExtended(0x4F);
                default: break;
            }
        }

        int num = 0;
        bool gotNum = false;
        bool inModifier = false;
        unsigned char last = 0;
        for (int i = 1; i < len; i++) {
            if (seq[i] == ';') {
                inModifier = true;
                continue;
            }
            if (seq[i] >= '0' && seq[i] <= '9') {
                if (!inModifier) {
                    num = num * 10 + (seq[i] - '0');
                    gotNum = true;
                }
            } else {
                last = seq[i];
            }
        }

        if (last == '~' && gotNum) {
            switch (num) {
                case 1: return consoleExtended(0x47);
                case 2: return consoleExtended(0x52);
                case 3: return consoleExtended(0x53);
                case 4: return consoleExtended(0x4F);
                case 5: return consoleExtended(0x49);
                case 6: return consoleExtended(0x51);
                case 11: return consoleExtended(0x3B);
                case 12: return consoleExtended(0x3C);
                case 13: return consoleExtended(0x3D);
                case 14: return consoleExtended(0x3E);
                case 15: return consoleExtended(0x3F);
                case 17: return consoleExtended(0x40);
                case 18: return consoleExtended(0x41);
                case 19: return consoleExtended(0x42);
                case 20: return consoleExtended(0x43);
                case 21: return consoleExtended(0x44);
                case 23: return consoleExtended(0x85);
                case 24: return consoleExtended(0x86);
                default: return 0;
            }
        }

        if (last >= 'A' && last <= 'Z') {
            switch (last) {
                case 'A': return consoleExtended(0x48);
                case 'B': return consoleExtended(0x50);
                case 'C': return consoleExtended(0x4D);
                case 'D': return consoleExtended(0x4B);
                case 'H': return consoleExtended(0x47);
                case 'F': return consoleExtended(0x4F);
                default: break;
            }
        }
        return 0;
    }

    uint32_t posixReadKey() {
        const int fd = STDIN_FILENO;
        auto readByte = [fd](unsigned char* out) -> ssize_t {
            return read(fd, out, 1);
        };

        if (!isatty(fd)) {
            unsigned char ch = 0;
            ssize_t n = readByte(&ch);
            if (n <= 0)
                return 0;
            return (uint32_t)ch;
        }

        termios oldt;
        if (tcgetattr(fd, &oldt) != 0) {
            unsigned char ch = 0;
            ssize_t n = readByte(&ch);
            if (n <= 0)
                return 0;
            return (uint32_t)ch;
        }

        termios raw = oldt;
        raw.c_lflag &= ~(ICANON | ECHO);
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;
        if (tcsetattr(fd, TCSANOW, &raw) != 0)
            return 0;

        unsigned char ch = 0;
        ssize_t n = readByte(&ch);
        if (n <= 0) {
            tcsetattr(fd, TCSANOW, &oldt);
            return 0;
        }

        if (ch != 0x1B) {
            tcsetattr(fd, TCSANOW, &oldt);
            return (uint32_t)ch;
        }

        termios timed = raw;
        timed.c_cc[VMIN] = 0;
        timed.c_cc[VTIME] = 1;
        tcsetattr(fd, TCSANOW, &timed);

        unsigned char seq[8] = { 0 };
        int len = 0;
        unsigned char next = 0;
        if (readByte(&next) > 0) {
            seq[len++] = next;
            if (next == 'O') {
                if (readByte(&next) > 0 && len < 8)
                    seq[len++] = next;
            } else if (next == '[') {
                while (len < 8) {
                    if (readByte(&next) <= 0)
                        break;
                    seq[len++] = next;
                    if (next >= 0x40 && next <= 0x7E)
                        break;
                }
            }
        }

        tcsetattr(fd, TCSANOW, &oldt);
        if (len == 0)
            return 27;
        uint32_t mapped = mapPosixEscape(seq, len);
        return mapped != 0 ? mapped : 27;
    }
#endif
}

extern "C" {

int64_t ioFileOpen(const char* path, const char* mode) {
    if (path == nullptr || mode == nullptr)
        return 0;
    FILE* f = fopen(path, mode);
    return toHandle(f);
}

void ioFileClose(int64_t h) {
    FILE* f = asFile(h);
    if (f != nullptr)
        fclose(f);
}

int32_t ioFileEos(int64_t h) {
    FILE* f = asFile(h);
    if (f == nullptr)
        return 1;
    return feof(f) != 0 ? 1 : 0;
}

uint64_t ioFilePos(int64_t h) {
    FILE* f = asFile(h);
    if (f == nullptr)
        return 0;
#ifdef _WIN32
    __int64 pos = _ftelli64(f);
#else
    off_t pos = ftello(f);
#endif
    return pos < 0 ? 0 : (uint64_t)pos;
}

uint64_t ioFileSize(int64_t h) {
    FILE* f = asFile(h);
    if (f == nullptr)
        return 0;
#ifdef _WIN32
    __int64 pos = _ftelli64(f);
    _fseeki64(f, 0, SEEK_END);
    __int64 len = _ftelli64(f);
    _fseeki64(f, pos, SEEK_SET);
#else
    off_t pos = ftello(f);
    fseeko(f, 0, SEEK_END);
    off_t len = ftello(f);
    fseeko(f, pos, SEEK_SET);
#endif
    return len < 0 ? 0 : (uint64_t)len;
}

uint64_t ioFileReadToBuf(int64_t h, uint64_t size) {
    FILE* f = asFile(h);
    if (f == nullptr || size == 0) {
        gBuf.clear();
        return 0;
    }
    gBuf.resize((size_t)size);
    size_t n = fread(gBuf.data(), 1, (size_t)size, f);
    gBuf.resize(n);
    return (uint64_t)n;
}

uint8_t ioFileBufAt(int32_t i) {
    if (i < 0 || i >= (int32_t)gBuf.size())
        return 0;
    return gBuf[(size_t)i];
}

void ioFileBufSet(int32_t i, uint8_t b) {
    if (i < 0)
        return;
    if (i >= (int32_t)gBuf.size())
        gBuf.resize((size_t)i + 1);
    gBuf[(size_t)i] = b;
}

uint64_t ioFileWriteBuf(int64_t h, uint64_t count) {
    FILE* f = asFile(h);
    if (f == nullptr || count == 0)
        return 0;
    size_t n = (size_t)count;
    if (n > gBuf.size())
        n = gBuf.size();
    return (uint64_t)fwrite(gBuf.data(), 1, n, f);
}

int32_t ioFileSeek(int64_t h, int64_t offset, int32_t origin) {
    FILE* f = asFile(h);
    if (f == nullptr)
        return 0;
    int whence = SEEK_CUR;
    if (origin == 0) whence = SEEK_SET;
    else if (origin == 2) whence = SEEK_END;
#ifdef _WIN32
    return _fseeki64(f, offset, whence) == 0 ? 1 : 0;
#else
    return fseeko(f, (off_t)offset, whence) == 0 ? 1 : 0;
#endif
}

void ioFileFlush(int64_t h) {
    FILE* f = asFile(h);
    if (f != nullptr)
        fflush(f);
}

int32_t ioFileExists(const char* path) {
    if (path == nullptr)
        return 0;
#ifdef _WIN32
    return _access(path, 0) == 0 ? 1 : 0;
#else
    return access(path, F_OK) == 0 ? 1 : 0;
#endif
}

int32_t ioFileIsFile(const char* path) {
    if (path == nullptr)
        return 0;
#ifdef _WIN32
    DWORD attr = GetFileAttributesA(path);
    if (attr == INVALID_FILE_ATTRIBUTES)
        return 0;
    return !(attr & FILE_ATTRIBUTE_DIRECTORY) ? 1 : 0;
#else
    if (access(path, 0) != 0)
        return 0;
    struct stat status;
    stat(path, &status);
    return (status.st_mode & S_IFREG) ? 1 : 0;
#endif
}

int32_t ioFileIsFolder(const char* path) {
    if (path == nullptr)
        return 0;
#ifdef _WIN32
    DWORD attr = GetFileAttributesA(path);
    if (attr == INVALID_FILE_ATTRIBUTES)
        return 0;
    return (attr & FILE_ATTRIBUTE_DIRECTORY) ? 1 : 0;
#else
    if (access(path, 0) != 0)
        return 0;
    struct stat status;
    stat(path, &status);
    return (status.st_mode & S_IFDIR) ? 1 : 0;
#endif
}

int32_t ioFileMkdir(const char* path) {
    if (path == nullptr)
        return 0;
#ifdef _WIN32
    int ret = _mkdir(path);
#else
    int ret = mkdir(path, 0755);
#endif
    if (ret == 0 || errno == EEXIST || ioFileIsFolder(path))
        return 1;
    return 0;
}

const char* ioFileAbsolutePath(const char* path) {
    if (path == nullptr)
        return intern("");
#ifdef _WIN32
    char resolved[MAX_PATH] = { 0 };
    _fullpath(resolved, path, MAX_PATH);
    return intern(resolved);
#else
    char resolved[PATH_MAX] = { 0 };
    realpath(path, resolved);
    return intern(resolved);
#endif
}

int64_t ioInfoListOpen(const char* path) {
    std::vector<FileRec> list;
    if (path == nullptr)
        return 0;
#ifdef _WIN32
    std::string search = std::string(path);
    if (!search.empty() && search.back() != '/' && search.back() != '\\')
        search += "/";
    search += "*";
    WIN32_FIND_DATAA f;
    HANDLE h = FindFirstFileA(search.c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) {
        FindGuard guard{h};
        do {
            FileRec info;
            info.name = f.cFileName;
            ULARGE_INTEGER n;
            n.LowPart = f.nFileSizeLow;
            n.HighPart = f.nFileSizeHigh;
            info.size = n.QuadPart;
            info.isFile = !(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 1 : 0;
            info.isHidden = (f.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) ? 1 : 0;
            fileTimeToUnix(&f.ftLastAccessTime, &info.atime);
            fileTimeToUnix(&f.ftLastWriteTime, &info.mtime);
            fileTimeToUnix(&f.ftCreationTime, &info.ctime);
            list.push_back(info);
        } while (FindNextFileA(h, &f));
    }
#else
    DIR* dir = opendir(path);
    if (dir != nullptr) {
        DirGuard guard{dir};
        dirent* ptr = nullptr;
        while ((ptr = readdir(dir)) != nullptr) {
            FileRec info;
            info.name = ptr->d_name;
            std::string full = std::string(path) + "/" + info.name;
            struct stat status;
            stat(full.c_str(), &status);
            info.size = (uint64_t)status.st_size;
            info.isFile = (status.st_mode & S_IFREG) != 0 ? 1 : 0;
            info.isHidden = 0;
            info.atime = (int64_t)status.st_atime;
            info.mtime = (int64_t)status.st_mtime;
            info.ctime = (int64_t)status.st_ctime;
            list.push_back(info);
        }
    }
#endif
    int64_t id = gNextList++;
    gInfos[id] = std::move(list);
    return id;
}

uint64_t ioInfoListCount(int64_t list) {
    auto it = gInfos.find(list);
    if (it == gInfos.end())
        return 0;
    return (uint64_t)it->second.size();
}

const char* ioInfoListName(int64_t list, int32_t i) {
    auto it = gInfos.find(list);
    if (it == gInfos.end() || i < 0 || i >= (int32_t)it->second.size())
        return intern("");
    return intern(it->second[(size_t)i].name);
}

uint64_t ioInfoListSize(int64_t list, int32_t i) {
    auto it = gInfos.find(list);
    if (it == gInfos.end() || i < 0 || i >= (int32_t)it->second.size())
        return 0;
    return it->second[(size_t)i].size;
}

int32_t ioInfoListIsFile(int64_t list, int32_t i) {
    auto it = gInfos.find(list);
    if (it == gInfos.end() || i < 0 || i >= (int32_t)it->second.size())
        return 0;
    return it->second[(size_t)i].isFile;
}

int32_t ioInfoListIsHidden(int64_t list, int32_t i) {
    auto it = gInfos.find(list);
    if (it == gInfos.end() || i < 0 || i >= (int32_t)it->second.size())
        return 0;
    return it->second[(size_t)i].isHidden;
}

int64_t ioInfoListAtime(int64_t list, int32_t i) {
    auto it = gInfos.find(list);
    if (it == gInfos.end() || i < 0 || i >= (int32_t)it->second.size())
        return 0;
    return it->second[(size_t)i].atime;
}
int64_t ioInfoListMtime(int64_t list, int32_t i) {
    auto it = gInfos.find(list);
    if (it == gInfos.end() || i < 0 || i >= (int32_t)it->second.size())
        return 0;
    return it->second[(size_t)i].mtime;
}
int64_t ioInfoListCtime(int64_t list, int32_t i) {
    auto it = gInfos.find(list);
    if (it == gInfos.end() || i < 0 || i >= (int32_t)it->second.size())
        return 0;
    return it->second[(size_t)i].ctime;
}

void ioInfoListClose(int64_t list) {
    gInfos.erase(list);
}

int64_t ioNameListOpen(const char* path) {
    std::vector<std::string> list;
    if (path == nullptr)
        return 0;
#ifdef _WIN32
    std::string search = std::string(path);
    if (!search.empty() && search.back() != '/' && search.back() != '\\')
        search += "/";
    search += "*";
    WIN32_FIND_DATAA f;
    HANDLE h = FindFirstFileA(search.c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) {
        FindGuard guard{h};
        do {
            if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                list.push_back(f.cFileName);
        } while (FindNextFileA(h, &f));
    }
#else
    DIR* dir = opendir(path);
    if (dir != nullptr) {
        DirGuard guard{dir};
        dirent* ptr = nullptr;
        while ((ptr = readdir(dir)) != nullptr)
            list.push_back(ptr->d_name);
    }
#endif
    return storeNames(std::move(list));
}

int64_t ioFolderListOpen(const char* path) {
    std::vector<std::string> list;
    if (path == nullptr)
        return 0;
#ifdef _WIN32
    std::string search = std::string(path);
    if (!search.empty() && search.back() != '/' && search.back() != '\\')
        search += "/";
    search += "*";
    WIN32_FIND_DATAA f;
    HANDLE h = FindFirstFileA(search.c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) {
        FindGuard guard{h};
        do {
            if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                const char* name = f.cFileName;
                if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
                    continue;
                list.push_back(name);
            }
        } while (FindNextFileA(h, &f));
    }
#else
    DIR* dir = opendir(path);
    if (dir != nullptr) {
        DirGuard guard{dir};
        dirent* ptr = nullptr;
        while ((ptr = readdir(dir)) != nullptr) {
            const char* name = ptr->d_name;
            if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
                continue;
            list.push_back(name);
        }
    }
#endif
    return storeNames(std::move(list));
}

uint64_t ioNameListCount(int64_t list) {
    auto it = gNames.find(list);
    if (it == gNames.end())
        return 0;
    return (uint64_t)it->second.size();
}

const char* ioNameListAt(int64_t list, int32_t i) {
    auto it = gNames.find(list);
    if (it == gNames.end() || i < 0 || i >= (int32_t)it->second.size())
        return intern("");
    return intern(it->second[(size_t)i]);
}

void ioNameListClose(int64_t list) {
    gNames.erase(list);
}

int64_t ioProcessPopen(const char* command, const char* mode) {
    if (command == nullptr || mode == nullptr)
        return 0;
#ifdef _WIN32
    FILE* f = _popen(command, mode);
#else
    FILE* f = popen(command, mode);
#endif
    return toHandle(f);
}

void ioProcessPclose(int64_t h) {
    FILE* f = asFile(h);
    if (f == nullptr)
        return;
#ifdef _WIN32
    _pclose(f);
#else
    pclose(f);
#endif
}

uint32_t ioProcessGetPID() {
#ifdef _WIN32
    return GetCurrentProcessId();
#else
    return (uint32_t)getpid();
#endif
}

const char* ioProcessExecutingPath() {
#ifdef _WIN32
    char buf[MAX_PATH];
    DWORD ret = GetModuleFileNameA(NULL, buf, MAX_PATH);
    if (ret == 0)
        return intern("");
    return intern(buf);
#else
    char buf[PATH_MAX];
    ssize_t ret = readlink("/proc/self/exe", buf, PATH_MAX - 1);
    if (ret <= 0 || ret > PATH_MAX - 1)
        return intern("");
    buf[ret] = '\0';
    return intern(buf);
#endif
}

const char* ioProcessWorkingPath() {
#ifdef _WIN32
    char buf[MAX_PATH] = { 0 };
    _getcwd(buf, MAX_PATH);
    return intern(buf);
#else
    char buf[1024] = { 0 };
    getcwd(buf, 1024);
    return intern(buf);
#endif
}

int32_t ioProcessRunCommand(const char* command) {
    if (command == nullptr || command[0] == '\0')
        return -1;
    int status = std::system(command);
#ifdef _WIN32
    return status;
#else
    if (status == -1)
        return -1;
    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    return -1;
#endif
}

int32_t ioProcessRunFile(const char* file, const char* cmdline) {
    if (file == nullptr || file[0] == '\0')
        return -1;
#ifdef _WIN32
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));
    std::string cmd = cmdline != nullptr ? cmdline : "";
    std::vector<char> buffer(cmd.size() + 1);
    memcpy(buffer.data(), cmd.c_str(), cmd.size() + 1);
    if (!CreateProcessA(file, buffer.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi))
        return -1;
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int32_t)code;
#else
    int status = std::system(cmdline != nullptr ? cmdline : "");
    if (status == -1)
        return -1;
    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    return -1;
#endif
}

void ioConsoleWrite(const char* str) {
    if (str == nullptr)
        str = "";
    fputs(str, stdout);
    fflush(stdout);
}

void ioConsoleWriteLine(const char* str) {
    if (str == nullptr)
        str = "";
    fputs(str, stdout);
    fputc('\n', stdout);
    fflush(stdout);
}

const char* ioConsoleReadLine() {
    std::string line;
    if (!std::getline(std::cin, line))
        return intern("");
    if (!line.empty() && line.back() == '\r')
        line.pop_back();
    return intern(line);
}

uint32_t ioConsoleReadKey() {
#ifdef _WIN32
    int c = _getch();
    if (c == EOF)
        return 0;
    unsigned int first = (unsigned int)(c & 0xFF);
    if (first == 0 || first == 0xE0) {
        int s = _getch();
        if (s == EOF)
            return 0;
        return 0xE000u | (uint32_t)(s & 0xFF);
    }
    return (uint32_t)first;
#else
    return posixReadKey();
#endif
}

}
