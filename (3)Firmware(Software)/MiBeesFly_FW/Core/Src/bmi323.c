/**
 * bmi323.c - BMI323 driver over SPI.
 *
 * How the BMI323 talks over SPI (datasheet "Quick start" and section 7):
 *   - All registers are 16 bits wide, sent least significant byte first.
 *   - Write: [address (bit7 = 0)] [LSB] [MSB]
 *   - Read:  [address | 0x80] [one DUMMY byte] [LSB] [MSB] [LSB] [MSB] ...
 *   - After power-up the chip listens for I2C. One "dummy" SPI read switches it to SPI.
 *   - Max SPI clock 10 MHz, mode 0 (CPOL low, CPHA first edge) works.
 * Register addresses and values are from Bosch's BMI323_SensorAPI (bmi3_defs.h).
 */
#include "bmi323.h"
#include "board.h"
#include "timing.h"
#include <string.h>

/* Built only when SPI is switched on in CubeMX, so a project that does not
 * use this part yet still compiles. */
#ifdef HAL_SPI_MODULE_ENABLED

/* ---- Registers ---- */
#define REG_CHIP_ID     0x00u
#define REG_ERR         0x01u
#define REG_STATUS      0x02u
#define REG_ACC_X       0x03u   /* then ACC_Y 0x04, ACC_Z 0x05, GYR_X 0x06 ... TEMP 0x09 */
#define REG_ACC_CONF    0x20u
#define REG_GYR_CONF    0x21u
#define REG_CMD         0x7Eu

#define CHIP_ID_BMI323  0x43u
#define CMD_SOFT_RESET  0xDEAFu

/* ACC_CONF / GYR_CONF layout: bits 0-3 ODR, 4-6 range, 7 bandwidth, 8-10 averaging, 12-14 mode */
#define CONF_MODE_HIGH_PERF   (0x7u << 12)
#define CONF_BW_ODR_QUARTER   (0x1u << 7)     /* low-pass at ODR/4 */
#define ACC_RANGE_16G         (0x3u << 4)
#define ACC_ODR_800HZ         0xBu
#define GYR_RANGE_2000DPS     (0x4u << 4)
#define GYR_ODR_1600HZ        0xCu

/* Scale factors from the datasheet: 2048 LSB per g at +/-16 g,
 * 16.384 LSB per deg/s at +/-2000 deg/s, 512 LSB per K with 0 = 23 deg C. */
#define ACC_LSB_PER_G         2048.0f
#define GYR_LSB_PER_DPS       16.384f
#define GRAVITY               9.80665f
#define DEG_TO_RAD            0.01745329252f

static uint8_t  s_chip_id;
static uint16_t s_err;

/* ---------- low-level SPI ---------- */

static bool write_reg(uint8_t reg, uint16_t value)
{
    uint8_t tx[3] = { (uint8_t)(reg & 0x7Fu), (uint8_t)(value & 0xFFu), (uint8_t)(value >> 8) };
    BOARD_CS_LOW(BOARD_IMU_CS_PORT, BOARD_IMU_CS_PIN);
    HAL_StatusTypeDef st = HAL_SPI_Transmit(BOARD_IMU_SPI, tx, sizeof tx, BOARD_BUS_TIMEOUT_MS);
    BOARD_CS_HIGH(BOARD_IMU_CS_PORT, BOARD_IMU_CS_PIN);
    timing_delay_us(2);   /* the BMI323 needs >= 2 us between accesses */
    return st == HAL_OK;
}

/* Read 'count' 16-bit registers starting at 'reg' into 'out'. */
static bool read_regs(uint8_t reg, uint16_t *out, uint8_t count)
{
    uint8_t tx[1 + 1 + 2 * 8];
    uint8_t rx[sizeof tx];
    uint16_t len = (uint16_t)(2u + 2u * count);   /* address + dummy + data */

    if (count > 8u) {
        return false;
    }
    memset(tx, 0, sizeof tx);
    tx[0] = (uint8_t)(reg | 0x80u);

    BOARD_CS_LOW(BOARD_IMU_CS_PORT, BOARD_IMU_CS_PIN);
    HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(BOARD_IMU_SPI, tx, rx, len, BOARD_BUS_TIMEOUT_MS);
    BOARD_CS_HIGH(BOARD_IMU_CS_PORT, BOARD_IMU_CS_PIN);
    timing_delay_us(2);

    if (st != HAL_OK) {
        return false;
    }
    for (uint8_t i = 0; i < count; i++) {
        /* rx[0] = clocked during the address, rx[1] = dummy byte, data starts at rx[2] */
        out[i] = (uint16_t)(rx[2u + 2u * i] | ((uint16_t)rx[3u + 2u * i] << 8));
    }
    return true;
}

