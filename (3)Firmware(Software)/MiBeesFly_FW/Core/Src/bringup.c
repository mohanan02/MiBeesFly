/**
 * bringup.c - the sensor tests. Pick one with BRINGUP_TEST in app.h.
 *
 * Pattern of every test:
 *   test_init():  start ONLY the part under test, print OK/FAIL and the chip ID
 *   test_loop():  read it as fast as it produces data, print 10 times per second
 *
 * Each test is one #if block below. Only the block for the chosen test is
 * compiled, so the project only needs that test's peripherals (see bringup.h).
 */
#include "bringup.h"
#include "app.h"
#include "board.h"
#include "console.h"
#include "timing.h"
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef BRINGUP_TEST
#error "BRINGUP_TEST is not set: define it in app.h"
#endif

#define RUN(t)   (BRINGUP_TEST == (t))

#if RUN(BRINGUP_IMU) || RUN(BRINGUP_ATTITUDE) || RUN(BRINGUP_ALL)
#include "bmi323.h"
#endif
#if RUN(BRINGUP_ATTITUDE)
#include "attitude.h"
#endif
#if RUN(BRINGUP_BARO) || RUN(BRINGUP_ALL)
#include "bmp390.h"
#endif
#if RUN(BRINGUP_MAG) || RUN(BRINGUP_ALL)
#include "mmc5983ma.h"
#endif
#if RUN(BRINGUP_GPS_COMPASS) || RUN(BRINGUP_ALL)
#include "gps_compass.h"
#endif
#if RUN(BRINGUP_GNSS) || RUN(BRINGUP_ALL)
#include "gnss.h"
#endif
#if RUN(BRINGUP_FLOW) || RUN(BRINGUP_ALL)
#include "flow3901.h"
#endif
#if RUN(BRINGUP_RADIO) || RUN(BRINGUP_ALL)
#include "crsf.h"
#endif
#if RUN(BRINGUP_SD) || RUN(BRINGUP_ALL)
#include "sd_spi.h"
#endif

#define RAD_TO_DEG   57.29577951f
#define PRINT_MS     100u           /* print every 100 ms = 10 Hz */

static uint32_t s_last_print_ms;
static bool s_ok;                   /* did init succeed? */

/* True once every 'period_ms' milliseconds. */
static inline bool every_ms(uint32_t period_ms)
{
    uint32_t now = HAL_GetTick();
    if (now - s_last_print_ms >= period_ms) {
        s_last_print_ms = now;
        return true;
    }
    return false;
}

static inline bool time_to_print(void)
{
    return every_ms(PRINT_MS);
}

static inline const char *ok_text(bool ok)
{
    return ok ? "OK" : "FAIL";
}

/* Compass print, shared by the two compass tests. */
static inline void print_mag(const char *name, float x, float y, float z)
{
    float strength = sqrtf(x * x + y * y + z * z);
    /* Heading is only right when the board is level. 0 = magnetic north. */
    float heading = atan2f(-y, x) * RAD_TO_DEG;
    if (heading < 0.0f) heading += 360.0f;
    printf("%s %7.3f %7.3f %7.3f gauss |%5.3f|  level heading %5.1f deg\r\n",
           name, x, y, z, strength, heading);
}

#if RUN(BRINGUP_I2C_SCAN)
/* ------------------------------------------------------------------ */
/* I2C scan: needs I2C1 and I2C2                                       */
/* ------------------------------------------------------------------ */
static void scan_bus(I2C_HandleTypeDef *bus, const char *name)
{
    int found = 0;
    printf("%s:", name);
    for (uint8_t addr = 0x08; addr < 0x78; addr++) {
        if (HAL_I2C_IsDeviceReady(bus, (uint16_t)(addr << 1), 2, 5) == HAL_OK) {
            printf(" 0x%02X", addr);
            found++;
        }
    }
    printf(found ? "\r\n" : " nothing found\r\n");
}

static void i2c_scan_once(void)
{
    printf("I2C scan (7-bit addresses)\r\n");
    scan_bus(BOARD_GPS_MAG_I2C, "  I2C1 (GNSS compass: expect 0x0E/0x0C IST8310 or 0x0D QMC5883L)");
    scan_bus(BOARD_MAG_I2C,     "  I2C2 (MMC5983MA: expect 0x30)");
}

static void test_init(void)
{
    s_ok = true;
    i2c_scan_once();
}

