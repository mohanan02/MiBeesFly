/**
 * bmp390.c - BMP390 driver over SPI.
 *
 * SPI protocol (BMP390 datasheet section 5.3):
 *   - Registers are 8 bits.
 *   - Write: [address (bit7 = 0)] [value]
 *   - Read:  [address | 0x80] [one DUMMY byte] [data] [data] ...
 *   - Pulling CS low once after power-up selects SPI. Max clock 10 MHz.
 * The raw readings are meaningless until they are "compensated" with 21 bytes
 * of factory calibration stored in each chip. The maths below is the floating
 * point version from Bosch's BMP3_SensorAPI (bmp3.c).
 */
#include "bmp390.h"
#include "board.h"
#include "timing.h"
#include <math.h>
#include <string.h>

/* Built only when SPI is switched on in CubeMX, so a project that does not
 * use this part yet still compiles. */
#ifdef HAL_SPI_MODULE_ENABLED

#define REG_CHIP_ID    0x00u
#define REG_ERR        0x02u
#define REG_STATUS     0x03u
#define REG_DATA       0x04u   /* 3 bytes pressure, then 3 bytes temperature */
#define REG_PWR_CTRL   0x1Bu
#define REG_OSR        0x1Cu
#define REG_ODR        0x1Du
#define REG_CONFIG     0x1Fu
#define REG_CALIB      0x31u   /* 21 bytes */
#define REG_CMD        0x7Eu

#define CHIP_ID_BMP390 0x60u
#define CMD_SOFT_RESET 0xB6u

/* Settings close to what Bosch suggests for drones: pressure x8, temperature x1, 50 Hz, light IIR filter. */
#define OSR_VALUE      0x03u   /* pressure x8 (bits 0-2), temperature x1 (bits 3-5) */
#define ODR_VALUE      0x02u   /* 50 Hz */
#define CONFIG_VALUE   (0x02u << 1)   /* IIR filter coefficient 3 */
#define PWR_VALUE      0x33u   /* press_en | temp_en | normal mode (0b11 << 4) */

typedef struct {
    double t1, t2, t3;
    double p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11;
    double t_lin;
} calib_t;

static calib_t s_cal;
static uint8_t s_chip_id;

static bool write_reg(uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = { (uint8_t)(reg & 0x7Fu), value };
    BOARD_CS_LOW(BOARD_BARO_CS_PORT, BOARD_BARO_CS_PIN);
    HAL_StatusTypeDef st = HAL_SPI_Transmit(BOARD_BARO_SPI, tx, 2, BOARD_BUS_TIMEOUT_MS);
    BOARD_CS_HIGH(BOARD_BARO_CS_PORT, BOARD_BARO_CS_PIN);
    return st == HAL_OK;
}

static bool read_regs(uint8_t reg, uint8_t *out, uint8_t len)
{
    uint8_t tx[2 + 24];
    uint8_t rx[2 + 24];
    if (len > 24u) {
        return false;
    }
    memset(tx, 0, sizeof tx);
    tx[0] = (uint8_t)(reg | 0x80u);

    BOARD_CS_LOW(BOARD_BARO_CS_PORT, BOARD_BARO_CS_PIN);
    HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(BOARD_BARO_SPI, tx, rx, (uint16_t)(len + 2u), BOARD_BUS_TIMEOUT_MS);
    BOARD_CS_HIGH(BOARD_BARO_CS_PORT, BOARD_BARO_CS_PIN);
    if (st != HAL_OK) {
        return false;
    }
    memcpy(out, &rx[2], len);   /* skip address byte and dummy byte */
    return true;
}

