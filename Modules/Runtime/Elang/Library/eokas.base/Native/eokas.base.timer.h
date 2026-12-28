#pragma once
#include <stdint.h>

struct TimerState;

#ifdef __cplusplus
extern "C" {
#endif

struct TimerState* timerOpen(void);
void timerClose(struct TimerState* state);
void timerReset(struct TimerState* state);
int64_t timerElapse(struct TimerState* state, int32_t resetAfterRead);

#ifdef __cplusplus
}
#endif