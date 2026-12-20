/**
 * uart_rx.h - receive a serial stream with DMA so no byte is ever lost.
 *
 * The radio (420000 baud), GNSS and flow sensor send bytes continuously.
 * Reading them one at a time with interrupts is fragile. Instead the DMA
 * controller copies every byte into a ring buffer in the background, and
 * your code collects whatever has arrived each time round the main loop.
 *
 * CubeMX requirement for each UART that uses this:
 *   DMA Settings > Add > USARTx_RX, Mode = Circular, Data Width = Byte.
 */
#ifndef UART_RX_H
#define UART_RX_H

#include <stdbool.h>
#include <stdint.h>
#include "main.h"

typedef struct {
    UART_HandleTypeDef *huart;   /* which UART */
    uint8_t  *buf;               /* ring buffer the DMA writes into */
    uint16_t  size;              /* buffer size in bytes */
    uint16_t  tail;              /* next byte we have not read yet */
    uint32_t  restarts;          /* how many times reception was restarted after an error */
} uart_rx_t;

/* Start background reception. 'buf' must stay valid forever (make it static).
 * Returns false if the UART has no RX DMA channel configured in CubeMX. */
bool uart_rx_start(uart_rx_t *rx, UART_HandleTypeDef *huart, uint8_t *buf, uint16_t size);

/* Copy up to 'max' newly received bytes into 'out'. Returns how many were copied
 * (0 if nothing new). Call this often, at least every few milliseconds. */
uint16_t uart_rx_read(uart_rx_t *rx, uint8_t *out, uint16_t max);

/* Number of bytes waiting to be read. */
uint16_t uart_rx_available(uart_rx_t *rx);

#endif /* UART_RX_H */
