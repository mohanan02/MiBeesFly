/**
 * console.h - printf() to your PC through the Nucleo's ST-LINK USB cable.
 *
 * USART3 (PD8/PD9) is wired to the ST-LINK "virtual COM port". Open it in
 * STM32CubeIDE (Window > Show View > Console > Command Shell Console > Serial Port)
 * or PuTTY/Tera Term at 115200 baud, 8N1.
 *
 * printf() of floats needs one tick box in CubeIDE:
 *   Project > Properties > C/C++ Build > Settings > MCU/MPU Settings >
 *   "Use float with printf from newlib-nano (-u _printf_float)".
 */
#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdio.h>

/* Call once after MX_USART3_UART_Init(). Turns off stdout buffering so
 * every printf() appears immediately. */
void console_init(void);

#endif /* CONSOLE_H */
