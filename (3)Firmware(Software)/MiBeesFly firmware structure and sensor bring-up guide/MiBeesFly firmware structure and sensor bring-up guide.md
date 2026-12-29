# MiBeesFly firmware structure and sensor bring-up guide

20 Dec 2026 · @Mohamed Hanan Mohamed Tahir

## How the firmware is organised

Make one .c and one .h file for each chip on the board, plus a few small helper files. For the sensor tests that is **15 pairs of files plus one header-only file (board.h)**. For the finished flight code you add **4 more pairs** later (PID, mixer, arming and failsafe, logging). `main.c` stays almost empty: it only calls `app_init()` once and `app_loop()` forever.

The code is split into four layers. Each layer only calls the layer underneath it, never the one above. That one rule is what keeps a flight controller understandable when it grows past a few thousand lines.

1. **CubeMX-generated code** (`main.c`, `stm32f7xx_hal_msp.c`, `stm32f7xx_it.c`). Sets up the clock, pins, SPI, I2C, UART, DMA and timers. You don’t write this; CubeMX does. You add two lines to `main.c`.
2. **Helpers** (`board.h`, `console`, `timing`, `uart_rx`). Things every other file needs: which pin is which, `printf` to your PC, a microsecond clock, and a way to receive serial data without losing bytes.
3. **Drivers** (one per chip: `bmi323`, `bmp390`, `mmc5983ma`, `gps_compass`, `gnss`, `crsf`, `flow3901`, `motors`, `sd_spi`). A driver talks to its chip’s registers and hands back numbers in real units: rad/s, m/s², pascals, gauss, metres, microseconds. A driver knows nothing about flying.
4. **Application** (`bringup`, `attitude`, `app` now; `pid`, `mixer`, `flight`, `blackbox` later). This is where the drone logic lives. It reads the drivers, decides what to do, and writes the motors.

![Diagram: Each layer only calls the layer below it (firmware layers · 4 levels, calls go down only)](images/chart-2cfeefb9a008b490.png)

+ Application · decides what the drone does · Stage 1: bringup, attitude, app · Stage 2: pid, mixer, flight, blackbox
+ Drivers · one per chip, real units out · bmi323, bmp390, mmc5983ma, gps\_compass, gnss · crsf, flow3901, motors, sd\_spi
+ Helpers · shared by every driver · board.h, console, timing, uart\_rx · pins, printf, microseconds, serial DMA
+ CubeMX + HAL · generated, not edited · main.c, stm32f7xx\_hal\_msp.c, stm32f7xx\_it.c · HAL\_SPI, HAL\_I2C, HAL\_UART, HAL\_TIM
+ Application → Drivers: calls
+ Drivers → Helpers: calls
+ Helpers → CubeMX + HAL: calls

**Why a .h and a .c for each part.** The `.h` file is the part’s menu: the data types and the functions other files are allowed to call. The `.c` file is the kitchen: register addresses, private helper functions marked `static`, and the actual work. Other files only ever `#include` the `.h`. If you later swap the BMI323 for a different IMU, you rewrite `bmi323.c` and nothing else changes, because everybody else only sees `imu_sample_t` and `bmi323_read()`.

## The files to create

All of these are written and compile against the STM32F7 HAL; they are in the pull request linked at the end. Every `.h` goes in `Core/Inc`, every `.c` in `Core/Src`. STM32CubeIDE compiles anything in those two folders automatically, and CubeMX never deletes your own files when it regenerates code.

