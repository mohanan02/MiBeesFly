/**
 * app.c - start-up and main loop.
 *
 * Stage 1 (now): runs one bring-up test.
 * Stage 2 (later): runs the flight loop instead (flight.c), using the same drivers.
 */
#include "app.h"
#include "board.h"
#include "console.h"
#include "timing.h"

void app_init(void)
{
    console_init();
    timing_init();

    printf("\r\n\r\n=== MiBeesFly firmware ===\r\n");
    printf("SYSCLK %lu Hz, HCLK %lu Hz\r\n",
           (unsigned long)HAL_RCC_GetSysClockFreq(), (unsigned long)HAL_RCC_GetHCLKFreq());

    bringup_init(BRINGUP_TEST);
}

void app_loop(void)
{
    bringup_loop();
}
