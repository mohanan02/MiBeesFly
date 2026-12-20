/**
 * flow3901.c - MSP v2 parser for the 3901-L0X.
 *
 * MSP v2 frame:  '$' 'X' '<'  [flags] [function lo] [function hi] [size lo] [size hi]
 *                [payload ... size bytes] [CRC8]
 * CRC8 = DVB-S2 (polynomial 0xD5) over flags, function, size and payload.
 * Payload layouts from INAV src/main/msp/msp_protocol_v2_sensor_msg.h:
 *   rangefinder: uint8 quality, int32 distanceMm
 *   opflow:      uint8 quality, int32 motionX, int32 motionY   (little-endian)
 */
#include "flow3901.h"
#include "board.h"
#include "uart_rx.h"
#include <string.h>

#define MSP2_SENSOR_RANGEFINDER  0x1F01u
#define MSP2_SENSOR_OPTIC_FLOW   0x1F02u
#define PAYLOAD_MAX              32u
#define RX_BUF_SIZE              256u

typedef enum { ST_IDLE, ST_X, ST_DIR, ST_HEADER, ST_PAYLOAD, ST_CRC } state_t;

static uint8_t s_rx_buf[RX_BUF_SIZE] __attribute__((aligned(32)));
static uart_rx_t s_rx;
static flow3901_data_t s_data;

static state_t  s_state;
static uint8_t  s_header[5];
static uint8_t  s_header_pos;
static uint8_t  s_payload[PAYLOAD_MAX];
static uint16_t s_size;
static uint16_t s_payload_pos;
static uint8_t  s_crc;

static uint8_t crc8_dvb_s2(uint8_t crc, uint8_t a)
{
    crc ^= a;
    for (int i = 0; i < 8; i++) {
        crc = (crc & 0x80u) ? (uint8_t)((crc << 1) ^ 0xD5u) : (uint8_t)(crc << 1);
    }
    return crc;
}

static int32_t le_i32(const uint8_t *p)
{
    return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}

static void handle_message(uint16_t function)
{
    if (function == MSP2_SENSOR_RANGEFINDER && s_size >= 5u) {
        s_data.range_quality = s_payload[0];
        s_data.distance_mm   = le_i32(&s_payload[1]);
        s_data.last_range_ms = HAL_GetTick();
        s_data.range_msgs++;
    } else if (function == MSP2_SENSOR_OPTIC_FLOW && s_size >= 9u) {
        s_data.flow_quality = s_payload[0];
        s_data.motion_x     = le_i32(&s_payload[1]);
        s_data.motion_y     = le_i32(&s_payload[5]);
        s_data.last_flow_ms = HAL_GetTick();
        s_data.flow_msgs++;
    }
}

static void parse_byte(uint8_t b)
{
    switch (s_state) {
    case ST_IDLE:
        if (b == '$') s_state = ST_X;
        break;
    case ST_X:
        s_state = (b == 'X') ? ST_DIR : ST_IDLE;
        break;
    case ST_DIR:
        if (b == '<' || b == '>') {
            s_state = ST_HEADER;
            s_header_pos = 0;
            s_crc = 0;
        } else {
            s_state = ST_IDLE;
        }
        break;
    case ST_HEADER:
        s_header[s_header_pos++] = b;
        s_crc = crc8_dvb_s2(s_crc, b);
        if (s_header_pos == sizeof s_header) {
            s_size = (uint16_t)(s_header[3] | (s_header[4] << 8));
            s_payload_pos = 0;
            if (s_size > PAYLOAD_MAX) {
                s_state = ST_IDLE;           /* not a message we expect */
            } else {
                s_state = (s_size == 0u) ? ST_CRC : ST_PAYLOAD;
            }
        }
        break;
    case ST_PAYLOAD:
        s_payload[s_payload_pos++] = b;
        s_crc = crc8_dvb_s2(s_crc, b);
        if (s_payload_pos == s_size) {
            s_state = ST_CRC;
        }
        break;
    case ST_CRC:
        if (b == s_crc) {
            handle_message((uint16_t)(s_header[1] | (s_header[2] << 8)));
        } else {
            s_data.crc_errors++;
        }
        s_state = ST_IDLE;
        break;
    }
}

bool flow3901_init(void)
{
    memset(&s_data, 0, sizeof s_data);
    s_data.distance_mm = -1;
    s_state = ST_IDLE;
    return uart_rx_start(&s_rx, BOARD_FLOW_UART, s_rx_buf, RX_BUF_SIZE);
}

void flow3901_update(void)
{
    uint8_t chunk[64];
    uint16_t n;
    while ((n = uart_rx_read(&s_rx, chunk, sizeof chunk)) > 0u) {
        s_data.bytes += n;
        for (uint16_t i = 0; i < n; i++) {
            parse_byte(chunk[i]);
        }
    }
}

const flow3901_data_t *flow3901_get(void)
{
    return &s_data;
}
