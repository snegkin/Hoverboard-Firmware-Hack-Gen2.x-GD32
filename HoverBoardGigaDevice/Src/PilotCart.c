// PilotCart.c - cart (go-kart) logic for the master with REMOTE_ADC:
// brake handle + throttle handle, reverse by a double brake tap at standstill, braking on release.
// Modelled on VARIANT_HOVERCAR of hoverboard-firmware-hack-FOC.
//
//   PA2 (adc_buffer.speed) = brake,  calibrated as "speed": neutral = released, max = fully pressed
//   PA3 (adc_buffer.steer) = throttle, calibrated as "steer": neutral = released, max = fully pressed
//
// Releasing the throttle gives pwm 0 = the motor phases are shorted = it slows down by itself.
// The brake handle drives against the motion, fading out near standstill so it never reverses the cart.
// Parked (no command, no motion) for CART_IDLE_OFF_MS: the bridges of both boards are switched off
// (idle current ~70 mA per board -> ~0, the wheels roll freely); any handle or motion switches them on again.

#include "../Inc/defines.h"
#ifdef PILOT_CART

#include "../Inc/it.h"

extern int32_t speed;           // written here: signed command, + forward / - backward (BEEP_BACKWARDS, ShutOff ramp)
extern int32_t steer;
extern int32_t speedShutoff;    // ShutOff() ramps speed down to 0 before powering off
extern int32_t revs32;          // revs/s << REVS32_SHIFT of the master motor; positive pwm makes it negative
extern adc_buf_t adc_buffer;
extern ConfigData oConfig;
extern int16_t iConfigMode;     // handle calibration running: no drive
extern uint8_t bPilotTimeout;   // 1 = bridges off (main.c: enable = RESET, the slave gets STATE_Disable)

int16_t cartBrake = 0;          // 0..1000, for the debugger
int16_t cartThrottle = 0;       // 0..1000
uint8_t cartReverse = 0;        // 1 = reverse selected by a double brake tap
int32_t cartCmd = 0;            // command before the rate limiter, + forward
uint32_t cartIdleMs = 0;        // time parked

// 0..1000 from a calibrated channel; 0 if the calibration is missing (max too close to neutral)
static int16_t HandleValue(uint16_t adc, uint16_t neutral, uint16_t max)
{
	int32_t range = (int32_t)max - neutral;
	if (ABS(range) < CART_MIN_RANGE)	return 0;
	int32_t v = ((int32_t)adc - neutral) * 1000 / range;
	v = (v - CART_DEADBAND) * 1000 / (1000 - CART_DEADBAND);
	return CLAMP(v, 0, 1000);
}

// double tap of the brake (press > HI, release < LO, twice within CART_TAP_TIMEOUT ms) toggles reverse
static void TapDetect(int16_t brake)
{
	static uint8_t pressed = 0, taps = 0;
	static uint32_t tFirst = 0;
	uint32_t now = millis();

	if (taps && now - tFirst > CART_TAP_TIMEOUT)	taps = 0;
	if (!pressed && brake > CART_TAP_HI)
	{
		pressed = 1;
		if (!taps)	tFirst = now;
		if (++taps >= 2)
		{
			cartReverse = !cartReverse;
			taps = 0;
		}
	}
	else if (pressed && brake < CART_TAP_LO)	pressed = 0;
}

void Pilot(int16_t* pPwmMaster, int16_t* pPwmSlave)
{
	static int32_t out = 0;     // rate limited command, + forward

	int32_t step = 1000 * DELAY_IN_MAIN_LOOP / CART_RAMP_MS;	// rate limiter: full scale in CART_RAMP_MS

	if (speedShutoff)           // powering off: ramp down to 0
	{
		out += CLAMP(-out, -step, step);
		speed = out;
	}
	else if (iConfigMode)       // calibrating the handles: never drive
	{
		out = speed = 0;
		cartReverse = 0;
	}
	else
	{
		cartBrake = HandleValue(adc_buffer.speed, oConfig.iSpeedNeutral, oConfig.iSpeedMax);
		cartThrottle = HandleValue(adc_buffer.steer, oConfig.iSteerNeutral, oConfig.iSteerMax);

		// motion in the cart frame (+ forward), from the master wheel
		int32_t v = -revs32 * CART_FORWARD;
		int32_t vAbs = ABS(v);
		// 0 at standstill .. 1000 when moving (FOC: speedBlend over 10..60 rpm)
		int32_t blend = CLAMP((vAbs - CART_BLEND_LO) * 1000 / (CART_BLEND_HI - CART_BLEND_LO), 0, 1000);

		if (vAbs < CART_BLEND_HI)	TapDetect(cartBrake);

		int32_t thr = cartThrottle;
		if (cartBrake > 30)	thr = thr * blend / 1000;              // no driving against the own brake
		int32_t brk = cartBrake * blend / 1000;
		brk = v > 0 ? -brk : brk;                                  // against the motion

		cartCmd = brk + (cartReverse ? -thr : thr);
		if (cartReverse)	cartCmd = MAX(cartCmd, -CART_REVERSE_MAX);

		out += CLAMP(cartCmd - out, -step, step);

		#if CART_IDLE_OFF_MS > 0
			if (out == 0 && cartBrake == 0 && cartThrottle == 0 && vAbs < CART_BLEND_LO)
			{
				if (cartIdleMs < CART_IDLE_OFF_MS)	cartIdleMs += DELAY_IN_MAIN_LOOP;
			}
			else	cartIdleMs = 0;
			bPilotTimeout = cartIdleMs >= CART_IDLE_OFF_MS;
		#endif
		// BEEP_BACKWARDS beeps for speed < -50: beep all the time reverse is selected (as FOC)
		speed = cartReverse ? MIN(out, -51) : out;
	}
	steer = 0;

	int16_t pwm = CLAMP(out * CART_FORWARD, -1000, 1000);
	*pPwmMaster = pwm;
	*pPwmSlave = pwm;           // main.c sends -pwmSlave: the slave wheel is mounted mirrored
}

#endif // PILOT_CART
