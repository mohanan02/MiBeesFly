#include "bmi323.h"
#include "board.h"

static void write_reg(uint8_t reg, uint16_t value)
{
    uint8_t tx[3] = {reg, value & 0xFF, value >> 8};   // address, low byte, high byte

    HAL_GPIO_WritePin(BOARD_IMU_CS_PORT, BOARD_IMU_CS_PIN, GPIO_PIN_RESET);
    HAL_SPI_Transmit(BOARD_IMU_SPI, tx, 3, 10);
    HAL_GPIO_WritePin(BOARD_IMU_CS_PORT, BOARD_IMU_CS_PIN, GPIO_PIN_SET);
}


bool bmi323_init(void)
{
    HAL_Delay(5);        // give the IMU time to power up

    // TODO: call bmi323_read_id() once, ignore the result (switches to SPI)
    // TODO: HAL_Delay(1)
    // TODO: call bmi323_read_id() again and save it in a uint8_t called id
    // TODO: return true if id equals 0x43, otherwise false

    bmi323_read_id();                // first read switches the IMU to SPI, ignore it
    HAL_Delay(1);

    uint8_t id = bmi323_read_id();   // second read: this is the real ID
        if (id != 0x43) 
        {
        return false;
        }

    HAL_Delay(1);
    write_reg(0x20, 0x70BB);   // accelerometer on, ±16 g, 800 readings per second
    HAL_Delay(50);             // let it start
    return true;
}


uint8_t bmi323_read_id(void)
{
    uint8_t tx[4] = {0x00 | 0x80, 0, 0, 0};
    uint8_t rx[4] = {0};

    // TODO: CS low   (HAL_GPIO_WritePin, GPIO_PIN_RESET)
    // TODO: swap 4 bytes (HAL_SPI_TransmitReceive: spi, tx, rx, 4, 10)
    // TODO: CS high  (HAL_GPIO_WritePin, GPIO_PIN_SET)
    // TODO: return the byte that holds the ID
    // CS low: "IMU, I'm talking to you"
    HAL_GPIO_WritePin(BOARD_IMU_CS_PORT, BOARD_IMU_CS_PIN, GPIO_PIN_RESET);

    // send 4 bytes and receive 4 bytes, give up after 10 ms
    HAL_SPI_TransmitReceive(BOARD_IMU_SPI, tx, rx, 4, 10);

    // CS high: "I'm done"
    HAL_GPIO_WritePin(BOARD_IMU_CS_PORT, BOARD_IMU_CS_PIN, GPIO_PIN_SET);

    return rx[2];   // bytes 0 and 1 are ignored, byte 2 is the ID
}


void bmi323_read_accel(accel_raw_t *out)
{
    uint8_t tx[8] = {0x03 | 0x80};   // start at register 3 (X), the rest are 0
    uint8_t rx[8] = {0};

    // CS low: "IMU, I'm talking to you"
    HAL_GPIO_WritePin(BOARD_IMU_CS_PORT, BOARD_IMU_CS_PIN, GPIO_PIN_RESET);

    // send 8 bytes and receive 8 bytes
    HAL_SPI_TransmitReceive(BOARD_IMU_SPI, tx, rx, 8, 10);

    // CS high: "I'm done"
    HAL_GPIO_WritePin(BOARD_IMU_CS_PORT, BOARD_IMU_CS_PIN, GPIO_PIN_SET);

    // each number arrives as 2 bytes, low byte first, so join them
    out->x = (int16_t)(rx[2] | (rx[3] << 8));
    out->y = (int16_t)(rx[4] | (rx[5] << 8));
    out->z = (int16_t)(rx[6] | (rx[7] << 8));
}