| File | Layer | What it does | Stage |
| --- | --- | --- | --- |
| `board.h` | Helper | Every pin, bus and timer the carrier uses, and how each sensor’s axes map to the drone’s axes. The only file that knows the PCB | 1 |
| `console.c/.h` | Helper | Makes `printf()` print to your PC through the ST-LINK USB cable (USART3) | 1 |
| `timing.c/.h` | Helper | Microsecond clock (`timing_micros()`) and short delays, from the CPU cycle counter | 1 |
| `uart_rx.c/.h` | Helper | Receives serial data with DMA into a ring buffer so no byte is lost. Used by GNSS, radio and flow | 1 |
| `bmi323.c/.h` | Driver | IMU on SPI1: acceleration in m/s², rotation in rad/s, temperature | 1 |
| `bmp390.c/.h` | Driver | Barometer on SPI2: pressure in Pa, temperature, height change | 1 |
| `mmc5983ma.c/.h` | Driver | Magnetometer on the carrier, I2C2: field in gauss | 1 |
| `gps_compass.c/.h` | Driver | Compass inside the GNSS module, I2C1. Detects IST8310 or QMC5883L automatically | 1 |
| `gnss.c/.h` | Driver | GNSS receiver on UART4: reads NMEA sentences (position, satellites, speed) | 1 |
| `crsf.c/.h` | Driver | XR1 receiver on UART5: 16 channels in microseconds, link quality, signal-loss detection | 1 |
| `flow3901.c/.h` | Driver | 3901-L0X on UART7: distance to the ground in mm and optical flow | 1 |
| `motors.c/.h` | Driver | The four ESC outputs: pulse width in microseconds (your working motor code, moved into its own file) | 1 |
| `sd_spi.c/.h` | Driver | microSD card on SPI4: start-up, read and write 512-byte sectors | 1 |
| `attitude.c/.h` | Application | Mahony filter: turns gyro + accelerometer into roll, pitch and yaw angles | 1 |
| `bringup.c/.h` | Application | One test program per part. You pick which one runs with a single line in `app.h` | 1 |
| `app.c/.h` | Application | The top of the program: `app_init()` and `app_loop()`, called from `main.c` | 1 |
| `pid.c/.h` | Application | One reusable PID controller (used six times: rate and angle for roll, pitch, yaw) | 2 |
| `mixer.c/.h` | Application | Turns throttle + roll/pitch/yaw commands into four motor outputs for a quad X | 2 |
| `flight.c/.h` | Application | Arming, disarming, failsafe and the 1 kHz flight loop | 2 |
| `blackbox.c/.h` | Application | Writes flight data to the SD card through FatFs, for tuning | 2 |

Stage 1 is what you need to test every sensor. Stage 2 is the flight code, which goes on top of the same drivers without changing them.

## Set up CubeMX and the Nucleo first

Start from your working motor project (Testinng1) so the four PWM timers stay exactly as they are. Three things in the current `.ioc` in the repo do not match the PCB, and two jumpers on the Nucleo will break SPI1 and UART5 if left in. Fix each one when you switch that peripheral on: a test only needs its own peripherals, and the IMU test needs just SPI1, PD14 and USART3.

**On the Nucleo board**

