#ifndef BOARD_H
#define BOARD_H

/*
 * MiBeesFly pin list
 *
 * --- IN USE NOW ---
 * USART3  Console (USB to PC)   TX PD8    RX PD9                 115200 baud
 * SPI1    BMI323 IMU            SCK PA5   MISO PA6   MOSI PA7    CS PD14
 *
 * --- LATER: SPI ---
 * SPI2    BMP390 barometer      SCK PB10  MISO PC2   MOSI PB15   CS PF3
 * SPI4    microSD card          SCK PE2   MISO PE5   MOSI PE6    CS PE4
 *
 * --- LATER: UART ---
 * UART4   GNSS (GPS)            TX PC10   RX PC11                38400 baud
 * UART5   XR1 radio receiver    TX PB13   RX PB12                420000 baud
 * UART7   Optical flow + lidar  TX PF7    RX PB3                 115200 baud
 *
 * TX and RX are from the Nucleo's side: Nucleo TX goes to the sensor's RX.
 */

#include "main.h"

extern UART_HandleTypeDef huart3;      // created in main.c
#define BOARD_CONSOLE_UART (&huart3)

extern SPI_HandleTypeDef hspi1;        // created in main.c
#define BOARD_IMU_SPI     (&hspi1)
#define BOARD_IMU_CS_PORT IMU_CS_GPIO_Port
#define BOARD_IMU_CS_PIN  IMU_CS_Pin

#endif