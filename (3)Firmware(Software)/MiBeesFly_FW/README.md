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

1. Make the CubeMX changes listed in the guide (SPI 8-bit data size and
   speeds, barometer CS on PF3, UART RX DMA in circular mode, USART3 on
   PD8/PD9, HSI clock at 96 MHz). Remove JP6 and JP7 on the Nucleo.
2. Copy `Core/Inc/*.h` and `Core/Src/*.c` into the same folders of your
   CubeIDE project.
3. In `main.c` add `#include "app.h"`, call `app_init();` in
   `USER CODE BEGIN 2` and `app_loop();` in `USER CODE BEGIN 3`.
4. Tick "Use float with printf from newlib-nano" in the project's MCU settings.
5. Pick a test with `BRINGUP_TEST` in `app.h`, build, flash, and open the
   ST-LINK COM port at 115200 baud.

Test order: I2C scan, IMU, attitude, barometer, carrier compass, GNSS compass,
GNSS, flow, radio (ESCs disconnected), SD card, then all together.

## Status

Compiles and links against the STM32F7 HAL with arm-none-eabi-gcc. The CRSF,
MSP and NMEA parsers, the attitude filter and the barometer compensation maths
were checked with host-side tests. **None of it has run on the hardware yet.**