1. **Remove JP6 and JP7.** The Nucleo’s Ethernet chip is wired to PA7 through JP6 and to PB13 through JP7 (UM1974 table 11, “Ethernet pins”, in your repo’s [STMN32UCLEOBOARD folder](<https://github.com/mohanan02/MiBeesFly/tree/main/(1)HIghLevelDesign%26(NOTES)/STMN32UCLEOBOARD>)). PA7 is your IMU’s SPI1 MOSI and PB13 is the receiver’s UART5 TX. With the jumpers in, the Ethernet chip fights your signals and the IMU will return garbage.
2. JP3 on E5V, and power up from E5V before plugging in USB, as your README already says (UM1974 section 7.4.2).

**In CubeMX**

| Setting | Where | Value | Why |
| --- | --- | --- | --- |
| Clock source | Clock Configuration tab | PLL source **HSI**, HCLK **96 MHz**, APB1 timer clock 96 MHz | HSE bypass takes its clock from the ST-LINK chip. HSI is inside the STM32 and always runs. Keeping 96 MHz means your motor timer settings stay correct |
| SPI1 (IMU) | Connectivity > SPI1 | Full-Duplex Master, Hardware NSS **Disable**, Data Size **8 Bits**, MSB first, CPOL Low, CPHA 1 Edge, Prescaler so Baud Rate is **6 Mbit/s** (16 at 96 MHz) | The F7 default data size is 4 bits, which silently breaks every transfer. BMI323 maximum is 10 MHz; the `.ioc` has 48 Mbit/s |
| SPI2 (barometer) | Connectivity > SPI2 | Same as SPI1, Baud Rate about **6 Mbit/s** (Prescaler 8 at 48 MHz) | BMP390 maximum is 10 MHz; the `.ioc` has 24 Mbit/s |
| SPI4 (SD card) | Connectivity > SPI4 | Same as SPI1, Prescaler **256** | Cards must start below 400 kHz. The driver speeds it up to 12 MHz once the card is ready |
| Chip selects | Pinout view, click the pin | **PD14**, **PF3**, **PE4** as GPIO\_Output, Output level **High**, speed High. Labels IMU\_CS, BARO\_CS, SD\_CS | The `.ioc` has the barometer CS on **PF4**, but the PCB routes it to **PF3**. Delete PF4. CS must idle high or the chips listen all the time |
| Interrupt pins | Pinout view | **PD15**, **PF12**, **PB1** as GPIO\_Input (IMU\_INT1, IMU\_INT2, BARO\_INT) | Not used yet, but this stops them floating. PD15 and PF12 are missing from the `.ioc` |
| I2C4 | Connectivity > I2C4 | **Disable** | Enabled on PF14/PF15 in the `.ioc`, but nothing on the PCB uses it |
| I2C1, I2C2 | Connectivity | I2C, Standard Mode 100 kHz | Start slow; change to Fast Mode 400 kHz once both compasses work |
| UART4 (GNSS) | Connectivity > UART4 | Asynchronous, **38400**, 8N1. DMA Settings: Add **UART4\_RX**, Mode **Circular**, Byte | The M10 module’s factory baud rate |
| UART5 (radio) | Connectivity > UART5 | Asynchronous, **420000**, 8N1. DMA: **UART5\_RX** Circular | CRSF speed |
| UART7 (flow) | Connectivity > UART7 | Asynchronous, **115200**, 8N1. DMA: **UART7\_RX** Circular | The 3901-L0X’s MSP speed |
| USART3 (console) | Connectivity > USART3 | Asynchronous, 115200, 8N1, then click **PD8** = USART3\_TX and **PD9** = USART3\_RX | PD8/PD9 go to the ST-LINK USB serial port. CubeMX may first put USART3 on PB10/PB11, which are your SPI2 clock and ESC1 |
| TIM2-TIM5 | Timers | Unchanged from your motor test: Prescaler 95, Period 2499, PWM on the ESC channels | 1 count = 1 µs, 400 Hz |
| Data cache | System Core > CORTEX\_M7 | CPU DCache **Disabled** (the default) | Keeps DMA simple. The `uart_rx` code still works if you turn it on later |

**In STM32CubeIDE** (not CubeMX): Project > Properties > C/C++ Build > Settings > MCU/MPU Settings > tick **“Use float with printf from newlib-nano”**. Without it every `%f` prints nothing.

## How every driver is built

Every sensor driver has the same four parts: a header with a data struct and two functions, two private register helpers, an `init()` that proves the chip is there, and a `read()` that returns real units. Once you understand one, you understand all nine. Here is the barometer, cut down.

**The header (`bmp390.h`) is the promise to the rest of the program:**

```c
#ifndef BMP390_H          // "include guard": stops the file being pasted in twice
#define BMP390_H

#include <stdbool.h>

typedef struct {
    float pressure_pa;    // units are in the name, so nobody guesses
    float temp_c;
} bmp390_sample_t;

bool bmp390_init(void);                    // true = chip found and running
bool bmp390_read(bmp390_sample_t *out);    // true = 'out' holds fresh data

#endif
```

**The `.c` file starts with two private helpers.** `static` means “only this file can call it”. Every SPI chip on your board follows the same recipe: pull CS low, send the register address, clock the bytes, pull CS high.

```c
static bool read_regs(uint8_t reg, uint8_t *out, uint8_t len)
{
    uint8_t tx[26] = {0}, rx[26];
    tx[0] = reg | 0x80;                       // bit 7 set = read
    BOARD_CS_LOW(BOARD_BARO_CS_PORT, BOARD_BARO_CS_PIN);
    HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(BOARD_BARO_SPI, tx, rx, len + 2, 10);
    BOARD_CS_HIGH(BOARD_BARO_CS_PORT, BOARD_BARO_CS_PIN);
    memcpy(out, &rx[2], len);                 // skip the address byte and one dummy byte
    return st == HAL_OK;
}
```

The I2C drivers are simpler still, because the HAL has `HAL_I2C_Mem_Read()` and `HAL_I2C_Mem_Write()` that do the address and register for you.

**`init()` follows the same five steps for every chip:**

1. Read the ID register and compare it with the datasheet value (BMI323 0x43, BMP390 0x60, MMC5983MA 0x30). This is the single most useful test you have: a correct ID proves power, wiring, CS, SPI mode and clock speed all at once.
2. Soft-reset the chip so it starts from known settings.
3. Read anything stored in the chip at the factory (the BMP390 has 21 bytes of calibration).
4. Write the configuration registers: range, output rate, filtering, then “start measuring” last.
5. Read the error register to confirm the chip accepted the settings. Return `true` or `false`.

**`read()` does three things:** burst-read all the data registers in one transfer (so X, Y and Z come from the same moment), convert raw counts to real units using the datasheet scale factor, and rotate from the chip’s axes to the drone’s axes with the macro from `board.h`.

**Why return `bool` instead of printing errors inside the driver.** The driver doesn’t know whether it is running on the bench or in the air. In a bring-up test you print the failure; in flight you count failures and switch to a fallback. Keeping the decision out of the driver lets the same file serve both.

**The three serial drivers (GNSS, radio, flow) are different on purpose.** Those devices talk continuously, so instead of `read()` they have `update()`, which you call every loop. It collects whatever bytes the DMA has stored since last time and feeds them to a small “state machine” that recognises the start of a message, collects its length, checks its checksum and only then copies the values out. A message with a bad checksum is counted and thrown away, never used.

## Test the IMU first, step by step

The IMU test needs only three things switched on in CubeMX: SPI1, pin PD14 and USART3. So you can add it to your working motor project and run it today. Every later test works the same way: switch on only that part’s peripherals (the table at the top of [bringup.h](https://github.com/mohanan02/MiBeesFly/blob/claude/project-thread-95vgpo/%283%29Firmware%28Software%29/MiBeesFly_FW/Core/Inc/bringup.h) lists them), change one line in `app.h`, build and flash.

### Connect the IMU

On the carrier PCB, plug the BMI323 shuttle board into its socket and the wiring is done. Without the PCB, wire the shuttle board to the Nucleo with jumper leads:

| Shuttle board pin | Signal | Nucleo pin | Where on the Nucleo |
| --- | --- | --- | --- |
| P2 pin 1 | CS (chip select) | PD14 | CN7 pin 16 (D10) |
| P2 pin 2 | SCK (clock) | PA5 | CN7 pin 10 (D13) |
| P2 pin 3 | SDO (data out of the IMU) | PA6, SPI1 MISO | CN7 pin 12 (D12) |
| P2 pin 4 | SDI (data into the IMU) | PA7, SPI1 MOSI | CN7 pin 14 (D11) |
| P1 pin 1 | VDD | 3V3 | CN8 pin 7 |
| P1 pin 2 | VDDIO | 3V3 | CN8 pin 7 |
| P1 pin 3 | GND | GND | CN8 pin 11 |
| P1 pin 6, optional | INT1 | PD15 | CN7 pin 18 (D9) |
| P1 pin 7, optional | INT2 | PF12 | CN7 pin 20 (D8) |

Use 3.3 V only, never 5 V. The shuttle board pins are 1.27 mm apart, half the usual spacing, so use 1.27 mm female leads or solder thin wires, and keep them under 15 cm. Take **JP6** off the Nucleo: it joins PA7 to the Ethernet chip, which stops MOSI reaching the IMU. If a battery is connected, take the propellers off.

### Switch on SPI1, PD14 and USART3 in CubeMX

Open the `.ioc` of your Testinng1 project. Leave TIM2 to TIM5 and the clock settings as they are.

1. **USART3** (Connectivity > USART3): Mode Asynchronous, Baud Rate 115200, Word Length 8 Bits, Parity None, Stop Bits 1. In the chip picture the USART3 pins must be **PD8** (TX) and **PD9** (RX). If CubeMX put them on PB10 and PB11, click PD8 and pick USART3\_TX, then click PD9 and pick USART3\_RX. A project made from the Nucleo board template already has this.
2. **SPI1** (Connectivity > SPI1): Mode Full-Duplex Master, Hardware NSS Signal Disable. In Parameter Settings set Data Size **8 Bits** (the F7 starts at 4 Bits, which breaks every transfer), First Bit MSB First, CPOL Low, CPHA 1 Edge. Then change Prescaler until the Baud Rate line under it shows between 3 and 10 Mbits/s. With a 96 MHz clock, prescaler 16 gives 6 Mbits/s.
3. Check the SPI1 pins in the chip picture: **PA5** SCK, **PA6** MISO, **PA7** MOSI. If MOSI shows on PB5, click PA7 and pick SPI1\_MOSI.
4. **PD14**, the IMU chip select: click it in the chip picture and pick GPIO\_Output. Then in System Core > GPIO > PD14 set GPIO output level **High**, Output Push Pull, No pull-up and no pull-down, Maximum output speed High, User Label IMU\_CS. The IMU only listens while this pin is low, so it must start high.
5. Optional: set **PD15** and **PF12** to GPIO\_Input. They are the IMU interrupt pins; nothing uses them yet.
6. Save the `.ioc` and generate the code the same way you did for the motor test. Code you wrote between `USER CODE BEGIN` and `USER CODE END` comments is kept.

### Add the files and call them from main.c

1. In GitHub Desktop, choose branch `claude/project-thread-95vgpo` from the Current Branch menu and pull. The files are in `(3)Firmware(Software)/MiBeesFly_FW/Core` inside your MiBeesFly folder.
2. Copy every `.h` from `Core/Inc` into Testinng1’s `Core/Inc`, and every `.c` from `Core/Src` into its `Core/Src`. In CubeIDE, right-click the project and choose **Refresh**. Files for the other sensors can stay: the build leaves out code that nothing calls.
3. In `main.c` add these three lines. `USER CODE BEGIN 2` comes after all the `MX_..._Init()` calls.
4. Remove your motor test code from `main.c` (the `HAL_TIM_PWM_Start` calls and anything in `while (1)` that sets pulse widths), so no ESC gets pulses during sensor tests. Keep a copy of it somewhere.
5. Project > Properties > C/C++ Build > Settings > Tool Settings > MCU Settings: tick **Use float with printf from newlib-nano (-u \_printf\_float)**. Without it every number prints blank.
6. `app.h` already says `#define BRINGUP_TEST BRINGUP_IMU`. Build with the hammer icon, then press Run to flash the board.

```c
/* USER CODE BEGIN Includes */
#include "app.h"
/* USER CODE END Includes */
...
/* USER CODE BEGIN 2 */
app_init();
/* USER CODE END 2 */
while (1)
{
    /* USER CODE BEGIN 3 */
    app_loop();
}
```

If the build says `multiple definition of '_write'`, your project already has its own printf code (a `_write` or `__io_putchar` function in `main.c`): delete yours, because `console.c` replaces it. If it says `undefined reference to 'hspi2'` or another handle, delete that sensor’s `.c` file from the project until you reach its test.

### Read the output

Open a serial terminal such as PuTTY or Tera Term on the ST-LINK port at 115200 baud. Windows Device Manager lists it under Ports as “STMicroelectronics STLink Virtual COM Port (COM…)”. Press the black RESET button on the Nucleo. You should see lines like these, with a new `acc` line 10 times a second:

```text
=== MiBeesFly firmware ===
SYSCLK 96000000 Hz, HCLK 96000000 Hz
BMI323 init OK, chip id 0x43 (expect 0x43), ERR_REG 0x0000 (expect 0x0000)
acc    0.03   -0.06   -9.79 m/s2 | 9.79|  gyro     0.2    -0.1     0.0 deg/s  25.1 C
```

### Check every axis

Hold the board the way it sits in the drone, with the front of the carrier as the nose, and do each movement:

| Do this | Correct reading |
| --- | --- |
| Lie it flat and still | acc about 0, 0, -9.81; total between 9.5 and 10.1; gyro within ±1 deg/s; temperature near room temperature |
| Tilt the nose up | acc X goes positive |
| Tilt the right side down | acc Y goes negative |
| Turn it upside down | acc Z reads about +9.81 |
| Roll right (right side going down) | gyro X positive while it moves |
| Pitch the nose up | gyro Y positive while it moves |
| Turn the nose right, seen from above | gyro Z positive while it moves |

If an axis is wrong, fix it in `board.h`, not in the driver. The `BOARD_IMU_TO_BODY` line says `(bx) = (sx); (by) = -(sy); (bz) = -(sz);`, meaning body X is sensor X, body Y is minus sensor Y and body Z is minus sensor Z. If tilting the nose up makes X negative, change `(bx) = (sx)` to `(bx) = -(sx)`. If tilting the nose up moves Y instead of X, the chip is turned 90° on the board, so swap them, for example `(bx) = (sy); (by) = (sx);`. The accelerometer and gyro go through the same line, so once all four accelerometer checks pass the gyro checks should pass too.

### If something is wrong

| What you see | What to check, most likely first |
| --- | --- |
| Nothing in the terminal | Wrong COM port or not 115200; USART3 not on PD8/PD9; `app_init()` missing from `main.c` |
| Garbled characters | Terminal not set to 115200 |
| Lines appear but the numbers are blank | “Use float with printf” not ticked |
| `init FAIL, chip id 0x00` or `0xFF` | The IMU is not answering: JP6 still on; 3.3 V and GND at the shuttle board; SDO to PA6 and SDI to PA7, not swapped; CS on PD14 starting High; SPI1 Data Size 8 Bits; Baud Rate under 10 Mbits/s |
| `chip id 0x43` but `init FAIL` or `ERR_REG` not `0x0000` | The IMU answers but refused the settings: send me the lines |
| `IMU read failed` lines | A transfer timed out: check the leads are firm and short |
| Total far from 9.81, such as 4.9 or 19.6 | Send me the lines |

### After the IMU

When every check passes, change `app.h` to `BRINGUP_ATTITUDE`, build, flash and check it as in step 3 below; it uses the same CubeMX setup. Then the barometer: switch on SPI2 and PF3, change `app.h` to `BRINGUP_BARO`, and carry on down the steps.

## Test each sensor, one at a time

After the IMU, test one part per build in this order: change one line in `app.h`, build, flash, and watch the serial terminal. Each test starts only the part it tests, so a failure points at exactly one thing. You don’t have to wait for the PCB: every sensor is a module, so you can connect it to the same Nucleo pins with jumper leads now.

```c
// app.h - the only line you change between tests
#define BRINGUP_TEST   BRINGUP_IMU
```

### Step 0: console and the two lines in main.c

In `main.c`, inside the CubeMX comment blocks so regeneration keeps them:

```c
/* USER CODE BEGIN Includes */
#include "app.h"
/* USER CODE END Includes */
...
/* USER CODE BEGIN 2 */
app_init();
/* USER CODE END 2 */
while (1)
{
    /* USER CODE BEGIN 3 */
    app_loop();
}
```

Open the ST-LINK serial port at 115200 baud (Windows shows it as “STMicroelectronics STLink Virtual COM Port” in Device Manager). **Pass:** `=== MiBeesFly firmware ===` and `SYSCLK 96000000 Hz`. **If nothing appears:** USART3 is not on PD8/PD9, or the terminal is on the wrong COM port.

### Step 1: I2C scan (`BRINGUP_I2C_SCAN`)

Lists every chip that answers on each I2C bus, every 3 seconds. **Pass:** I2C2 shows `0x30` (MMC5983MA). I2C1 shows `0x0E` or `0x0C` (IST8310) or `0x0D` (QMC5883L); this tells you which compass is inside your GNSS module, because your README says IST8310 but the datasheet file in the repo is for the BE-880Q with a QMC5883L. **If a bus shows nothing:** check 5 V and GND at the module, SDA and SCL not swapped, and that the module has pull-up resistors.

### Step 2: IMU (`BRINGUP_IMU`)

**Pass:** `chip id 0x43`, `ERR_REG 0x0000`. Flat and still, the accelerometer reads about `0, 0, -9.81` and the total `|9.81|`; gyro rates stay within about ±1 deg/s. Then check every axis by hand:

- Nose up: accel X goes positive. Right side down: accel Y goes negative. Upside down: accel Z reads +9.81.
- Roll right: gyro X positive. Pitch nose up: gyro Y positive. Turn the nose right (clockwise from above): gyro Z positive.

If an axis reads the wrong way, change `BOARD_IMU_TO_BODY` in `board.h` (flip a sign or swap two axes) until all six checks pass. **If the chip ID is 0x00 or 0xFF:** SPI1 data size not 8 bits, JP6 still on, CS (PD14) not idling high, SPI clock above 10 MHz, or MISO/MOSI swapped.

### Step 3: attitude (`BRINGUP_ATTITUDE`)

Runs the IMU and the Mahony filter at 1000 Hz and prints the angles. **Pass:** flat reads roll and pitch within about 1°; tilt the right side down 30° and roll reads about +30; nose up gives positive pitch. Yaw drifts slowly, which is expected until the compass is added. `loops/100ms` should be close to 100; it reads a little lower and `worst dt` is several thousand µs only because printing a line takes about 7 ms. In flight code nothing prints inside the loop.

### Step 4: barometer (`BRINGUP_BARO`)

**Pass:** `chip id 0x60`. Pressure is a sensible local value (about 101 300 Pa at sea level, lower higher up and in bad weather), temperature is near room temperature, and `height` starts at 0 and wanders by roughly 0.1 m. Lift the board 1 m and height should rise by about 1 m. **If the chip ID is wrong:** CS must be PF3 (not PF4), SPI2 at 8 bits and at most 10 MHz.

### Step 5: carrier compass (`BRINGUP_MAG`)

**Pass:** `product id 0x30`. The total field `|...|` is 0.25 to 0.65 gauss depending on where you live, and stays roughly constant as you rotate the board in every direction. With the board level, turning it clockwise makes the heading increase. It will not point at true north yet: steel, the battery and motor wires bend the field, and that is removed by calibration in stage 2. Keep the board away from tools and magnets while testing.

### Step 6: GNSS compass (`BRINGUP_GPS_COMPASS`)

Same checks as step 5. The first line names the chip it found. On the finished drone this compass sits on the mast away from the power wiring, so it is usually the better heading source in flight.

### Step 7: GNSS (`BRINGUP_GNSS`)

Prints once per second. **Pass indoors:** `bytes` and `ok` keep rising and `bad` stays 0 (fix 0 is normal indoors). **Pass outdoors with open sky:** a fix within about 30 s from cold, 6 or more satellites, `hdop` under 2. **If bytes stay 0:** GNSS TX must go to PC11, and the module needs 5 V. **If only `bad` rises:** wrong baud rate; try 9600 or 115200 in UART4.

### Step 8: optical flow and range (`BRINGUP_FLOW`)

**Pass:** both message counters rise. Pointed at the floor from 50 cm, range reads about 500 mm; beyond 2 m it reads negative (out of range). Sliding the board over a patterned floor changes flow X and Y, with quality above about 100 in good light. **If bytes stay 0:** on the JST connector J1, pin 3 must be the sensor’s TX and pin 4 its RX; check your cable against the Matek pinout.

### Step 9: radio (`BRINGUP_RADIO`), ESCs disconnected

This is the M5 test from your README. **Pass:** `frames` rises and the line shows `link ok`. Right stick left/right moves R between about 988 and 2012 with 1500 centred; the same for P, T and Y. CH5 jumps between about 988 and 2012 when you flip the arm switch. LQ reads near 100%. Switch the Pocket off: within a quarter of a second the line shows `FAILSAFE`. **If bytes rise but frames stay 0:** CRC errors mean the wrong baud rate. **If bytes stay 0:** XR1 TX to PB12, JP7 removed, XR1 bound (solid LED).

### Step 10: SD card (`BRINGUP_SD`)

Format the card as FAT32 on your PC first. **Pass:** `SD init OK`, type 3 (SDHC) and the right size in MB, then `Read sector 0 OK` ending in `0x55 0xAA`, the signature every formatted card has. **If init fails:** card inserted, 5 V on the module, SPI4 prescaler 256. **If init works but reads fail:** in `sd_spi.c` change `SPI_BAUDRATEPRESCALER_8` to `_16` to slow the fast clock down.

### Step 11: everything together (`BRINGUP_ALL`)

Starts every part and prints one status line twice a second. Leave it running for 10 minutes. **Pass:** no `--` or `LOST`, and none of the error counters keep climbing. Only then move on to flight code.

## From sensor tests to flight code

The flight code adds four file pairs (`pid`, `mixer`, `flight`, `blackbox`) on top of the drivers you have just tested, and `app_loop()` calls `flight_loop()` instead of `bringup_loop()`. Nothing in the drivers changes. Write stage 2 only after step 11 passes, because the controller is only as good as the numbers coming into it.

### The 1 kHz loop

One pass of the loop runs every 1000 µs, timed with `timing_micros()` exactly like the attitude test. Later you can trigger it from the BMI323’s data-ready pin (INT1 on PD15) instead. Each pass does the same work in the same order:

1. Read the IMU (gyro and accelerometer).
2. Update the attitude filter, giving roll, pitch and yaw.
3. Read new radio frames and check for failsafe.
4. Run the arming state machine.
5. **Angle controller (outer loop):** stick position becomes a target angle (for example ±30°), and the angle error becomes a target rotation rate.
6. **Rate controller (inner loop):** one PID per axis turns the rate error (target minus gyro) into a roll, pitch and yaw command.
7. **Mixer:** throttle plus the three commands become four motor values.
8. Write the motors, or `motors_stop_all()` if disarmed.

Slower jobs run every Nth pass: barometer and compasses every 20 passes (50 Hz), GNSS and flow whenever `update()` has new data, and the log every 2 to 10 passes. Nothing in the loop prints to the console.

![Diagram: Every millisecond: sensors in, motor commands out (one pass of the flight loop · cascaded angle and rate control)](images/chart-391fbd4f6efbf702.png)

+ Radio · XR1, CRSF
+ Arming · and failsafe
+ IMU · gyro + accel
+ Attitude · angles
+ Angle loop · target rates
+ Rate loop · PID per axis
+ Mixer · quad X
+ Motors · ESC1 to ESC4
+ IMU → Attitude
+ Attitude → Angle loop
+ Angle loop → Rate loop
+ Rate loop → Mixer
+ Mixer → Motors
+ Radio → Angle loop: sticks set the target angle
+ Radio → Arming: CH5 arm switch, signal loss
+ Arming → Motors: motors off when disarmed
+ IMU → Rate loop: gyro rates go straight to the rate loop

The angle loop is slow and gentle; the rate loop underneath it reacts to the gyro every millisecond, which is what actually keeps the quad stable.

### The mixer for a quad X

Each motor gets: throttle + roll × R + pitch × P + yaw × Y, using these signs. Diagonal motors spin the same way; which pair spins clockwise is your choice, but the yaw column must match it.

| Motor position | Spins (seen from above) | R (roll right) | P (nose up) | Y (nose right) |
| --- | --- | --- | --- | --- |
| Front right | Anticlockwise | −1 | +1 | +1 |
| Rear right | Clockwise | −1 | −1 | −1 |
| Rear left | Anticlockwise | +1 | −1 | +1 |
| Front left | Clockwise | +1 | +1 | −1 |

The yaw sign comes from reaction torque: speeding up the anticlockwise motors twists the frame clockwise, which turns the nose right.

### PID controller

`pid.c` holds one small struct (gains, integral, previous measurement) and one function `pid_update(pid, target, measured, dt)`. Three details make the difference between a flying and a crashing quad: take the derivative of the *measurement* rather than the error (so stick moves don’t cause spikes), low-pass filter that derivative, and clamp the integral and reset it to zero while disarmed or at zero throttle. Tune on a tethered rig with I and D at zero first: raise rate P until the quad oscillates quickly, halve it, then add D, then a small I.

### Arming and failsafe rules

These protect you, so `flight.c` checks them every pass:

- **Arm** only when CH5 is high, throttle is below about 1050 µs, the radio is not in failsafe, the IMU reads correctly, and the frame is within about 25° of level.
- **Disarm immediately** when CH5 goes low, the radio has been lost for 250 ms (`crsf_failsafe()`), or the tilt passes about 60° (a crash).
- While disarmed, motors are always `motors_stop_all()`.

### Bench checks before the propellers go on

With propellers removed: confirm each ESC header drives the motor you expect, and that each spins in the direction in the mixer table. Arm with throttle slightly up and tilt the frame by hand: the motors on the low side must speed up. Switch the transmitter off and confirm the motors stop within a quarter of a second. Then measure current and thrust for one motor with its 11×4.7 prop on a test stand, as the README’s open items say.

### After a stable hover

Altitude hold blends the barometer with the vertical accelerometer, and uses the 3901-L0X range below 2 m. For position hold, switch the GNSS to the binary UBX NAV-PVT message at 5 to 10 Hz outdoors, and use optical flow with range indoors. Both need the compass calibrated (rotate the drone through every orientation and record the minimum and maximum of each axis).

## Getting the code into STM32CubeIDE

The code is in [pull request 35](https://github.com/mohanan02/MiBeesFly/pull/35), in `(3)Firmware(Software)/MiBeesFly_FW/Core`. It compiles and links against the STM32F7 HAL, and the radio, flow and GNSS parsers, the attitude filter and the barometer maths pass tests on a PC. It has not run on your board yet, so expect to fix small things as you go through the steps above.

1. Merge the pull request (or download the branch), then pull it in GitHub Desktop.
2. In CubeMX, switch on the peripherals for the test you are about to run (for the IMU: SPI1, PD14 and USART3) and press **Generate Code**.
3. Copy every `.h` from `MiBeesFly_FW/Core/Inc` into your project’s `Core/Inc`, and every `.c` from `MiBeesFly_FW/Core/Src` into its `Core/Src`. In CubeIDE, right-click the project and choose **Refresh** so it sees them.
4. Move your motor test code out of `main.c`’s `while (1)` loop, so nothing drives the ESCs during sensor tests. Add the three `app` lines from step 0.
5. Tick “Use float with printf from newlib-nano”, build, flash, and start at step 0.

When you edit a driver, edit it in the repo copy and copy it across again, or (better, once it all works) move the whole CubeIDE project into `MiBeesFly_FW` so there is only one copy and Git tracks every change.
