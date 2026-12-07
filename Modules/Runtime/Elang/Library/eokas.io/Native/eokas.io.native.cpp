#include "eokas.io.native.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <map>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <direct.h>
#include <io.h>
#else
#include <dirent.h>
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
    void fileTimeToUnix(FILETIME* ft, int64_t* out) {
        ULARGE_INTEGER uln;
        uln.LowPart = ft->dwLowDateTime;
        uln.HighPart = ft->dwHighDateTime;
        *out = (int64_t)((uln.QuadPart - 116444736000000000ULL) / 10000000ULL);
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

int64_t ioFilePos(int64_t h) {
    FILE* f = asFile(h);
    if (f == nullptr)
        return 0;
    return (int64_t)ftell(f);
}

int64_t ioFileSize(int64_t h) {
    FILE* f = asFile(h);
    if (f == nullptr)
        return 0;
    long pos = ftell(f);
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, pos, SEEK_SET);
    return (int64_t)len;
}

int32_t ioFileReadToBuf(int64_t h, int32_t size) {
    FILE* f = asFile(h);
    if (f == nullptr || size <= 0) {
        gBuf.clear();
        return 0;
    }
    gBuf.resize((size_t)size);
    size_t n = fread(gBuf.data(), 1, (size_t)size, f);
    gBuf.resize(n);
    return (int32_t)n;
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

int32_t ioFileWriteBuf(int64_t h, int32_t count) {
    FILE* f = asFile(h);
    if (f == nullptr || count <= 0)
        return 0;
    size_t n = (size_t)count;
    if (n > gBuf.size())
        n = gBuf.size();
    return (int32_t)fwrite(gBuf.data(), 1, n, f);
}

int32_t ioFileSeek(int64_t h, int32_t offset, int32_t origin) {
    FILE* f = asFile(h);
    if (f == nullptr)
        return 0;
    int whence = SEEK_CUR;
    if (origin == 0) whence = SEEK_SET;
    else if (origin == 2) whence = SEEK_END;
    return fseek(f, offset, whence) == 0 ? 1 : 0;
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
        FindClose(h);
    }
#else
    DIR* dir = opendir(path);
    if (dir != nullptr) {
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
        closedir(dir);
    }
#endif
    int64_t id = gNextList++;
    gInfos[id] = std::move(list);
    return id;
}

int32_t ioInfoListCount(int64_t list) {
    auto it = gInfos.find(list);
    if (it == gInfos.end())
        return 0;
    return (int32_t)it->second.size();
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
        do {
            if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                list.push_back(f.cFileName);
        } while (FindNextFileA(h, &f));
        FindClose(h);
    }
#else
    DIR* dir = opendir(path);
    if (dir != nullptr) {
        dirent* ptr = nullptr;
        while ((ptr = readdir(dir)) != nullptr)
            list.push_back(ptr->d_name);
        closedir(dir);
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
        do {
            if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                const char* name = f.cFileName;
                if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
                    continue;
                list.push_back(name);
            }
        } while (FindNextFileA(h, &f));
        FindClose(h);
    }
#else
    DIR* dir = opendir(path);
    if (dir != nullptr) {
        dirent* ptr = nullptr;
        while ((ptr = readdir(dir)) != nullptr) {
            const char* name = ptr->d_name;
            if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
                continue;
            list.push_back(name);
        }
        closedir(dir);
    }
#endif
    return storeNames(std::move(list));
}

int32_t ioNameListCount(int64_t list) {
    auto it = gNames.find(list);
    if (it == gNames.end())
        return 0;
    return (int32_t)it->second.size();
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

}