static void test_loop(void)
{
    if (every_ms(3000u)) {   /* rescan every 3 s */
        i2c_scan_once();
    }
}

#elif RUN(BRINGUP_IMU)
/* ------------------------------------------------------------------ */
/* IMU: needs SPI1 and PD14                                            */
/* ------------------------------------------------------------------ */
static bmi323_sample_t s_imu;

static void test_init(void)
{
    s_ok = bmi323_init();
    printf("BMI323 init %s, chip id 0x%02X (expect 0x43), ERR_REG 0x%04X (expect 0x0000)\r\n",
           ok_text(s_ok), bmi323_last_chip_id(), bmi323_error_reg());
}

static void test_loop(void)
{
    if (!s_ok || !time_to_print()) {
        return;
    }
    if (!bmi323_read(&s_imu)) {
        printf("IMU read failed\r\n");
        return;
    }
    float g = sqrtf(s_imu.ax * s_imu.ax + s_imu.ay * s_imu.ay + s_imu.az * s_imu.az);
    printf("acc %7.2f %7.2f %7.2f m/s2 |%5.2f|  gyro %7.1f %7.1f %7.1f deg/s  %4.1f C\r\n",
           s_imu.ax, s_imu.ay, s_imu.az, g,
           s_imu.gx * RAD_TO_DEG, s_imu.gy * RAD_TO_DEG, s_imu.gz * RAD_TO_DEG, s_imu.temp_c);
}

#elif RUN(BRINGUP_ATTITUDE)
/* ------------------------------------------------------------------ */
/* Attitude: IMU + Mahony filter at 1 kHz. Needs SPI1 and PD14         */
/* ------------------------------------------------------------------ */
static bmi323_sample_t s_imu;
static attitude_t s_att;
static uint32_t s_last_loop_us;
static uint32_t s_loop_count;
static uint32_t s_max_loop_us;

static void test_init(void)
{
    s_ok = bmi323_init();
    printf("BMI323 init %s, chip id 0x%02X (expect 0x43), ERR_REG 0x%04X (expect 0x0000)\r\n",
           ok_text(s_ok), bmi323_last_chip_id(), bmi323_error_reg());
    if (s_ok) {
        HAL_Delay(20);
        bmi323_read(&s_imu);
        attitude_init(&s_att, s_imu.ax, s_imu.ay, s_imu.az);
        s_last_loop_us = timing_micros();
    }
}

static void test_loop(void)
{
    if (!s_ok) {
        return;
    }
    /* Run the filter at 1000 Hz: wait until 1000 us have passed. */
    uint32_t now = timing_micros();
    uint32_t elapsed = now - s_last_loop_us;
    if (elapsed < 1000u) {
        return;
    }
    s_last_loop_us = now;
    if (elapsed > s_max_loop_us) {
        s_max_loop_us = elapsed;
    }
    s_loop_count++;

    if (bmi323_read(&s_imu)) {
        attitude_update(&s_att, s_imu.gx, s_imu.gy, s_imu.gz,
                        s_imu.ax, s_imu.ay, s_imu.az, (float)elapsed * 1e-6f);
    }

    if (time_to_print()) {
        printf("roll %7.2f  pitch %7.2f  yaw %7.2f deg   loops/100ms %lu  worst dt %lu us\r\n",
               s_att.roll_deg, s_att.pitch_deg, s_att.yaw_deg,
               (unsigned long)s_loop_count, (unsigned long)s_max_loop_us);
        s_loop_count = 0;
        s_max_loop_us = 0;
        /* The print itself takes several ms, so restart the loop timer after it. */
        s_last_loop_us = timing_micros();
    }
}

#elif RUN(BRINGUP_BARO)
/* ------------------------------------------------------------------ */
/* Barometer: needs SPI2 and PF3                                       */
/* ------------------------------------------------------------------ */
static float s_p0;                  /* pressure at start-up, for relative height */

static void test_init(void)
{
    bmp390_sample_t b;
    s_ok = bmp390_init();
    printf("BMP390 init %s, chip id 0x%02X (expect 0x60)\r\n", ok_text(s_ok), bmp390_last_chip_id());
    HAL_Delay(100);
    s_p0 = (s_ok && bmp390_read(&b)) ? b.pressure_pa : 101325.0f;
}