/* ---------- public functions ---------- */

bool bmi323_init(void)
{
    uint16_t v;

    BOARD_CS_HIGH(BOARD_IMU_CS_PORT, BOARD_IMU_CS_PIN);
    HAL_Delay(5);                       /* power-on time is 1.5 ms */

    read_regs(REG_CHIP_ID, &v, 1);      /* dummy read: switches the chip to SPI */
    write_reg(REG_CMD, CMD_SOFT_RESET); /* back to known defaults */
    HAL_Delay(5);                       /* soft reset takes 1.5 ms */
    read_regs(REG_CHIP_ID, &v, 1);      /* dummy read again after the reset */

    if (!read_regs(REG_CHIP_ID, &v, 1)) {
        return false;
    }
    s_chip_id = (uint8_t)(v & 0xFFu);
    if (s_chip_id != CHIP_ID_BMI323) {
        return false;
    }

    /* Accelerometer: high-performance mode, low-pass ODR/4 (200 Hz), +/-16 g, 800 Hz. */
    write_reg(REG_ACC_CONF, (uint16_t)(CONF_MODE_HIGH_PERF | CONF_BW_ODR_QUARTER | ACC_RANGE_16G | ACC_ODR_800HZ));
    /* Gyroscope: high-performance mode, low-pass ODR/4 (400 Hz), +/-2000 deg/s, 1600 Hz. */
    write_reg(REG_GYR_CONF, (uint16_t)(CONF_MODE_HIGH_PERF | CONF_BW_ODR_QUARTER | GYR_RANGE_2000DPS | GYR_ODR_1600HZ));
    HAL_Delay(50);                      /* let both sensors start */

    if (!read_regs(REG_ERR, &s_err, 1)) {
        return false;
    }
    return (s_err & 0x0061u) == 0u;     /* fatal, acc_conf_err, gyr_conf_err all clear */
}

bool bmi323_read(bmi323_sample_t *out)
{
    uint16_t r[7];   /* acc x,y,z, gyr x,y,z, temperature */

    if (!read_regs(REG_ACC_X, r, 7)) {
        return false;
    }
    if (r[0] == 0x8000u) {
        return false;   /* 0x8000 = "no data yet" */
    }

    for (int i = 0; i < 3; i++) {
        out->raw_acc[i] = (int16_t)r[i];
        out->raw_gyr[i] = (int16_t)r[3 + i];
    }

    /* Convert to SI units in the sensor's own axes ... */
    float sax = out->raw_acc[0] * (GRAVITY / ACC_LSB_PER_G);
    float say = out->raw_acc[1] * (GRAVITY / ACC_LSB_PER_G);
    float saz = out->raw_acc[2] * (GRAVITY / ACC_LSB_PER_G);
    float sgx = out->raw_gyr[0] * (DEG_TO_RAD / GYR_LSB_PER_DPS);
    float sgy = out->raw_gyr[1] * (DEG_TO_RAD / GYR_LSB_PER_DPS);
    float sgz = out->raw_gyr[2] * (DEG_TO_RAD / GYR_LSB_PER_DPS);

    /* ... then rotate into the drone's body axes (set in board.h). */
    BOARD_IMU_TO_BODY(sax, say, saz, out->ax, out->ay, out->az);
    BOARD_IMU_TO_BODY(sgx, sgy, sgz, out->gx, out->gy, out->gz);

    out->temp_c = (r[6] == 0x8000u) ? 0.0f : 23.0f + (float)(int16_t)r[6] / 512.0f;
    return true;
}

uint8_t bmi323_last_chip_id(void)
{
    return s_chip_id;
}

uint16_t bmi323_error_reg(void)
{
    uint16_t v = 0xFFFFu;
    (void)read_regs(REG_ERR, &v, 1);
    return v;
}

#endif /* HAL_SPI_MODULE_ENABLED */
