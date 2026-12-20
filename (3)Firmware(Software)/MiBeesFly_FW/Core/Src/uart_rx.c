/**
 * uart_rx.c - DMA ring-buffer receiver.
 *
 * The DMA "counter" (NDTR) counts down from 'size' as bytes arrive and jumps
 * back to 'size' when it wraps (circular mode). So the position the DMA will
 * write next is: head = size - NDTR. Everything between our 'tail' and 'head'
 * is new data.
 */
#include "uart_rx.h"

/* If the data cache is ever switched on in CubeMX, the CPU could read a stale
 * copy of the buffer. Invalidating the cache lines fixes that. Buffers are
 * 32-byte aligned with sizes that are multiples of 32 so this is safe. */
static void invalidate_cache(uart_rx_t *rx)
{
#if defined(SCB_CCR_DC_Msk)
    if ((SCB->CCR & SCB_CCR_DC_Msk) != 0u) {
        SCB_InvalidateDCache_by_Addr((uint32_t *)rx->buf, rx->size);
    }
#else
    (void)rx;
#endif
}

static bool restart(uart_rx_t *rx)
{
    UART_HandleTypeDef *h = rx->huart;

    HAL_UART_AbortReceive(h);
    /* Clear overrun/noise/framing errors so the UART accepts data again. */
    __HAL_UART_CLEAR_FLAG(h, UART_CLEAR_OREF | UART_CLEAR_NEF | UART_CLEAR_FEF | UART_CLEAR_PEF);
    rx->tail = 0;
    rx->restarts++;
    return HAL_UART_Receive_DMA(h, rx->buf, rx->size) == HAL_OK;
}

bool uart_rx_start(uart_rx_t *rx, UART_HandleTypeDef *huart, uint8_t *buf, uint16_t size)
{
    rx->huart    = huart;
    rx->buf      = buf;
    rx->size     = size;
    rx->tail     = 0;
    rx->restarts = 0;

    if (huart->hdmarx == NULL) {
        return false;   /* no RX DMA linked to this UART in CubeMX */
    }
    bool ok = restart(rx);
    rx->restarts = 0;
    return ok;
}

static uint16_t head_index(uart_rx_t *rx)
{
    uint16_t remaining = (uint16_t)__HAL_DMA_GET_COUNTER(rx->huart->hdmarx);
    uint16_t head = (uint16_t)(rx->size - remaining);
    return (head >= rx->size) ? 0u : head;
}

uint16_t uart_rx_available(uart_rx_t *rx)
{
    uint16_t head = head_index(rx);
    return (uint16_t)((head + rx->size - rx->tail) % rx->size);
}

uint16_t uart_rx_read(uart_rx_t *rx, uint8_t *out, uint16_t max)
{
    /* If an error stopped reception (for example an overrun while the
     * debugger was paused), start it again. */
    if (rx->huart->RxState != HAL_UART_STATE_BUSY_RX) {
        restart(rx);
        return 0;
    }

    invalidate_cache(rx);

    uint16_t head = head_index(rx);
    uint16_t n = 0;
    while (rx->tail != head && n < max) {
        out[n++] = rx->buf[rx->tail];
        rx->tail++;
        if (rx->tail >= rx->size) {
            rx->tail = 0;
        }
    }
    return n;
}
