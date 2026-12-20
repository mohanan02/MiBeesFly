/**
 * motors.h - four ESC outputs (standard PWM, 400 Hz).
 *
 * Timer setup (CubeMX), same as your working motor test:
 *   timer clock 96 MHz, Prescaler 95 -> 1 MHz tick (1 count = 1 us),
 *   Counter Period 2499 -> 2500 us period = 400 Hz.
 * Because 1 count = 1 us, the compare value IS the pulse width in microseconds.
 *
 * Motor numbering follows the ESC1..ESC4 headers on the carrier. Before the
 * first flight you must check which header drives which arm and in which
 * direction each motor spins (guide, stage 2).
 */
#ifndef MOTORS_H
#define MOTORS_H

#include <stdint.h>

#define MOTOR_COUNT     4u
#define MOTOR_US_STOP   1000u   /* ESC sees "zero throttle" */
#define MOTOR_US_MAX    2000u

/* Start PWM on all four channels at MOTOR_US_STOP. */
void motors_init(void);

/* Set one motor (0..3) in microseconds; the value is clamped to 1000..2000. */
void motors_write_us(uint8_t motor, uint16_t us);

/* Set all motors to MOTOR_US_STOP. Call this whenever the drone is disarmed. */
void motors_stop_all(void);

#endif /* MOTORS_H */
