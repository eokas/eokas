#pragma once
#include <stdint.h>

extern "C" {

int64_t ioFileOpen(const char* path, const char* mode);
void ioFileClose(int64_t h);
int32_t ioFileEos(int64_t h);
uint64_t ioFilePos(int64_t h);
uint64_t ioFileSize(int64_t h);
uint64_t ioFileReadToBuf(int64_t h, uint64_t size);
uint8_t ioFileBufAt(int32_t i);
void ioFileBufSet(int32_t i, uint8_t b);
uint64_t ioFileWriteBuf(int64_t h, uint64_t count);
int32_t ioFileSeek(int64_t h, int64_t offset, int32_t origin);
void ioFileFlush(int64_t h);

int32_t ioFileExists(const char* path);
int32_t ioFileIsFile(const char* path);
int32_t ioFileIsFolder(const char* path);
int32_t ioFileMkdir(const char* path);
const char* ioFileAbsolutePath(const char* path);

int64_t ioInfoListOpen(const char* path);
uint64_t ioInfoListCount(int64_t list);
const char* ioInfoListName(int64_t list, int32_t i);
uint64_t ioInfoListSize(int64_t list, int32_t i);
int32_t ioInfoListIsFile(int64_t list, int32_t i);
int32_t ioInfoListIsHidden(int64_t list, int32_t i);
int64_t ioInfoListAtime(int64_t list, int32_t i);
int64_t ioInfoListMtime(int64_t list, int32_t i);
int64_t ioInfoListCtime(int64_t list, int32_t i);
void ioInfoListClose(int64_t list);

int64_t ioNameListOpen(const char* path);
int64_t ioFolderListOpen(const char* path);
uint64_t ioNameListCount(int64_t list);
const char* ioNameListAt(int64_t list, int32_t i);
void ioNameListClose(int64_t list);

int64_t ioProcessPopen(const char* command, const char* mode);
void ioProcessPclose(int64_t h);
uint32_t ioProcessGetPID();
const char* ioProcessExecutingPath();
const char* ioProcessWorkingPath();
int32_t ioProcessRunCommand(const char* command);
int32_t ioProcessRunFile(const char* file, const char* cmdline);

void ioConsoleWrite(const char* str);
void ioConsoleWriteLine(const char* str);
const char* ioConsoleReadLine();
uint32_t ioConsoleReadKey();

}
