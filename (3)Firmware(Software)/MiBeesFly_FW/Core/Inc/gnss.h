/**
 * gnss.h - GNSS receiver on UART4 (u-blox M10 inside the Beitian module).
 *
 * Out of the box the module sends NMEA text sentences at 38400 baud, once per
 * second. This driver reads GGA (fix, satellites, altitude) and RMC (speed,
 * course, date) sentences. That is enough to test the receiver. For position
 * hold you will later switch the module to the binary UBX NAV-PVT message at
 * 5-10 Hz (see the guide, stage 2).
 */
#ifndef GNSS_H
#define GNSS_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool     valid;          /* true when the receiver reports a position fix */
    uint8_t  fix_quality;    /* GGA: 0 none, 1 GPS, 2 DGPS/SBAS, ... */
    uint8_t  satellites;     /* number of satellites used */
    float    hdop;           /* horizontal dilution of precision (lower = better, < 2 is good) */
    double   lat_deg;        /* + north, - south */
    double   lon_deg;        /* + east,  - west */
    float    alt_msl_m;      /* height above mean sea level */
    float    speed_mps;      /* ground speed */
    float    course_deg;     /* direction of travel, 0 = north */
    uint8_t  hour, min, sec; /* UTC */
    uint32_t last_fix_ms;    /* HAL_GetTick() when a valid fix last arrived */
    uint32_t sentences_ok;   /* checksum passed */
    uint32_t sentences_bad;  /* checksum failed (wrong baud rate shows up here) */
    uint32_t bytes;          /* total bytes received */
} gnss_data_t;

/* Start DMA reception on UART4. Returns false if the UART has no RX DMA. */
bool gnss_init(void);

/* Call every loop: reads new bytes and parses complete sentences. */
void gnss_update(void);

/* Latest data (pointer stays valid; contents change on each gnss_update). */
const gnss_data_t *gnss_get(void);

#endif /* GNSS_H */
