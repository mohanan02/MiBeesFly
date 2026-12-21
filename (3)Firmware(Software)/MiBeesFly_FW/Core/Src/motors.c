/**
 * motors.c - writes ESC pulse widths to TIM2_CH4, TIM3_CH1, TIM4_CH1, TIM5_CH1.
 */
#include "motors.h"
#include "board.h"

/* Built only when a timer is switched on in CubeMX, so a project that does not
 * use this part yet still compiles. */
#ifdef HAL_TIM_MODULE_ENABLED

typedef struct {
    TIM_HandleTypeDef *tim;
    uint32_t channel;
} motor_output_t;

static const motor_output_t s_out[MOTOR_COUNT] = {
    { BOARD_ESC1_TIM, BOARD_ESC1_CH },
    { BOARD_ESC2_TIM, BOARD_ESC2_CH },
    { BOARD_ESC3_TIM, BOARD_ESC3_CH },
    { BOARD_ESC4_TIM, BOARD_ESC4_CH },
};

void motors_init(void)
{
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        __HAL_TIM_SET_COMPARE(s_out[i].tim, s_out[i].channel, MOTOR_US_STOP);
        HAL_TIM_PWM_Start(s_out[i].tim, s_out[i].channel);
    }
}

void motors_write_us(uint8_t motor, uint16_t us)
{
    if (motor >= MOTOR_COUNT) {
        return;
    }
    if (us < MOTOR_US_STOP) us = MOTOR_US_STOP;
    if (us > MOTOR_US_MAX)  us = MOTOR_US_MAX;
    __HAL_TIM_SET_COMPARE(s_out[motor].tim, s_out[motor].channel, us);
}

void motors_stop_all(void)
{
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        __HAL_TIM_SET_COMPARE(s_out[i].tim, s_out[i].channel, MOTOR_US_STOP);
    }
}

#endif /* HAL_TIM_MODULE_ENABLED */
