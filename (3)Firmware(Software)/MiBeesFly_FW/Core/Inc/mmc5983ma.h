/**
 * mmc5983ma.h - MEMSIC MMC5983MA magnetometer (compass) on I2C2, address 0x30.
 *
 * Output in gauss, body frame (BOARD_MAG_TO_BODY in board.h).
 * Earth's field is 0.25 to 0.65 gauss depending on where you are.
 */
#ifndef MMC5983MA_H
#define MMC5983MA_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float x, y, z;          /* gauss, body frame */
    uint32_t raw[3];        /* 18-bit raw counts, sensor frame (131072 = zero field) */
} mmc5983ma_sample_t;

/* Check product ID (0x30), reset, and start continuous measurement at 50 Hz
 * with automatic SET/RESET (removes the sensor's own offset drift). */
bool mmc5983ma_init(void);

/* Returns true and fills 'out' when a new measurement is available. */
bool mmc5983ma_read(mmc5983ma_sample_t *out);

uint8_t mmc5983ma_last_product_id(void);

#endif /* MMC5983MA_H */
