#include "eokas.base.timer.h"
#include <new>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
struct TimerState {
    double lastCount;
};
static void reset(TimerState* s)
{
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    s->lastCount = (double)c.QuadPart;
}
static int64_t elapse(TimerState* s, bool isReset)
{
    LARGE_INTEGER count, freq;
    QueryPerformanceCounter(&count);
    double cur = (double)count.QuadPart, last = s->lastCount;
    if (isReset)
        s->lastCount = cur;
    QueryPerformanceFrequency(&freq);
    return (int64_t)((cur - last) / (double)freq.QuadPart * 1000000.0);
}
#elif defined(__APPLE__)
#include <mach/mach_time.h>
struct TimerState {
    uint64_t last;
};
static void reset(TimerState* s)
{
    s->last = mach_absolute_time();
}
static int64_t elapse(TimerState* s, bool isReset)
{
    uint64_t now = mach_absolute_time(), last = s->last;
    if (isReset)
        s->last = now;
    mach_timebase_info_data_t info;
    mach_timebase_info(&info);
    double factor = (double)info.numer / (double)info.denom * 1e-9;
    return (int64_t)((now - last) * factor * 1000000.0);
}
#else
#include <time.h>
struct TimerState {
    int64_t lastNs;
};
static void reset(TimerState* s)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    s->lastNs = (int64_t)ts.tv_sec * 1000000000LL + (int64_t)ts.tv_nsec;
}
static int64_t elapse(TimerState* s, bool isReset)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    int64_t now = (int64_t)ts.tv_sec * 1000000000LL + (int64_t)ts.tv_nsec, last = s->lastNs;
    if (isReset)
        s->lastNs = now;
    return (now - last) / 1000;
}
#endif

extern "C" {

struct TimerState* timerOpen(void)
{
    TimerState* s = new (std::nothrow) TimerState();
    if (s != nullptr)
        reset(s);
    return s;
}
void timerClose(struct TimerState* s)
{
    delete s;
}
void timerReset(struct TimerState* s)
{
    if (s != nullptr)
        reset(s);
}
int64_t timerElapse(struct TimerState* s, int32_t resetAfterRead)
{
    return s == nullptr ? 0 : elapse(s, resetAfterRead != 0);
}

}