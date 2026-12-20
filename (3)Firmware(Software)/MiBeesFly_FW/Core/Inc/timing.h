/**
 * timing.h - microsecond clock and short delays.
 *
 * HAL_GetTick() only counts milliseconds. A flight controller needs to know
 * how long each loop took in microseconds (dt), so we use the Cortex-M7
 * cycle counter (DWT->CYCCNT), which counts every CPU clock cycle.
 */
#ifndef TIMING_H
#define TIMING_H

#include <stdint.h>

/* Start the cycle counter. Call once, after SystemClock_Config(). */
void timing_init(void);

/* Microseconds since timing_init(). Wraps after about 71 minutes; always
 * subtract two readings as uint32_t ("now - then") and the wrap is harmless. */
uint32_t timing_micros(void);

/* Busy-wait for 'us' microseconds (use for short waits only). */
void timing_delay_us(uint32_t us);

#endif /* TIMING_H */
