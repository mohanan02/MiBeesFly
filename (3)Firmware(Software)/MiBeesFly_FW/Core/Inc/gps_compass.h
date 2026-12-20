/**
 * gps_compass.h - the compass chip inside the GNSS module, on I2C1.
 *
 * Which chip is in there? Your README says IST8310; the datasheet in the repo
 * (BE-880Q) says QMC5883L. This driver tries both:
 *   IST8310  at 0x0E (or 0x0C), WHO_AM_I register 0x00 = 0x10
 *   QMC5883L at 0x0D,           chip ID register 0x0D = 0xFF
 * Run the I2C scan test first: the address that answers tells you which one.
 */
#ifndef GPS_COMPASS_H
#define GPS_COMPASS_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    GPS_COMPASS_NONE = 0,
    GPS_COMPASS_IST8310,
    GPS_COMPASS_QMC5883L
} gps_compass_type_t;

typedef struct {
    float x, y, z;     /* gauss, body frame (BOARD_GPS_MAG_TO_BODY in board.h) */
} gps_compass_sample_t;

/* Find and start the chip. Returns the type found (GPS_COMPASS_NONE if none). */
gps_compass_type_t gps_compass_init(void);

/* Returns true and fills 'out' when a new measurement is available. */
bool gps_compass_read(gps_compass_sample_t *out);

const char *gps_compass_name(void);
uint8_t gps_compass_address(void);   /* 7-bit address in use */

#endif /* GPS_COMPASS_H */
