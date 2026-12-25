#include "app.h"
#include "board.h"
#include "console.h"

void app_init(void)
{
    // TODO: call console_init
    // TODO: printf the title "=== MiBeesFly firmware ===\r\n"
    console_init();
    printf("=== MiBeesFly firmware ===\r\n");
}

void app_loop(void)
{
    // TODO: printf "alive\r\n"
    // TODO: wait 1000 ms with HAL_Delay
    printf("alive\r\n");
    HAL_Delay(1000);
}