static void test_loop(void)
{
    bmp390_sample_t b;
    if (!s_ok || !time_to_print()) {
        return;
    }
    if (bmp390_read(&b)) {
        printf("pressure %9.1f Pa  temp %5.2f C  height %6.2f m\r\n",
               b.pressure_pa, b.temp_c, bmp390_altitude_m(b.pressure_pa, s_p0));
    } else {
        printf("BMP390 read failed\r\n");
    }
}

#elif RUN(BRINGUP_MAG)
/* ------------------------------------------------------------------ */
/* Carrier compass MMC5983MA: needs I2C2                               */
/* ------------------------------------------------------------------ */
static void test_init(void)
{
    s_ok = mmc5983ma_init();
    printf("MMC5983MA init %s, product id 0x%02X (expect 0x30)\r\n", ok_text(s_ok), mmc5983ma_last_product_id());
}

static void test_loop(void)
{
    static mmc5983ma_sample_t m;
    static bool have;
    if (!s_ok) {
        return;
    }
    if (mmc5983ma_read(&m)) {
        have = true;
    }
    if (have && time_to_print()) {
        print_mag("MMC5983MA", m.x, m.y, m.z);
    }
}

#elif RUN(BRINGUP_GPS_COMPASS)
/* ------------------------------------------------------------------ */
/* Compass inside the GNSS module: needs I2C1                          */
/* ------------------------------------------------------------------ */
static void test_init(void)
{
    s_ok = gps_compass_init() != GPS_COMPASS_NONE;
    printf("GNSS compass: %s at 0x%02X\r\n", gps_compass_name(), gps_compass_address());
}

static void test_loop(void)
{
    static gps_compass_sample_t m;
    static bool have;
    if (!s_ok) {
        return;
    }
    if (gps_compass_read(&m)) {
        have = true;
    }
    if (have && time_to_print()) {
        print_mag(gps_compass_name(), m.x, m.y, m.z);
    }
}

#elif RUN(BRINGUP_GNSS)
/* ------------------------------------------------------------------ */
/* GNSS receiver: needs UART4 with circular DMA on RX                  */
/* ------------------------------------------------------------------ */
static void test_init(void)
{
    s_ok = gnss_init();
    printf("GNSS UART4 DMA start %s (38400 baud, NMEA). Go outside for a fix.\r\n", ok_text(s_ok));
}

static void test_loop(void)
{
    gnss_update();
    if (!every_ms(1000u)) {
        return;   /* the module sends one position per second, so print once per second */
    }
    const gnss_data_t *g = gnss_get();
    printf("fix %d (q%u) sats %2u hdop %4.1f  lat %11.6f lon %11.6f alt %6.1f m  speed %4.1f m/s  "
           "%02u:%02u:%02u UTC  ok %lu bad %lu bytes %lu\r\n",
           g->valid, g->fix_quality, g->satellites, g->hdop, g->lat_deg, g->lon_deg,
           g->alt_msl_m, g->speed_mps, g->hour, g->min, g->sec,
           (unsigned long)g->sentences_ok, (unsigned long)g->sentences_bad, (unsigned long)g->bytes);
}

#elif RUN(BRINGUP_FLOW)
/* ------------------------------------------------------------------ */
/* Optical flow + range: needs UART7 with circular DMA on RX           */
/* ------------------------------------------------------------------ */
static void test_init(void)
{
    s_ok = flow3901_init();
    printf("3901-L0X UART7 DMA start %s (115200 baud, MSP v2)\r\n", ok_text(s_ok));
}

static void test_loop(void)
{
    flow3901_update();
    if (!time_to_print()) {
        return;
    }
    const flow3901_data_t *f = flow3901_get();
    printf("range %5ld mm (q%3u)  flow x %5ld y %5ld (q%3u)  msgs %lu/%lu  crc err %lu  bytes %lu\r\n",
           (long)f->distance_mm, f->range_quality, (long)f->motion_x, (long)f->motion_y, f->flow_quality,
           (unsigned long)f->range_msgs, (unsigned long)f->flow_msgs,
           (unsigned long)f->crc_errors, (unsigned long)f->bytes);
}

#elif RUN(BRINGUP_RADIO)
/* ------------------------------------------------------------------ */
/* Radio receiver: needs UART5 with circular DMA on RX                 */
/* ------------------------------------------------------------------ */
static void test_init(void)
{
    s_ok = crsf_init();
    printf("CRSF UART5 DMA start %s (420000 baud). ESCs disconnected!\r\n", ok_text(s_ok));
}

