/**
 * console.c - sends printf() output out of USART3.
 *
 * How it works: printf() formats your text and then calls _write() to send
 * the characters somewhere. CubeIDE's syscalls.c contains a "weak" _write()
 * that does nothing useful. Defining our own _write() here replaces it.
 */
#include "console.h"
#include "board.h"

void console_init(void)
{
    /* No buffering: text is sent as soon as printf() is called. */
    setvbuf(stdout, NULL, _IONBF, 0);
}

/* Called by printf()/puts(). 'file' is 1 for stdout, 2 for stderr. */
int _write(int file, char *ptr, int len)
{
    (void)file;
    /* Blocking send. At 115200 baud one character takes about 87 us,
     * so an 80-character line costs about 7 ms. Keep prints out of fast loops. */
    HAL_UART_Transmit(BOARD_CONSOLE_UART, (uint8_t *)ptr, (uint16_t)len, 100);
    return len;
}
