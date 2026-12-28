#pragma once
#include <stdint.h>
#include "eokas.base.timer.h"

extern "C" {

int64_t unixNow();
const char* f64ToString(double v);
double stringToF64(const char* s);

const char* osGetSystemName();
const char* osGetSystemVersion();
const char* osGetDeviceName();
const char* osGetDeviceModel();
const char* osGetEndianness();
uint64_t osGetCpuCount();
const char* osGetCpuArch();
uint64_t osGetUptime();

void osQueryMemory();
uint64_t osMemoryTotal();
uint64_t osMemoryAvailable();
uint64_t osMemoryProcess();

const char* osGetEnv(const char* name);
int32_t osSetEnv(const char* name, const char* value);
int32_t osUnsetEnv(const char* name);

const char* osGetCurrentUser();
const char* osGetHomeDir();
const char* osGetTempDir();
int32_t osUserUid();
int32_t osUserGid();
const char* osUserShell();

int64_t osCpuListOpen();
uint64_t osCpuListCount(int64_t list);
const char* osCpuListModel(int64_t list, int32_t i);
uint32_t osCpuListSpeed(int64_t list, int32_t i);
uint64_t osCpuListUser(int64_t list, int32_t i);
uint64_t osCpuListNice(int64_t list, int32_t i);
uint64_t osCpuListSys(int64_t list, int32_t i);
uint64_t osCpuListIdle(int64_t list, int32_t i);
uint64_t osCpuListIrq(int64_t list, int32_t i);
void osCpuListClose(int64_t list);

int64_t osEnvListOpen();
uint64_t osEnvListCount(int64_t list);
const char* osEnvListKey(int64_t list, int32_t i);
const char* osEnvListValue(int64_t list, int32_t i);
void osEnvListClose(int64_t list);

int64_t osNicListOpen();
uint64_t osNicListCount(int64_t list);
const char* osNicListName(int64_t list, int32_t i);
const char* osNicListAddress(int64_t list, int32_t i);
const char* osNicListNetmask(int64_t list, int32_t i);
const char* osNicListFamily(int64_t list, int32_t i);
const char* osNicListMac(int64_t list, int32_t i);
int32_t osNicListInternal(int64_t list, int32_t i);
void osNicListClose(int64_t list);

struct TimerState* timerOpen(void);
void timerClose(struct TimerState* state);
void timerReset(struct TimerState* state);
int64_t timerElapse(struct TimerState* state, int32_t resetAfterRead);

}