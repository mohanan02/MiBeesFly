/**
 * sd_spi.c - SD card SPI-mode protocol.
 *
 * Summary of the SD "Physical Layer Simplified Specification", SPI mode:
 *   1. With CS high, send at least 74 clock pulses at <= 400 kHz.
 *   2. CMD0  -> card answers R1 = 0x01 (idle).          Puts the card in SPI mode.
 *   3. CMD8  (0x1AA) -> echoes 0x1AA on version 2 cards.
 *   4. ACMD41 (CMD55 then CMD41) repeated until R1 = 0x00 (card ready).
 *   5. CMD58 reads the OCR register: bit 30 (CCS) set = SDHC, uses sector numbers
 *      as addresses; clear = byte addresses.
 *   6. Single-block read CMD17 / write CMD24, 512 bytes, data token 0xFE.
 * Every command is 6 bytes: 0x40|cmd, 4 argument bytes, CRC (only checked for
 * CMD0 and CMD8 in SPI mode).
 */
#include "sd_spi.h"
#include "board.h"
#include <string.h>

/* Built only when SPI is switched on in CubeMX, so a project that does not
 * use this part yet still compiles. */
#ifdef HAL_SPI_MODULE_ENABLED

#define CMD0    0u    /* GO_IDLE_STATE */
#define CMD8    8u    /* SEND_IF_COND */
#define CMD9    9u    /* SEND_CSD */
#define CMD16   16u   /* SET_BLOCKLEN */
#define CMD17   17u   /* READ_SINGLE_BLOCK */
#define CMD24   24u   /* WRITE_BLOCK */
#define CMD41   41u   /* SD_SEND_OP_COND (application command) */
#define CMD55   55u   /* APP_CMD */
#define CMD58   58u   /* READ_OCR */

#define TOKEN_START_BLOCK 0xFEu

static sd_card_type_t s_type = SD_CARD_NONE;
static uint32_t s_sectors;

/* ---------- byte-level helpers ---------- */

static uint8_t spi_xfer(uint8_t out)
{
    uint8_t in = 0xFF;
    HAL_SPI_TransmitReceive(BOARD_SD_SPI, &out, &in, 1, BOARD_BUS_TIMEOUT_MS);
    return in;
}

static void spi_read_block(uint8_t *buf, uint16_t len)
{
    /* Send 0xFF while reading: the card needs MOSI high during data reads. */
    static uint8_t ff[512];
    static bool ff_ready = false;
    if (!ff_ready) {
        memset(ff, 0xFF, sizeof ff);
        ff_ready = true;
    }
    HAL_SPI_TransmitReceive(BOARD_SD_SPI, ff, buf, len, 100);
}

static void cs_low(void)  { BOARD_CS_LOW(BOARD_SD_CS_PORT, BOARD_SD_CS_PIN); }
static void cs_high(void)
{
    BOARD_CS_HIGH(BOARD_SD_CS_PORT, BOARD_SD_CS_PIN);
    spi_xfer(0xFF);   /* one extra byte lets the card release MISO */
}

/* Wait until the card stops pulling MISO low (busy). */
static bool wait_ready(uint32_t timeout_ms)
{
    uint32_t start = HAL_GetTick();
    do {
        if (spi_xfer(0xFF) == 0xFFu) {
            return true;
        }
    } while ((HAL_GetTick() - start) < timeout_ms);
    return false;
}

/* Send a command and return the R1 response (bit 7 clear = valid response). */
static uint8_t send_cmd(uint8_t cmd, uint32_t arg)
{
    if (cmd == CMD41) {                 /* ACMDxx = CMD55 first */
        uint8_t r = send_cmd(CMD55, 0);
        if (r > 1u) {
            return r;
        }
    }

    cs_high();
    cs_low();
    if (!wait_ready(500)) {
        return 0xFF;
    }

    uint8_t crc = 0x01u;                /* dummy CRC + stop bit */
    if (cmd == CMD0) crc = 0x95u;
    if (cmd == CMD8) crc = 0x87u;

    uint8_t frame[6] = {
        (uint8_t)(0x40u | cmd),
        (uint8_t)(arg >> 24), (uint8_t)(arg >> 16), (uint8_t)(arg >> 8), (uint8_t)arg,
        crc
    };
    HAL_SPI_Transmit(BOARD_SD_SPI, frame, sizeof frame, BOARD_BUS_TIMEOUT_MS);

    uint8_t r1 = 0xFF;
    for (int i = 0; i < 10; i++) {      /* response arrives within 8 bytes */
        r1 = spi_xfer(0xFF);
        if ((r1 & 0x80u) == 0u) {
            break;
        }
    }
    return r1;
}

static void set_prescaler(uint32_t prescaler)
{
    SPI_HandleTypeDef *h = BOARD_SD_SPI;
    h->Init.BaudRatePrescaler = prescaler;
    HAL_SPI_Init(h);   /* re-applies the settings (pins are not touched) */
}