static void test_loop(void)
{
    crsf_update();
    if (!time_to_print()) {
        return;
    }
    const crsf_data_t *r = crsf_get();
    printf("R%4u P%4u T%4u Y%4u  CH5 %4u CH6 %4u CH7 %4u CH8 %4u  LQ %3u%% RSSI -%u dBm  %s  frames %lu crc err %lu\r\n",
           r->ch_us[0], r->ch_us[1], r->ch_us[2], r->ch_us[3],
           r->ch_us[4], r->ch_us[5], r->ch_us[6], r->ch_us[7],
           r->uplink_lq, r->uplink_rssi_dbm, crsf_failsafe() ? "FAILSAFE" : "link ok ",
           (unsigned long)r->rc_frames, (unsigned long)r->crc_errors);
}

#elif RUN(BRINGUP_SD)
/* ------------------------------------------------------------------ */
/* microSD: needs SPI4 and PE4. One-shot test.                         */
/* ------------------------------------------------------------------ */
static void test_init(void)
{
    s_ok = sd_spi_init();
    printf("SD init %s, type %d (3 = SDHC), %lu sectors = %lu MB\r\n", ok_text(s_ok),
           (int)sd_spi_card_type(), (unsigned long)sd_spi_sector_count(),
           (unsigned long)(sd_spi_sector_count() / 2048u));
    if (s_ok) {
        static uint8_t sector[512];
        bool rd = sd_spi_read(sector, 0, 1);
        printf("Read sector 0 %s, last two bytes 0x%02X 0x%02X (expect 0x55 0xAA)\r\n",
               ok_text(rd), sector[510], sector[511]);
    }
}

static void test_loop(void)
{
    /* one-shot test, nothing to repeat */
}

#elif RUN(BRINGUP_ALL)
/* ------------------------------------------------------------------ */
/* Everything at once: needs every peripheral                          */
/* ------------------------------------------------------------------ */
static bmi323_sample_t s_imu;

static void test_init(void)
{
    printf("BMI323    %s\r\n", ok_text(bmi323_init()));
    printf("BMP390    %s\r\n", ok_text(bmp390_init()));
    printf("MMC5983MA %s\r\n", ok_text(mmc5983ma_init()));
    gps_compass_init();
    printf("GPS mag   %s\r\n", gps_compass_name());
    printf("GNSS      %s\r\n", ok_text(gnss_init()));
    printf("Flow      %s\r\n", ok_text(flow3901_init()));
    printf("Radio     %s\r\n", ok_text(crsf_init()));
    printf("SD        %s\r\n", ok_text(sd_spi_init()));
    s_ok = true;
}

static void test_loop(void)
{
    static bmp390_sample_t b;
    static mmc5983ma_sample_t m;
    static gps_compass_sample_t gm;

    gnss_update();
    crsf_update();
    flow3901_update();
    mmc5983ma_read(&m);
    gps_compass_read(&gm);

    if (!every_ms(500u)) {
        return;   /* 2 lines per second */
    }
    bool imu_ok  = bmi323_read(&s_imu);
    bool baro_ok = bmp390_read(&b);
    const gnss_data_t *g = gnss_get();
    const crsf_data_t *r = crsf_get();
    const flow3901_data_t *f = flow3901_get();
    printf("imu %s az %5.2f | baro %s %8.0f Pa | mag %5.3f | gpsmag %5.3f | gnss %s sats %2u | "
           "flow %4ld mm | rc %s T%4u\r\n",
           imu_ok ? "ok" : "--", s_imu.az, baro_ok ? "ok" : "--", b.pressure_pa,
           sqrtf(m.x * m.x + m.y * m.y + m.z * m.z), sqrtf(gm.x * gm.x + gm.y * gm.y + gm.z * gm.z),
           g->valid ? "fix" : "---", g->satellites, (long)f->distance_mm,
           crsf_failsafe() ? "LOST" : "ok  ", r->ch_us[2]);
}

#else
#error "BRINGUP_TEST in app.h is not one of the tests listed in bringup.h"
#endif

/* ------------------------------------------------------------------ */
/* Called from app.c                                                   */
/* ------------------------------------------------------------------ */
void bringup_init(void)
{
    s_last_print_ms = HAL_GetTick();
    test_init();
}

void bringup_loop(void)
{
    test_loop();
}
