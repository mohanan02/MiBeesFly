/**
 * sd_spi.h - microSD card in SPI mode on SPI4 (CS on PE4).
 *
 * This is the low-level "block device": it reads and writes 512-byte sectors.
 * Stage 1 only checks that the card answers and that sector 0 can be read.
 * Stage 2 connects these functions to FatFs (CubeMX middleware) so the
 * blackbox logger can write files you open on your PC.
 */
#ifndef SD_SPI_H
#define SD_SPI_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    SD_CARD_NONE = 0,
    SD_CARD_V1,          /* old standard-capacity card */
    SD_CARD_V2_SC,       /* standard capacity, up to 2 GB */
    SD_CARD_V2_HC        /* SDHC/SDXC, 4 GB and up (most cards today) */
} sd_card_type_t;

/* Power-up sequence at 375 kHz, then switch SPI4 to a fast clock.
 * Returns false if no card answers. */
bool sd_spi_init(void);

sd_card_type_t sd_spi_card_type(void);

/* Card size in 512-byte sectors (0 if unknown). */
uint32_t sd_spi_sector_count(void);

/* Read/write 'count' sectors starting at 'sector'. 'buf' must hold count*512 bytes. */
bool sd_spi_read(uint8_t *buf, uint32_t sector, uint32_t count);
bool sd_spi_write(const uint8_t *buf, uint32_t sector, uint32_t count);

#endif /* SD_SPI_H */
