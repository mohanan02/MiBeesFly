#include "app.h"
#include "board.h"
#include "console.h"
#include "bmi323.h"

void app_init(void)
{
    // TODO: call console_init
    // TODO: printf the title "=== MiBeesFly firmware ===\r\n"
    console_init();
    printf("=== MiBeesFly firmware ===\r\n");

    if (bmi323_init()) {
    printf("IMU OK\r\n");
} else {
    printf("IMU NOT FOUND\r\n");
}

}

void app_loop(void)
{
    accel_raw_t a;

    bmi323_read_accel(&a);
    printf("x=%d  y=%d  z=%d\r\n", a.x, a.y, a.z);
    HAL_Delay(200);
}