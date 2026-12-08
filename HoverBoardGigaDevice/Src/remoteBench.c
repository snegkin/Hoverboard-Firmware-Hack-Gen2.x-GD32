// Bench remote: the motor is driven by a debugger over SWD, nothing else is needed (no UART, no handles).
// Used to find the hall order of a board/motor and to check a new layout with short pulses.
//
// The debugger writes:  bench_speed (pwm, clamped to +-BENCH_SPEED_MAX), hall_perm (Src/bldc.c),
//                       bench_seq - a heartbeat it changes at least every BENCH_TIMEOUT_MS.
// Without a heartbeat change the speed goes to 0 and the bridge is disabled (bRemoteTimeout), so a crashed
// script or an unplugged adapter stops the motor. It reads back: hall, iOdom, currentDC, batteryVoltage.

#include "../Inc/defines.h"
#include "../Inc/it.h"
#include "../Inc/bldc.h"

#ifdef REMOTE_BENCH

extern int32_t steer;
extern int32_t speed;
extern uint32_t msTicks;
extern uint8_t bRemoteTimeout;

volatile uint8_t bench_seq = 0;
volatile int16_t bench_speed = 0;
volatile uint8_t bench_alive = 0;		// for the debugger: 1 while the heartbeat is fresh

static uint8_t iSeqLast = 0;
static uint32_t iTimeSeq = 0;

void RemoteUpdate(void)
{
	if (bench_seq != iSeqLast)
	{
		iSeqLast = bench_seq;
		iTimeSeq = msTicks;
	}
	bench_alive = (iTimeSeq != 0) && (msTicks - iTimeSeq < BENCH_TIMEOUT_MS);
	steer = 0;
	if (bench_alive)
	{
		speed = CLAMP(bench_speed, -BENCH_SPEED_MAX, BENCH_SPEED_MAX);
		bRemoteTimeout = 0;
		ResetTimeout();
	}
	else
	{
		speed = 0;
		bench_speed = 0;
		bRemoteTimeout = 1;
	}
}

void RemoteCallback(void) {}

#endif
