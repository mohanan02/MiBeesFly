/**
 * bringup.h - one test program per part, chosen with BRINGUP_TEST in app.h.
 *
 * Each test initialises only the part it tests and prints readings to the
 * console 10 times a second, so a failure points at exactly one thing.
 *
 * Only the code for the chosen test is compiled. So for each test you only
 * need ITS peripherals switched on in CubeMX, plus USART3 for the console:
 *
 *   Test                  CubeMX needs (besides USART3 PD8/PD9 115200)       Driver files used
 *   BRINGUP_I2C_SCAN      I2C1 (PB6 SCL, PB9 SDA), I2C2 (PF0 SDA, PF1 SCL)  none
 *   BRINGUP_IMU           SPI1 (PA5, PA6, PA7), PD14 output high             bmi323
 *   BRINGUP_ATTITUDE      same as BRINGUP_IMU                                bmi323, attitude
 *   BRINGUP_BARO          SPI2 (PB10, PC2, PB15), PF3 output high            bmp390
 *   BRINGUP_MAG           I2C2                                               mmc5983ma
 *   BRINGUP_GPS_COMPASS   I2C1                                               gps_compass
 *   BRINGUP_GNSS          UART4 (PC10, PC11) + DMA on RX, circular           gnss, uart_rx
 *   BRINGUP_FLOW          UART7 (PF7, PB3) + DMA on RX, circular             flow3901, uart_rx
 *   BRINGUP_RADIO         UART5 (PB13, PB12) + DMA on RX, circular           crsf, uart_rx
 *   BRINGUP_SD            SPI4 (PE2, PE5, PE6), PE4 output high              sd_spi
 *   BRINGUP_ALL           everything above                                   all of them
 *
 * Every test also uses board.h, console, timing, bringup and app.
 * Driver files for parts you are not testing can stay in the project: the
 * build leaves out code that nothing calls.
 */
#ifndef BRINGUP_H
#define BRINGUP_H

/* These are #defines (not an enum) so the preprocessor can pick the test. */
#define BRINGUP_I2C_SCAN      0    /* list every device on I2C1 and I2C2 */
#define BRINGUP_IMU           1    /* BMI323 accel, gyro, temperature */
#define BRINGUP_ATTITUDE      2    /* BMI323 + Mahony filter: roll, pitch, yaw at 1 kHz */
#define BRINGUP_BARO          3    /* BMP390 pressure, temperature, relative height */
#define BRINGUP_MAG           4    /* MMC5983MA on the carrier */
#define BRINGUP_GPS_COMPASS   5    /* compass inside the GNSS module */
#define BRINGUP_GNSS          6    /* GNSS position from NMEA */
#define BRINGUP_FLOW          7    /* 3901-L0X range and optical flow */
#define BRINGUP_RADIO         8    /* XR1 / CRSF channels and failsafe */
#define BRINGUP_SD            9    /* microSD card init and sector 0 read */
#define BRINGUP_ALL          10    /* everything at once, one status line */

void bringup_init(void);
void bringup_loop(void);

#endif /* BRINGUP_H */
