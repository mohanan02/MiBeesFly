#include "console.h"
#include "board.h"

void console_init(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);  // send text immediately
}

int _write(int file, char *ptr, int len)
{
    (void)file;                        // not used
    // TODO: send len bytes from ptr with HAL_UART_Transmit()
    HAL_UART_Transmit(BOARD_CONSOLE_UART, (uint8_t *)ptr, (uint16_t)len, 100);
    return len;
}