static uint32_t read_capacity_sectors(void)
{
    uint8_t csd[16];
    if (send_cmd(CMD9, 0) != 0u) {
        cs_high();
        return 0;
    }
    uint32_t start = HAL_GetTick();
    uint8_t token;
    do {
        token = spi_xfer(0xFF);
    } while (token == 0xFFu && (HAL_GetTick() - start) < 200u);
    if (token != TOKEN_START_BLOCK) {
        cs_high();
        return 0;
    }
    spi_read_block(csd, 16);
    spi_xfer(0xFF);
    spi_xfer(0xFF);                     /* CRC, ignored */
    cs_high();

    if ((csd[0] >> 6) == 1u) {          /* CSD version 2 (SDHC/SDXC) */
        uint32_t c_size = ((uint32_t)(csd[7] & 0x3Fu) << 16) | ((uint32_t)csd[8] << 8) | csd[9];
        return (c_size + 1u) * 1024u;
    }
    /* CSD version 1 */
    uint32_t read_bl_len = csd[5] & 0x0Fu;
    uint32_t c_size = ((uint32_t)(csd[6] & 0x03u) << 10) | ((uint32_t)csd[7] << 2) | (csd[8] >> 6);
    uint32_t mult = ((csd[9] & 0x03u) << 1) | (csd[10] >> 7);
    return (uint32_t)((((uint64_t)c_size + 1u) << (mult + 2u + read_bl_len)) / 512u);
}

/* ---------- public ---------- */

bool sd_spi_init(void)
{
    uint8_t r7[4];
    s_type = SD_CARD_NONE;
    s_sectors = 0;

    set_prescaler(SPI_BAUDRATEPRESCALER_256);   /* 96 MHz / 256 = 375 kHz */

    BOARD_CS_HIGH(BOARD_SD_CS_PORT, BOARD_SD_CS_PIN);
    for (int i = 0; i < 10; i++) {
        spi_xfer(0xFF);                          /* 80 clocks with CS high */
    }

    uint8_t r1 = 0xFF;
    for (int tries = 0; tries < 10 && r1 != 0x01u; tries++) {
        r1 = send_cmd(CMD0, 0);
    }
    if (r1 != 0x01u) {
        cs_high();
        return false;                            /* no card, or wiring problem */
    }

    uint32_t start = HAL_GetTick();
    if (send_cmd(CMD8, 0x1AAu) == 0x01u) {
        for (int i = 0; i < 4; i++) r7[i] = spi_xfer(0xFF);
        if (r7[2] != 0x01u || r7[3] != 0xAAu) {
            cs_high();
            return false;                        /* card cannot run at 3.3 V */
        }
        while (send_cmd(CMD41, 1uL << 30) != 0u) {   /* HCS bit: we support SDHC */
            if ((HAL_GetTick() - start) > 1000u) {
                cs_high();
                return false;
            }
        }
        if (send_cmd(CMD58, 0) != 0u) {
            cs_high();
            return false;
        }
        for (int i = 0; i < 4; i++) r7[i] = spi_xfer(0xFF);
        s_type = (r7[0] & 0x40u) ? SD_CARD_V2_HC : SD_CARD_V2_SC;
    } else {
        while (send_cmd(CMD41, 0) != 0u) {
            if ((HAL_GetTick() - start) > 1000u) {
                cs_high();
                return false;
            }
        }
        s_type = SD_CARD_V1;
    }

    if (s_type != SD_CARD_V2_HC) {
        send_cmd(CMD16, 512u);                   /* byte-addressed cards: 512-byte blocks */
    }
    cs_high();

    /* 96 MHz / 8 = 12 MHz. If reads fail with your module, try _16 (6 MHz). */
    set_prescaler(SPI_BAUDRATEPRESCALER_8);

    s_sectors = read_capacity_sectors();
    return true;
}

sd_card_type_t sd_spi_card_type(void)
{
    return s_type;
}

uint32_t sd_spi_sector_count(void)
{
    return s_sectors;
}

bool sd_spi_read(uint8_t *buf, uint32_t sector, uint32_t count)
{
    if (s_type == SD_CARD_NONE) {
        return false;
    }
    for (uint32_t i = 0; i < count; i++) {
        uint32_t addr = (s_type == SD_CARD_V2_HC) ? sector + i : (sector + i) * 512u;
        if (send_cmd(CMD17, addr) != 0u) {
            cs_high();
            return false;
        }
        uint32_t start = HAL_GetTick();
        uint8_t token;
        do {
            token = spi_xfer(0xFF);
        } while (token == 0xFFu && (HAL_GetTick() - start) < 200u);
        if (token != TOKEN_START_BLOCK) {
            cs_high();
            return false;
        }
        spi_read_block(buf + i * 512u, 512);
        spi_xfer(0xFF);
        spi_xfer(0xFF);                          /* CRC, ignored */
        cs_high();
    }
    return true;
}

bool sd_spi_write(const uint8_t *buf, uint32_t sector, uint32_t count)
{
    if (s_type == SD_CARD_NONE) {
        return false;
    }
    for (uint32_t i = 0; i < count; i++) {
        uint32_t addr = (s_type == SD_CARD_V2_HC) ? sector + i : (sector + i) * 512u;
        if (send_cmd(CMD24, addr) != 0u) {
            cs_high();
            return false;
        }
        spi_xfer(0xFF);
        spi_xfer(TOKEN_START_BLOCK);
        HAL_SPI_Transmit(BOARD_SD_SPI, (uint8_t *)(buf + i * 512u), 512, 100);
        spi_xfer(0xFF);
        spi_xfer(0xFF);                          /* dummy CRC */
        uint8_t resp = spi_xfer(0xFF);
        if ((resp & 0x1Fu) != 0x05u) {           /* 0x05 = data accepted */
            cs_high();
            return false;
        }
        if (!wait_ready(500)) {                  /* card is busy while it programs flash */
            cs_high();
            return false;
        }
        cs_high();
    }
    return true;
}

#endif /* HAL_SPI_MODULE_ENABLED */
