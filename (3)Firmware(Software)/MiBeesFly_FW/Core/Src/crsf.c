/**
 * crsf.c - CRSF frame parser.
 *
 * Every CRSF frame is:  [sync 0xC8] [length] [type] [payload ...] [CRC8]
 *   length = number of bytes after the length byte (type + payload + CRC)
 *   CRC8   = DVB-S2 polynomial 0xD5 over type + payload
 * Type 0x16 = RC channels: 22 bytes holding 16 channels x 11 bits, LSB first.
 *   Raw 172 = 988 us, 992 = 1500 us, 1811 = 2012 us.
 * Type 0x14 = link statistics.
 * Reference: Betaflight src/main/rx/crsf.c and crsf_protocol.h.
 */
#include "crsf.h"
#include "board.h"
#include "uart_rx.h"
#include <string.h>

#define SYNC_BYTE              0xC8u
#define TYPE_LINK_STATISTICS   0x14u
#define TYPE_RC_CHANNELS       0x16u
#define FRAME_MAX              64u
#define RX_BUF_SIZE            512u

static uint8_t s_rx_buf[RX_BUF_SIZE] __attribute__((aligned(32)));
static uart_rx_t s_rx;
static crsf_data_t s_data;

static uint8_t s_frame[FRAME_MAX];
static uint8_t s_pos;          /* bytes of the current frame collected so far */

static uint8_t crc8_dvb_s2(uint8_t crc, uint8_t a)
{
    crc ^= a;
    for (int i = 0; i < 8; i++) {
        crc = (crc & 0x80u) ? (uint8_t)((crc << 1) ^ 0xD5u) : (uint8_t)(crc << 1);
    }
    return crc;
}

static void unpack_channels(const uint8_t *p)
{
    uint32_t bits = 0;
    uint32_t bits_available = 0;
    for (uint8_t ch = 0; ch < CRSF_NUM_CHANNELS; ch++) {
        while (bits_available < 11u) {
            bits |= (uint32_t)(*p++) << bits_available;
            bits_available += 8u;
        }
        uint32_t raw = bits & 0x7FFu;
        bits >>= 11;
        bits_available -= 11u;
        s_data.ch_us[ch] = (uint16_t)((raw * 1024u) / 1639u + 881u);
    }
}

static void handle_frame(void)
{
    uint8_t len  = s_frame[1];
    uint8_t type = s_frame[2];

    uint8_t crc = 0;
    for (uint8_t i = 2; i < (uint8_t)(len + 1u); i++) {   /* type .. last payload byte */
        crc = crc8_dvb_s2(crc, s_frame[i]);
    }
    if (crc != s_frame[len + 1u]) {
        s_data.crc_errors++;
        return;
    }

    if (type == TYPE_RC_CHANNELS && len >= 24u) {
        unpack_channels(&s_frame[3]);
        s_data.last_rc_ms = HAL_GetTick();
        s_data.rc_frames++;
    } else if (type == TYPE_LINK_STATISTICS && len >= 12u) {
        s_data.uplink_rssi_dbm = s_frame[3];
        s_data.uplink_lq       = s_frame[5];
        s_data.uplink_snr      = (int8_t)s_frame[6];
        s_data.rf_mode         = s_frame[8];
    }
}

static void parse_byte(uint8_t b)
{
    if (s_pos == 0u) {
        if (b == SYNC_BYTE) {
            s_frame[s_pos++] = b;
        }
        return;
    }
    if (s_pos == 1u) {
        if (b < 2u || b > FRAME_MAX - 2u) {   /* impossible length: start over */
            s_pos = 0;
            return;
        }
    }
    s_frame[s_pos++] = b;
    if (s_pos >= 2u && s_pos == (uint8_t)(s_frame[1] + 2u)) {
        handle_frame();
        s_pos = 0;
    }
}

bool crsf_init(void)
{
    memset(&s_data, 0, sizeof s_data);
    for (uint8_t i = 0; i < CRSF_NUM_CHANNELS; i++) {
        s_data.ch_us[i] = 1500u;
    }
    s_data.ch_us[2] = 988u;   /* throttle low until real data arrives */
    s_pos = 0;
    return uart_rx_start(&s_rx, BOARD_RC_UART, s_rx_buf, RX_BUF_SIZE);
}

void crsf_update(void)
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

const crsf_data_t *crsf_get(void)
{
    return &s_data;
}

uint16_t crsf_channel_us(uint8_t ch)
{
    if (ch < 1u || ch > CRSF_NUM_CHANNELS) {
        return 0u;
    }
    return s_data.ch_us[ch - 1u];
}

bool crsf_failsafe(void)
{
    return s_data.rc_frames == 0u ||
           (HAL_GetTick() - s_data.last_rc_ms) > CRSF_FAILSAFE_MS;
}
