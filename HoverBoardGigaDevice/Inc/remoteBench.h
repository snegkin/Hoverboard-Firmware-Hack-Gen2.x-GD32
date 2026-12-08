#ifndef REMOTE_BENCH_H
#define REMOTE_BENCH_H

// Bench remote: a debugger (SWD) drives the motor through RAM variables, see Src/remoteBench.c.
#ifndef BENCH_SPEED_MAX
	#define BENCH_SPEED_MAX		150		// |pwm| limit, of 1000
#endif
#ifndef BENCH_TIMEOUT_MS
	#define BENCH_TIMEOUT_MS	300		// no heartbeat for this long -> speed 0, bridge off
#endif

#endif // REMOTE_BENCH_H
