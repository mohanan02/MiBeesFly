/**
 * flow3901.h - MatekSys 3901-L0X optical flow + laser range sensor on UART7.
 *
 * The module sends MSP v2 messages at 115200 baud by itself (no requests needed):
 *   0x1F01 rangefinder: quality, distance in mm (negative = out of range)
 *   0x1F02 optical flow: quality, motion X, motion Y
 * Range works from about 8 cm to 200 cm. Flow needs light (> 60 lux) and a
 * textured floor.
 */
#ifndef FLOW3901_H
#define FLOW3901_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t  distance_mm;      /* < 0 means out of range */
    uint8_t  range_quality;    /* 0-255 */
    int32_t  motion_x;         /* raw flow counts since the last message */
    int32_t  motion_y;
    uint8_t  flow_quality;     /* 0-255 */
    uint32_t last_range_ms;
    uint32_t last_flow_ms;
    uint32_t range_msgs;
    uint32_t flow_msgs;
    uint32_t crc_errors;
    uint32_t bytes;
} flow3901_data_t;

bool flow3901_init(void);
void flow3901_update(void);           /* call every loop */
const flow3901_data_t *flow3901_get(void);

#endif /* FLOW3901_H */
