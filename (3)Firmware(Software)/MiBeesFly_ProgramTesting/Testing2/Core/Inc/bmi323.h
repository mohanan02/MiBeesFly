#ifndef BMI323_H
#define BMI323_H

#include <stdbool.h>       // gives you true / false
#include <stdint.h>

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} accel_raw_t;

uint8_t bmi323_read_id(void);
bool bmi323_init(void);    // true = IMU found
void bmi323_read_accel(accel_raw_t *out);

#endif