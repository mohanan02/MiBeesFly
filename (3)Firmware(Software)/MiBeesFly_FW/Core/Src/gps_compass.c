/**
 * gps_compass.c - IST8310 or QMC5883L over I2C.
 *
 * IST8310 (register values from ArduPilot AP_Compass_IST8310.cpp):
 *   0x00 WHO_AM_I = 0x10, 0x02 STAT1 bit0 = data ready, 0x03..0x08 X/Y/Z little-endian,
 *   0x0A CNTL1 = 0x01 starts ONE measurement, 0x0B CNTL2 bit0 = soft reset,
 *   0x41 averaging, 0x42 pulse duration. 0.3 uT (0.003 gauss) per count.
 *   Its axes are left-handed, so Z is flipped to make a normal right-handed frame.
 * QMC5883L (from ArduPilot AP_Compass_QMC5883L.cpp and the QMC5883L datasheet):
 *   0x00..0x05 X/Y/Z little-endian, 0x06 status bit0 = data ready,
 *   0x09 control 1, 0x0A control 2 (bit7 soft reset), 0x0B set/reset period,
 *   0x0D chip ID = 0xFF. At the 8 gauss range: 3000 counts per gauss.
 */
#include "gps_compass.h"
#include "board.h"

/* Built only when I2C is switched on in CubeMX, so a project that does not
 * use this part yet still compiles. */
#ifdef HAL_I2C_MODULE_ENABLED

static gps_compass_type_t s_type = GPS_COMPASS_NONE;
static uint16_t s_addr8;   /* address shifted for HAL */

static bool write_reg(uint8_t reg, uint8_t value)
{
    return HAL_I2C_Mem_Write(BOARD_GPS_MAG_I2C, s_addr8, reg, I2C_MEMADD_SIZE_8BIT,
                             &value, 1, BOARD_BUS_TIMEOUT_MS) == HAL_OK;
}

static bool read_regs(uint8_t reg, uint8_t *out, uint16_t len)
{
    return HAL_I2C_Mem_Read(BOARD_GPS_MAG_I2C, s_addr8, reg, I2C_MEMADD_SIZE_8BIT,
                            out, len, BOARD_BUS_TIMEOUT_MS) == HAL_OK;
}

static bool probe(uint8_t addr7, uint8_t id_reg, uint8_t id_value)
{
    uint8_t id = 0;
    s_addr8 = (uint16_t)(addr7 << 1);
    if (HAL_I2C_IsDeviceReady(BOARD_GPS_MAG_I2C, s_addr8, 2, BOARD_BUS_TIMEOUT_MS) != HAL_OK) {
        return false;
    }
    return read_regs(id_reg, &id, 1) && id == id_value;
}

static bool start_ist8310(void)
{
    write_reg(0x0B, 0x01);          /* soft reset */
    HAL_Delay(10);
    write_reg(0x41, 0x24);          /* average 16 samples on X, Y and Z */
    write_reg(0x42, 0xC0);          /* normal pulse duration */
    return write_reg(0x0A, 0x01);   /* start the first single measurement */
}

static bool start_qmc5883l(void)
{
    write_reg(0x0A, 0x80);          /* soft reset */
    HAL_Delay(10);
    write_reg(0x0B, 0x01);          /* set/reset period (datasheet recommends 0x01) */
    /* control 1: oversample 512 (00), range 8 G (01), 100 Hz (10), continuous (01) */
    return write_reg(0x09, (0u << 6) | (1u << 4) | (2u << 2) | 1u);
}

gps_compass_type_t gps_compass_init(void)
{
    s_type = GPS_COMPASS_NONE;

    if (probe(0x0E, 0x00, 0x10) || probe(0x0C, 0x00, 0x10)) {
        if (start_ist8310()) {
            s_type = GPS_COMPASS_IST8310;
        }
    } else if (probe(0x0D, 0x0D, 0xFF)) {
        if (start_qmc5883l()) {
            s_type = GPS_COMPASS_QMC5883L;
        }
    }
    return s_type;
}

bool gps_compass_read(gps_compass_sample_t *out)
{
    uint8_t st = 0;
    uint8_t d[6];
    float sx, sy, sz;

    if (s_type == GPS_COMPASS_IST8310) {
        if (!read_regs(0x02, &st, 1)) {
            return false;
        }
        if ((st & 0x01u) == 0u) {
            uint8_t cntl1 = 0;
            /* Not ready: if the chip went idle without data, start a measurement. */
            if (read_regs(0x0A, &cntl1, 1) && cntl1 == 0u) {
                write_reg(0x0A, 0x01);
            }
            return false;
        }
        if (!read_regs(0x03, d, 6)) {
            return false;
        }
        write_reg(0x0A, 0x01);      /* start the next measurement */
        sx =  (float)(int16_t)(d[0] | (d[1] << 8)) * 0.003f;
        sy =  (float)(int16_t)(d[2] | (d[3] << 8)) * 0.003f;
        sz = -(float)(int16_t)(d[4] | (d[5] << 8)) * 0.003f;
    } else if (s_type == GPS_COMPASS_QMC5883L) {
        if (!read_regs(0x06, &st, 1) || (st & 0x01u) == 0u) {
            return false;
        }
        if (!read_regs(0x00, d, 6)) {
            return false;
        }
        sx = (float)(int16_t)(d[0] | (d[1] << 8)) / 3000.0f;
        sy = (float)(int16_t)(d[2] | (d[3] << 8)) / 3000.0f;
        sz = (float)(int16_t)(d[4] | (d[5] << 8)) / 3000.0f;
    } else {
        return false;
    }

    BOARD_GPS_MAG_TO_BODY(sx, sy, sz, out->x, out->y, out->z);
    return true;
}

const char *gps_compass_name(void)
{
    switch (s_type) {
    case GPS_COMPASS_IST8310:  return "IST8310";
    case GPS_COMPASS_QMC5883L: return "QMC5883L";
    default:                   return "none";
    }
}

uint8_t gps_compass_address(void)
{
    return (s_type == GPS_COMPASS_NONE) ? 0u : (uint8_t)(s_addr8 >> 1);
}

#endif /* HAL_I2C_MODULE_ENABLED */
