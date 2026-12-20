/**
 * gnss.c - NMEA 0183 sentence parser.
 *
 * A sentence looks like:
 *   $GNGGA,123519.00,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*xx\r\n
 * '$' starts it, fields are separated by commas, '*' is followed by a 2-digit
 * hex checksum = XOR of every character between '$' and '*'.
 * Latitude is ddmm.mmmm (degrees and minutes), longitude dddmm.mmmm.
 */
#include "gnss.h"
#include "board.h"
#include "uart_rx.h"
#include <stdlib.h>
#include <string.h>

#define RX_BUF_SIZE   512u
#define LINE_MAX      96u
#define MAX_FIELDS    20u

static uint8_t s_rx_buf[RX_BUF_SIZE] __attribute__((aligned(32)));
static uart_rx_t s_rx;
static gnss_data_t s_data;

static char    s_line[LINE_MAX];
static uint8_t s_len;
static bool    s_in_sentence;

static int hex_value(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

/* "4807.038" + "N" -> 48.1173 degrees; "S" or "W" makes it negative */
static double nmea_to_degrees(const char *value, const char *hemisphere)
{
    if (value[0] == '\0') {
        return 0.0;
    }
    double v = atof(value);
    int degrees = (int)(v / 100.0);
    double minutes = v - degrees * 100.0;
    double result = degrees + minutes / 60.0;
    if (hemisphere[0] == 'S' || hemisphere[0] == 'W') {
        result = -result;
    }
    return result;
}

/* Split "a,b,,c" in place into fields. Empty fields become "". */
static uint8_t split_fields(char *s, char *fields[], uint8_t max)
{
    uint8_t n = 0;
    fields[n++] = s;
    while (*s != '\0' && n < max) {
        if (*s == ',') {
            *s = '\0';
            fields[n++] = s + 1;
        }
        s++;
    }
    return n;
}

static void parse_gga(char *f[], uint8_t n)
{
    if (n < 10) {
        return;
    }
    /* f[1] time, f[2] lat, f[3] N/S, f[4] lon, f[5] E/W, f[6] quality,
       f[7] satellites, f[8] HDOP, f[9] altitude MSL */
    s_data.fix_quality = (uint8_t)atoi(f[6]);
    s_data.satellites  = (uint8_t)atoi(f[7]);
    s_data.hdop        = (float)atof(f[8]);
    if (s_data.fix_quality > 0u) {
        s_data.lat_deg   = nmea_to_degrees(f[2], f[3]);
        s_data.lon_deg   = nmea_to_degrees(f[4], f[5]);
        s_data.alt_msl_m = (float)atof(f[9]);
        s_data.valid     = true;
        s_data.last_fix_ms = HAL_GetTick();
    } else {
        s_data.valid = false;
    }
    if (strlen(f[1]) >= 6u) {
        s_data.hour = (uint8_t)((f[1][0] - '0') * 10 + (f[1][1] - '0'));
        s_data.min  = (uint8_t)((f[1][2] - '0') * 10 + (f[1][3] - '0'));
        s_data.sec  = (uint8_t)((f[1][4] - '0') * 10 + (f[1][5] - '0'));
    }
}

static void parse_rmc(char *f[], uint8_t n)
{
    if (n < 9) {
        return;
    }
    /* f[2] status A = valid, f[7] speed in knots, f[8] course in degrees */
    if (f[2][0] == 'A') {
        s_data.speed_mps  = (float)atof(f[7]) * 0.514444f;
        s_data.course_deg = (float)atof(f[8]);
    }
}

static void handle_sentence(void)
{
    /* s_line holds everything after '$' and up to (not including) CR/LF. */
    char *star = strchr(s_line, '*');
    if (star == NULL || star[1] == '\0' || star[2] == '\0') {
        s_data.sentences_bad++;
        return;
    }
    uint8_t sum = 0;
    for (char *p = s_line; p < star; p++) {
        sum ^= (uint8_t)*p;
    }
    int hi = hex_value(star[1]);
    int lo = hex_value(star[2]);
    if (hi < 0 || lo < 0 || sum != (uint8_t)((hi << 4) | lo)) {
        s_data.sentences_bad++;
        return;
    }
    s_data.sentences_ok++;
    *star = '\0';

    char *f[MAX_FIELDS];
    uint8_t n = split_fields(s_line, f, MAX_FIELDS);

    /* f[0] is the talker + type, e.g. "GNGGA" or "GPGGA": compare the last 3 letters */
    size_t len = strlen(f[0]);
    if (len < 5u) {
        return;
    }
    const char *type = f[0] + len - 3u;
    if (strcmp(type, "GGA") == 0) {
        parse_gga(f, n);
    } else if (strcmp(type, "RMC") == 0) {
        parse_rmc(f, n);
    }
}

bool gnss_init(void)
{
    memset(&s_data, 0, sizeof s_data);
    s_len = 0;
    s_in_sentence = false;
    return uart_rx_start(&s_rx, BOARD_GNSS_UART, s_rx_buf, RX_BUF_SIZE);
}

void gnss_update(void)
{
    uint8_t chunk[64];
    uint16_t n;

    while ((n = uart_rx_read(&s_rx, chunk, sizeof chunk)) > 0u) {
        s_data.bytes += n;
        for (uint16_t i = 0; i < n; i++) {
            char c = (char)chunk[i];
            if (c == '$') {                 /* start of a new sentence */
                s_in_sentence = true;
                s_len = 0;
            } else if (!s_in_sentence) {
                continue;
            } else if (c == '\r' || c == '\n') {
                s_line[s_len] = '\0';
                handle_sentence();
                s_in_sentence = false;
            } else if (s_len < LINE_MAX - 1u) {
                s_line[s_len++] = c;
            } else {
                s_in_sentence = false;       /* too long: not a valid sentence */
                s_data.sentences_bad++;
            }
        }
    }
}

const gnss_data_t *gnss_get(void)
{
    return &s_data;
}
