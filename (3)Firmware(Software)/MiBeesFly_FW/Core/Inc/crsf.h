/**
 * crsf.h - ExpressLRS / CRSF receiver (RadioMaster XR1) on UART5, 420000 baud.
 *
 * Channel map (your README): CH1 roll, CH2 pitch, CH3 throttle, CH4 yaw,
 * CH5 arm request. Values are returned as servo-style microseconds:
 * about 988 (stick/switch low) .. 1500 (centre) .. 2012 (high).
 */
#ifndef CRSF_H
#define CRSF_H

#include <stdbool.h>
#include <stdint.h>

#define CRSF_NUM_CHANNELS   16u
#define CRSF_FAILSAFE_MS    250u   /* no RC frame for this long = signal lost */

typedef struct {
    uint16_t ch_us[CRSF_NUM_CHANNELS]; /* channel values in microseconds */
    uint32_t last_rc_ms;               /* HAL_GetTick() of the last good RC frame */
    uint32_t rc_frames;                /* good RC-channel frames */
    uint32_t crc_errors;               /* frames thrown away because the CRC was wrong */
    uint32_t bytes;                    /* bytes received */
    /* Link statistics, sent by the receiver a few times per second */
    uint8_t  uplink_rssi_dbm;          /* shown as a positive number: 70 means -70 dBm */
    uint8_t  uplink_lq;                /* link quality 0-100 % */
    int8_t   uplink_snr;
    uint8_t  rf_mode;
} crsf_data_t;

/* Start DMA reception on UART5. */
bool crsf_init(void);

/* Call every loop (at least every 5 ms). */
void crsf_update(void);

const crsf_data_t *crsf_get(void);

/* Channel 1..16 in microseconds (returns 0 for a bad channel number). */
uint16_t crsf_channel_us(uint8_t ch);

/* True when no RC frame has arrived for CRSF_FAILSAFE_MS (transmitter off,
 * out of range, receiver unplugged). The flight code must disarm on this. */
bool crsf_failsafe(void);

#endif /* CRSF_H */
