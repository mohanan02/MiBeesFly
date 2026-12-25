#ifndef BOARD_H
#define BOARD_H

#include "main.h"

extern UART_HandleTypeDef huart3;      // created in main.c
#define BOARD_CONSOLE_UART (&huart3)

#endif