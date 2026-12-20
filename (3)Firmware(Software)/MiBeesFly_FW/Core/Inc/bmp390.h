/**
 * bmp390.h - Bosch BMP390 barometer on SPI2.
 *
 * Gives air pressure (Pa) and temperature (deg C). Height changes come from
 * pressure changes: about 12 Pa per metre near sea level.
 */
#ifndef BMP390_H
#define BMP390_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float pressure_pa;   /* about 101325 Pa at sea level */
    float temp_c;
} bmp390_sample_t;

/* Reset, check chip ID (0x60), read the factory calibration and start
 * continuous measurement at 50 Hz (pressure x8 oversampling, IIR filter 3). */
bool bmp390_init(void);

/* Read and compensate the newest measurement. */
bool bmp390_read(bmp390_sample_t *out);

/* Height in metres of pressure p above the place where pressure was p0
 * (international barometric formula). */
float bmp390_altitude_m(float p_pa, float p0_pa);

uint8_t bmp390_last_chip_id(void);

#endif /* BMP390_H */
