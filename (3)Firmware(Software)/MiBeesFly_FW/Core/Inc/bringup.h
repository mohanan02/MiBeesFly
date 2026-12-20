/**
 * bringup.h - one test program per part, chosen with BRINGUP_TEST in app.h.
 *
 * Each test initialises only the part it tests and prints readings to the
 * console 10 times a second, so a failure points at exactly one thing.
 */
#ifndef BRINGUP_H
#define BRINGUP_H

typedef enum {
    BRINGUP_I2C_SCAN = 0,   /* list every device on I2C1 and I2C2 */
    BRINGUP_IMU,            /* BMI323 accel, gyro, temperature */
    BRINGUP_ATTITUDE,       /* BMI323 + Mahony filter: roll, pitch, yaw at 1 kHz */
    BRINGUP_BARO,           /* BMP390 pressure, temperature, relative height */
    BRINGUP_MAG,            /* MMC5983MA on the carrier */
    BRINGUP_GPS_COMPASS,    /* compass inside the GNSS module */
    BRINGUP_GNSS,           /* GNSS position from NMEA */
    BRINGUP_FLOW,           /* 3901-L0X range and optical flow */
    BRINGUP_RADIO,          /* XR1 / CRSF channels and failsafe */
    BRINGUP_SD,             /* microSD card init and sector 0 read */
    BRINGUP_ALL             /* everything at once, one status line */
} bringup_test_t;

void bringup_init(bringup_test_t test);
void bringup_loop(void);

#endif /* BRINGUP_H */
