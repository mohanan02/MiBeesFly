/**
 * board.h - MiBeesFly V0.1 carrier: which MCU pin and peripheral does what.
 *
 * This is the ONLY file that knows how the carrier PCB is wired.
 * Every driver gets its SPI/I2C/UART handle and chip-select pin from here,
 * so if a later board revision moves a pin you change it in one place.
 *
 * Source of truth: KiCad schematic MiBeesFly_FC_V0.1 (net labels checked
 * against the Nucleo footprint pads, which are the LQFP144 pin numbers).
 *
 *   Part               Bus      Pins (MCU)                          Notes
 *   BMI323 IMU         SPI1     SCK PA5  MISO PA6  MOSI PA7          CS PD14, INT1 PD15, INT2 PF12
 *   BMP390 baro        SPI2     SCK PB10 MISO PC2  MOSI PB15         CS PF3 (NOT PF4), INT PB1
 *   microSD module     SPI4     SCK PE2  MISO PE5  MOSI PE6          CS PE4
 *   MMC5983MA mag      I2C2     SDA PF0  SCL PF1                     7-bit address 0x30
 *   GNSS compass       I2C1     SCL PB6  SDA PB9                     IST8310 0x0E or QMC5883L 0x0D
 *   GNSS receiver      UART4    MCU TX PC10 -> GNSS RX, GNSS TX -> MCU RX PC11
 *   XR1 receiver       UART5    MCU TX PB13 -> XR1 RX,  XR1 TX  -> MCU RX PB12   CRSF 420000
 *   3901-L0X flow      UART7    MCU TX PF7  -> flow RX, flow TX -> MCU RX PB3    MSP v2 115200
 *   ESC1..ESC4         TIM2_CH4 PB11, TIM3_CH1 PC6, TIM4_CH1 PD12, TIM5_CH1 PA0
 *   Debug console      USART3   PD8 / PD9 = ST-LINK virtual COM port
 */
#ifndef BOARD_H
#define BOARD_H

#include "main.h"   /* CubeMX: pulls in stm32f7xx_hal.h */

/* ---- Peripheral handles created by CubeMX (in main.c or spi.c/i2c.c/usart.c/tim.c) ----
 * Each group is only declared when that kind of peripheral is switched on in
 * CubeMX, so you can test one part at a time: a project with only SPI1 and
 * USART3 switched on still builds and runs the IMU test. */
#ifdef HAL_SPI_MODULE_ENABLED
extern SPI_HandleTypeDef  hspi1;    /* BMI323   */
extern SPI_HandleTypeDef  hspi2;    /* BMP390   */
extern SPI_HandleTypeDef  hspi4;    /* microSD  */
#endif
#ifdef HAL_I2C_MODULE_ENABLED
extern I2C_HandleTypeDef  hi2c1;    /* GNSS compass  */
extern I2C_HandleTypeDef  hi2c2;    /* MMC5983MA     */
#endif
#ifdef HAL_UART_MODULE_ENABLED
extern UART_HandleTypeDef huart3;   /* console (ST-LINK VCP) */
extern UART_HandleTypeDef huart4;   /* GNSS     */
extern UART_HandleTypeDef huart5;   /* XR1 / CRSF */
extern UART_HandleTypeDef huart7;   /* 3901-L0X */
#endif
#ifdef HAL_TIM_MODULE_ENABLED
extern TIM_HandleTypeDef  htim2;    /* ESC1 */
extern TIM_HandleTypeDef  htim3;    /* ESC2 */
extern TIM_HandleTypeDef  htim4;    /* ESC3 */
extern TIM_HandleTypeDef  htim5;    /* ESC4 */
#endif

/* ---- Which handle each part uses ---- */
#define BOARD_IMU_SPI          (&hspi1)
#define BOARD_BARO_SPI         (&hspi2)
#define BOARD_SD_SPI           (&hspi4)
#define BOARD_MAG_I2C          (&hi2c2)
#define BOARD_GPS_MAG_I2C      (&hi2c1)
#define BOARD_CONSOLE_UART     (&huart3)
#define BOARD_GNSS_UART        (&huart4)
#define BOARD_RC_UART          (&huart5)
#define BOARD_FLOW_UART        (&huart7)

/* ---- Chip-select pins (GPIO outputs, idle HIGH) ---- */
#define BOARD_IMU_CS_PORT      GPIOD
#define BOARD_IMU_CS_PIN       GPIO_PIN_14
#define BOARD_BARO_CS_PORT     GPIOF
#define BOARD_BARO_CS_PIN      GPIO_PIN_3
#define BOARD_SD_CS_PORT       GPIOE
#define BOARD_SD_CS_PIN        GPIO_PIN_4

/* ---- Interrupt pins (GPIO inputs; not needed for the first tests) ---- */
#define BOARD_IMU_INT1_PORT    GPIOD
#define BOARD_IMU_INT1_PIN     GPIO_PIN_15
#define BOARD_IMU_INT2_PORT    GPIOF
#define BOARD_IMU_INT2_PIN     GPIO_PIN_12
#define BOARD_BARO_INT_PORT    GPIOB
#define BOARD_BARO_INT_PIN     GPIO_PIN_1

/* ---- Motor outputs: timer + channel for ESC1..ESC4 ---- */
#define BOARD_ESC1_TIM         (&htim2)
#define BOARD_ESC1_CH          TIM_CHANNEL_4
#define BOARD_ESC2_TIM         (&htim3)
#define BOARD_ESC2_CH          TIM_CHANNEL_1
#define BOARD_ESC3_TIM         (&htim4)
#define BOARD_ESC3_CH          TIM_CHANNEL_1
#define BOARD_ESC4_TIM         (&htim5)
#define BOARD_ESC4_CH          TIM_CHANNEL_1

/* ---- Sensor axes -> drone body axes ----
 * Everything above the drivers uses ONE frame, the usual aerospace one:
 *   X = forward (towards the nose), Y = right, Z = down.
 * Each sensor chip has its own X/Y/Z printed on it. These macros turn sensor
 * axes (sx, sy, sz) into body axes (bx, by, bz). The defaults assume the chip's
 * X points to the nose and its Z points UP; then body Y = -sensor Y and
 * body Z = -sensor Z. Check them with the tilt tests in the guide and change
 * the signs or swap axes here if a test reads the wrong way. */
#define BOARD_IMU_TO_BODY(sx, sy, sz, bx, by, bz)     do { (bx) = (sx); (by) = -(sy); (bz) = -(sz); } while (0)
#define BOARD_MAG_TO_BODY(sx, sy, sz, bx, by, bz)     do { (bx) = (sx); (by) = -(sy); (bz) = -(sz); } while (0)
#define BOARD_GPS_MAG_TO_BODY(sx, sy, sz, bx, by, bz) do { (bx) = (sx); (by) = -(sy); (bz) = -(sz); } while (0)

/* ---- Small helpers used by every SPI driver ---- */
#define BOARD_CS_LOW(port, pin)   HAL_GPIO_WritePin((port), (pin), GPIO_PIN_RESET)
#define BOARD_CS_HIGH(port, pin)  HAL_GPIO_WritePin((port), (pin), GPIO_PIN_SET)

/* Timeout for one blocking SPI/I2C transfer, in milliseconds. */
#define BOARD_BUS_TIMEOUT_MS   10u

#endif /* BOARD_H */
