# MiBeesFly firmware: stage 1 (sensor bring-up)

C drivers and test programs for every part on the V0.1 carrier, written for
STM32CubeIDE with the STM32F7 HAL. The `Core/Inc` and `Core/Src` folders mirror
a CubeIDE project, so the files drop straight into one.

## Layout

```
Core/Inc/board.h            pins, buses, timers and sensor axes for the V0.1 carrier
Core/{Inc,Src}/console      printf() over the ST-LINK virtual COM port (USART3)
Core/{Inc,Src}/timing       microsecond clock from the DWT cycle counter
Core/{Inc,Src}/uart_rx      DMA ring-buffer receiver shared by GNSS, radio and flow
Core/{Inc,Src}/bmi323       IMU, SPI1
Core/{Inc,Src}/bmp390       barometer, SPI2
Core/{Inc,Src}/mmc5983ma    magnetometer, I2C2
Core/{Inc,Src}/gps_compass  compass in the GNSS module, I2C1 (IST8310 or QMC5883L)
Core/{Inc,Src}/gnss         GNSS NMEA parser, UART4
Core/{Inc,Src}/crsf         ExpressLRS/CRSF receiver, UART5
Core/{Inc,Src}/flow3901     3901-L0X optical flow + range (MSP v2), UART7
Core/{Inc,Src}/motors       four ESC PWM outputs, TIM2-TIM5
Core/{Inc,Src}/sd_spi       microSD block driver, SPI4
Core/{Inc,Src}/attitude     Mahony filter (roll, pitch, yaw)
Core/{Inc,Src}/bringup      one test program per part
Core/{Inc,Src}/app          app_init() / app_loop(), called from main.c
```

## Using it

You can test one part at a time. Only the code for the test you pick is
built, so your CubeMX project only needs that test's peripherals plus USART3
for the console. The table at the top of `Core/Inc/bringup.h` lists what each
test needs.

1. In CubeMX switch on USART3 (PD8/PD9, 115200) and the peripherals for the
   first test. For the IMU that is SPI1 (PA5, PA6, PA7, 8-bit data, at most
   10 Mbit/s) and PD14 as an output that starts high. Remove JP6 and JP7 on
   the Nucleo.
2. Copy `Core/Inc/*.h` and `Core/Src/*.c` into the same folders of your
   CubeIDE project. Driver files for parts you have not switched on yet can
   stay: the build leaves out code that nothing calls.
3. In `main.c` add `#include "app.h"`, call `app_init();` in
   `USER CODE BEGIN 2` and `app_loop();` in `USER CODE BEGIN 3`.
4. Tick "Use float with printf from newlib-nano" in the project's MCU settings.
5. Pick a test with `BRINGUP_TEST` in `app.h` (it starts on `BRINGUP_IMU`),
   build, flash, and open the ST-LINK COM port at 115200 baud.
6. For the next test, switch on its peripherals in CubeMX, regenerate, change
   `BRINGUP_TEST`, and build again.

Test order: IMU, attitude, I2C scan, barometer, carrier compass, GNSS compass,
GNSS, flow, radio (ESCs disconnected), SD card, then all together.

## Status

Every test compiles and links against the STM32F7 HAL with arm-none-eabi-gcc,
both in a project with every peripheral switched on and in one with only the
peripherals that test needs. The CRSF,
MSP and NMEA parsers, the attitude filter and the barometer compensation maths
were checked with host-side tests. **None of it has run on the hardware yet.**
