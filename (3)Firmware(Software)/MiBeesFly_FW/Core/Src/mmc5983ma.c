/**
 * mmc5983ma.c - MMC5983MA driver over I2C.
 *
 * Register map from the MMC5983MA datasheet (also used by SparkFun's library):
 *   0x00-0x06  X/Y/Z output, 18 bits each: bits 17..10 in OUT0, 9..2 in OUT1,
 *              1..0 packed into register 0x06
 *   0x08       status: bit0 = new magnetic measurement done
 *   0x09-0x0C  internal control 0..3 (WRITE-ONLY: reading them returns 0)
 *   0x2F       product ID = 0x30
 * Scale: 16384 counts per gauss, zero field = 131072 counts.
 */
#include "mmc5983ma.h"
#include "board.h"

/* Built only when I2C is switched on in CubeMX, so a project that does not
 * use this part yet still compiles. */
#ifdef HAL_I2C_MODULE_ENABLED

#define I2C_ADDR       (0x30u << 1)   /* HAL wants the 7-bit address shifted left */

#define REG_XOUT0      0x00u
#define REG_STATUS     0x08u
#define REG_CTRL0      0x09u
#define REG_CTRL1      0x0Au
#define REG_CTRL2      0x0Bu
#define REG_PRODUCT_ID 0x2Fu
#define PRODUCT_ID     0x30u

#define CTRL0_SET          (1u << 3)
#define CTRL0_AUTO_SR_EN   (1u << 5)
#define CTRL1_SW_RST       (1u << 7)
#define CTRL1_BW_100HZ     0x00u      /* 8 ms per measurement, lowest noise */
#define CTRL2_CM_FREQ_50HZ 0x04u
#define CTRL2_CMM_EN       (1u << 3)
#define CTRL2_PRD_SET_100  (0x3u << 4) /* SET pulse every 100 measurements */
#define CTRL2_EN_PRD_SET   (1u << 7)

#define STATUS_MEAS_M_DONE 0x01u

#define COUNTS_PER_GAUSS   16384.0f
#define ZERO_FIELD         131072.0f

static uint8_t s_product_id;

static bool write_reg(uint8_t reg, uint8_t value)
{
    return HAL_I2C_Mem_Write(BOARD_MAG_I2C, I2C_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                             &value, 1, BOARD_BUS_TIMEOUT_MS) == HAL_OK;
}

static bool read_regs(uint8_t reg, uint8_t *out, uint16_t len)
{
    return HAL_I2C_Mem_Read(BOARD_MAG_I2C, I2C_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                            out, len, BOARD_BUS_TIMEOUT_MS) == HAL_OK;
}

bool mmc5983ma_init(void)
{
    if (!read_regs(REG_PRODUCT_ID, &s_product_id, 1) || s_product_id != PRODUCT_ID) {
        return false;
    }

    write_reg(REG_CTRL1, CTRL1_SW_RST);   /* software reset */
    HAL_Delay(15);                         /* datasheet: 10 ms */

    write_reg(REG_CTRL0, CTRL0_SET);       /* one SET pulse to magnetise the sensor */
    HAL_Delay(1);

    if (!write_reg(REG_CTRL1, CTRL1_BW_100HZ)) {
        return false;
    }
    write_reg(REG_CTRL0, CTRL0_AUTO_SR_EN);
    return write_reg(REG_CTRL2, CTRL2_EN_PRD_SET | CTRL2_PRD_SET_100 | CTRL2_CMM_EN | CTRL2_CM_FREQ_50HZ);
}

bool mmc5983ma_read(mmc5983ma_sample_t *out)
{
    uint8_t status = 0;
    uint8_t d[7];

    if (!read_regs(REG_STATUS, &status, 1) || (status & STATUS_MEAS_M_DONE) == 0u) {
        return false;   /* nothing new yet */
    }
    if (!read_regs(REG_XOUT0, d, sizeof d)) {
        return false;
    }

    out->raw[0] = ((uint32_t)d[0] << 10) | ((uint32_t)d[1] << 2) | ((d[6] >> 6) & 0x3u);
    out->raw[1] = ((uint32_t)d[2] << 10) | ((uint32_t)d[3] << 2) | ((d[6] >> 4) & 0x3u);
    out->raw[2] = ((uint32_t)d[4] << 10) | ((uint32_t)d[5] << 2) | ((d[6] >> 2) & 0x3u);

    float sx = ((float)out->raw[0] - ZERO_FIELD) / COUNTS_PER_GAUSS;
    float sy = ((float)out->raw[1] - ZERO_FIELD) / COUNTS_PER_GAUSS;
    float sz = ((float)out->raw[2] - ZERO_FIELD) / COUNTS_PER_GAUSS;
    BOARD_MAG_TO_BODY(sx, sy, sz, out->x, out->y, out->z);
    return true;
}

uint8_t mmc5983ma_last_product_id(void)
{
    return s_product_id;
}

#endif /* HAL_I2C_MODULE_ENABLED */