/* Turn the 21 calibration bytes into floating point coefficients. */
static void parse_calibration(const uint8_t *c)
{
    uint16_t t1  = (uint16_t)(c[0]  | (c[1]  << 8));
    uint16_t t2  = (uint16_t)(c[2]  | (c[3]  << 8));
    int8_t   t3  = (int8_t)c[4];
    int16_t  p1  = (int16_t)(c[5]  | (c[6]  << 8));
    int16_t  p2  = (int16_t)(c[7]  | (c[8]  << 8));
    int8_t   p3  = (int8_t)c[9];
    int8_t   p4  = (int8_t)c[10];
    uint16_t p5  = (uint16_t)(c[11] | (c[12] << 8));
    uint16_t p6  = (uint16_t)(c[13] | (c[14] << 8));
    int8_t   p7  = (int8_t)c[15];
    int8_t   p8  = (int8_t)c[16];
    int16_t  p9  = (int16_t)(c[17] | (c[18] << 8));
    int8_t   p10 = (int8_t)c[19];
    int8_t   p11 = (int8_t)c[20];

    s_cal.t1  = (double)t1 / 0.00390625;            /* / 2^-8  */
    s_cal.t2  = (double)t2 / 1073741824.0;          /* / 2^30  */
    s_cal.t3  = (double)t3 / 281474976710656.0;     /* / 2^48  */
    s_cal.p1  = ((double)p1 - 16384.0) / 1048576.0; /* / 2^20  */
    s_cal.p2  = ((double)p2 - 16384.0) / 536870912.0; /* / 2^29 */
    s_cal.p3  = (double)p3 / 4294967296.0;          /* / 2^32  */
    s_cal.p4  = (double)p4 / 137438953472.0;        /* / 2^37  */
    s_cal.p5  = (double)p5 / 0.125;                 /* / 2^-3  */
    s_cal.p6  = (double)p6 / 64.0;                  /* / 2^6   */
    s_cal.p7  = (double)p7 / 256.0;                 /* / 2^8   */
    s_cal.p8  = (double)p8 / 32768.0;               /* / 2^15  */
    s_cal.p9  = (double)p9 / 281474976710656.0;     /* / 2^48  */
    s_cal.p10 = (double)p10 / 281474976710656.0;    /* / 2^48  */
    s_cal.p11 = (double)p11 / 36893488147419103232.0; /* / 2^65 */
}

static double compensate_temperature(uint32_t raw)
{
    double d1 = (double)raw - s_cal.t1;
    double d2 = d1 * s_cal.t2;
    s_cal.t_lin = d2 + d1 * d1 * s_cal.t3;   /* needed by the pressure formula */
    return s_cal.t_lin;
}

static double compensate_pressure(uint32_t raw)
{
    double t = s_cal.t_lin;
    double p = (double)raw;

    double out1 = s_cal.p5 + s_cal.p6 * t + s_cal.p7 * t * t + s_cal.p8 * t * t * t;
    double out2 = p * (s_cal.p1 + s_cal.p2 * t + s_cal.p3 * t * t + s_cal.p4 * t * t * t);
    double d3   = p * p * (s_cal.p9 + s_cal.p10 * t);
    double d4   = d3 + p * p * p * s_cal.p11;
    return out1 + out2 + d4;
}

bool bmp390_init(void)
{
    uint8_t v = 0;
    uint8_t cal[21];

    BOARD_CS_HIGH(BOARD_BARO_CS_PORT, BOARD_BARO_CS_PIN);
    HAL_Delay(5);

    read_regs(REG_CHIP_ID, &v, 1);      /* first CS pulse selects SPI */
    write_reg(REG_CMD, CMD_SOFT_RESET);
    HAL_Delay(10);
    read_regs(REG_CHIP_ID, &v, 1);

    if (!read_regs(REG_CHIP_ID, &v, 1)) {
        return false;
    }
    s_chip_id = v;
    if (v != CHIP_ID_BMP390) {
        return false;
    }

    if (!read_regs(REG_CALIB, cal, sizeof cal)) {
        return false;
    }
    parse_calibration(cal);

    write_reg(REG_OSR, OSR_VALUE);
    write_reg(REG_ODR, ODR_VALUE);
    write_reg(REG_CONFIG, CONFIG_VALUE);
    write_reg(REG_PWR_CTRL, PWR_VALUE);   /* start measuring last */
    HAL_Delay(50);

    if (!read_regs(REG_ERR, &v, 1)) {
        return false;
    }
    return (v & 0x07u) == 0u;   /* fatal_err, cmd_err, conf_err all clear */
}

bool bmp390_read(bmp390_sample_t *out)
{
    uint8_t d[6];
    if (!read_regs(REG_DATA, d, sizeof d)) {
        return false;
    }
    uint32_t raw_p = (uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16);
    uint32_t raw_t = (uint32_t)d[3] | ((uint32_t)d[4] << 8) | ((uint32_t)d[5] << 16);
    if (raw_p == 0u || raw_t == 0u) {
        return false;   /* no conversion finished yet */
    }

    out->temp_c      = (float)compensate_temperature(raw_t);   /* must run first */
    out->pressure_pa = (float)compensate_pressure(raw_p);
    return true;
}

float bmp390_altitude_m(float p_pa, float p0_pa)
{
    return 44330.0f * (1.0f - powf(p_pa / p0_pa, 0.190295f));
}

uint8_t bmp390_last_chip_id(void)
{
    return s_chip_id;
}

#endif /* HAL_SPI_MODULE_ENABLED */
