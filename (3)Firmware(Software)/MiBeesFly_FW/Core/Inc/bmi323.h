/**
 * bmi323.h - Bosch BMI323 accelerometer + gyroscope on SPI1.
 *
 * Output is already in the drone's BODY frame (see BOARD_IMU_TO_BODY in
 * board.h): X forward (nose), Y right, Z down. With the board flat and still
 * you should read about az = -9.81 m/s^2 and all gyro rates near 0.
 */
#ifndef BMI323_H
#define BMI323_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float ax, ay, az;     /* specific force, m/s^2, body frame */
    float gx, gy, gz;     /* angular rate, rad/s, body frame */
    float temp_c;         /* chip temperature, deg C (about +/-3 deg accurate) */
    int16_t raw_acc[3];   /* raw counts, SENSOR frame, for debugging */
    int16_t raw_gyr[3];
} bmi323_sample_t;

/* Reset the chip, check its ID and start it at 1600 Hz gyro / 800 Hz accel,
 * +/-2000 deg/s and +/-16 g. Returns false if the chip does not answer. */
bool bmi323_init(void);

/* Read the newest sample. Returns false on an SPI error or if the chip has not
 * produced its first sample yet. */
bool bmi323_read(bmi323_sample_t *out);

/* Value of the CHIP_ID register from the last init (0x43 when the BMI323 is
 * there; 0x00 or 0xFF usually means wiring, CS or SPI settings are wrong). */
uint8_t bmi323_last_chip_id(void);

/* ERR_REG value (bit0 fatal, bit5 accel config error, bit6 gyro config error). */
uint16_t bmi323_error_reg(void);

#endif /* BMI323_H */
