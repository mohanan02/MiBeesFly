# Firmware

The firmware is at the test stage. The only code here so far is the project I use to bring the board
up. There's no sensor, radio or flight code yet.

> **⚠️ Props off.** With this code the motors start by themselves about 3 seconds after power-up.

## The test project: `Testinng1`

[`MiBeesFly_ProgramTesting/Testinng1/`](MiBeesFly_ProgramTesting/Testinng1/) is an STM32CubeIDE project
for the NUCLEO-F767ZI.

What it does when it runs:

1. Holds all four ESC signals at 1000 µs (stopped) for 3 seconds, so the ESCs arm.
2. Sets all four to 1100 µs, which is a slow spin, and stays there.

What it sets up:

| | |
|---|---|
| Clock | 96 MHz from the STM32's internal oscillator (HSI) |
| ESC1 to ESC4 | PWM on PB11, PC6, PD12 and PA0. One timer tick is 1 µs and the signal repeats at about 400 Hz |
| BMI323 | SPI1 on PA5, PA6 and PA7 at 6 Mbit/s, chip select on PD14. Set up, but not used yet |
| Console | USART3 on PD8 and PD9 at 115200 baud, through the ST-LINK's USB port. Set up, but not used yet |

**Why the internal oscillator:** the first version used the 8 MHz clock from the ST-LINK, and the
motors only spun with USB plugged in. The internal oscillator doesn't depend on USB.

The settings are in `Testinng1.ioc`. `MiBeesFly/MiBeesFly.ioc` inside the project is an older version
with only the motors, on the ST-LINK clock.

## Build and flash

The project was made with STM32CubeMX 6.19.0 and STM32Cube FW_F7 V1.17.4. The HAL drivers are in the
repo, so there's nothing else to download.

1. In STM32CubeIDE, go to **File → Import → Existing Projects into Workspace** and choose the
   `Testinng1` folder.
2. Build the project.
3. Take the propellers off, then follow the
   [power-up order](../%285%29FullyAssemble/README.md#powering-up): board power first, then USB.
4. Click **Run** to flash it.

## What comes next

1. Print to the PC with `printf` over USART3.
2. Read the BMI323's chip ID over SPI1, then set it up and read the accelerometer and gyroscope.
3. Test the other sensors one at a time: BMP390, MMC5983MA, GNSS and its compass, 3901-L0X, microSD.
4. Read the radio channels from the XR1 on UART5.
5. Write the flight code.

The full pin list is in the [main README](../README.md#pin-and-interface-map).
