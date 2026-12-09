#ifndef PILOT_CART_H
#define PILOT_CART_H

// PILOT_CART: cart logic for the master with REMOTE_ADC, see Src/PilotCart.c
// PA2 = brake handle, PA3 = throttle handle (calibrate: neutral, brake max, -, throttle max, -)

#include <stdint.h>

#ifndef CART_FORWARD
	#define CART_FORWARD      -1      // -1 or 1: pwm sign of "forward" (as SPEED_COEFFICIENT)
#endif
#ifndef CART_REVERSE_MAX
	#define CART_REVERSE_MAX  1000    // limit of the command when driving backwards, 0..1000
#endif
#ifndef CART_RAMP_MS
	#define CART_RAMP_MS      300     // ms from 0 to full command (rate limiter)
#endif
#ifndef CART_IDLE_OFF_MS
	#define CART_IDLE_OFF_MS  10000   // ms parked before the bridges are switched off, 0 = never
#endif
#define CART_DEADBAND       50        // 0..1000: handle travel ignored at the start
#define CART_MIN_RANGE      200       // adc counts: a calibration with less travel is treated as "no handle"
#define CART_TAP_HI         600       // double tap: press above
#define CART_TAP_LO         200       // double tap: release below
#define CART_TAP_TIMEOUT    2000      // ms for both taps
// motion fade for the brake / tap detection, revs32 units (rev/s << 12): FOC uses 10..60 rpm
#define CART_BLEND_LO       683       // 10 rpm
#define CART_BLEND_HI       4096      // 60 rpm

void 	Pilot(int16_t* pPwmMaster, int16_t* pPwmSlave);

#endif // PILOT_CART_H
