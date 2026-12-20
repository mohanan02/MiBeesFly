/**
 * attitude.c - Mahony filter (after Sebastian Madgwick's open-source MahonyAHRS).
 *
 * Accelerometer note: at rest it measures the push of the table holding the
 * board UP, so in a Z-down frame a level board reads az = -9.81. The
 * direction of gravity ("down") is therefore MINUS the accelerometer vector.
 */
#include "attitude.h"
#include <math.h>

#define RAD_TO_DEG 57.29577951f
#define GRAVITY    9.80665f

static void update_euler(attitude_t *a)
{
    float q0 = a->q0, q1 = a->q1, q2 = a->q2, q3 = a->q3;
    a->roll_deg  = atan2f(2.0f * (q0 * q1 + q2 * q3), 1.0f - 2.0f * (q1 * q1 + q2 * q2)) * RAD_TO_DEG;
    float s = 2.0f * (q0 * q2 - q1 * q3);
    if (s > 1.0f) s = 1.0f;
    if (s < -1.0f) s = -1.0f;
    a->pitch_deg = asinf(s) * RAD_TO_DEG;
    a->yaw_deg   = atan2f(2.0f * (q0 * q3 + q1 * q2), 1.0f - 2.0f * (q2 * q2 + q3 * q3)) * RAD_TO_DEG;
}

void attitude_init(attitude_t *a, float ax, float ay, float az)
{
    a->kp = 1.0f;
    a->ki = 0.0f;
    a->bias_x = a->bias_y = a->bias_z = 0.0f;

    /* Roll and pitch from the accelerometer, yaw = 0. */
    float roll = 0.0f, pitch = 0.0f;
    float norm = sqrtf(ax * ax + ay * ay + az * az);
    if (norm > 0.5f * GRAVITY) {
        roll  = atan2f(-ay, -az);
        pitch = atan2f(ax, sqrtf(ay * ay + az * az));
    }
    float cr = cosf(roll * 0.5f),  sr = sinf(roll * 0.5f);
    float cp = cosf(pitch * 0.5f), sp = sinf(pitch * 0.5f);
    a->q0 = cr * cp;
    a->q1 = sr * cp;
    a->q2 = cr * sp;
    a->q3 = -sr * sp;
    update_euler(a);
}

void attitude_update(attitude_t *a, float gx, float gy, float gz,
                     float ax, float ay, float az, float dt)
{
    float q0 = a->q0, q1 = a->q1, q2 = a->q2, q3 = a->q3;

    /* Measured "down" direction = -accelerometer. Only trust it when the
     * total acceleration is close to 1 g (not during hard manoeuvres). */
    float dx = -ax, dy = -ay, dz = -az;
    float norm = sqrtf(dx * dx + dy * dy + dz * dz);
    if (norm > 0.8f * GRAVITY && norm < 1.2f * GRAVITY) {
        dx /= norm; dy /= norm; dz /= norm;

        /* "Down" predicted by the current estimate (third row of the rotation matrix). */
        float vx = 2.0f * (q1 * q3 - q0 * q2);
        float vy = 2.0f * (q0 * q1 + q2 * q3);
        float vz = q0 * q0 - q1 * q1 - q2 * q2 + q3 * q3;

        /* Error = cross product of measured and predicted directions. */
        float ex = dy * vz - dz * vy;
        float ey = dz * vx - dx * vz;
        float ez = dx * vy - dy * vx;

        if (a->ki > 0.0f) {
            a->bias_x += a->ki * ex * dt;
            a->bias_y += a->ki * ey * dt;
            a->bias_z += a->ki * ez * dt;
        }
        gx += a->kp * ex + a->bias_x;
        gy += a->kp * ey + a->bias_y;
        gz += a->kp * ez + a->bias_z;
    }

    /* Integrate the rate of change of the quaternion: q_dot = 0.5 * q x omega */
    gx *= 0.5f * dt;
    gy *= 0.5f * dt;
    gz *= 0.5f * dt;
    float qa = q0, qb = q1, qc = q2;
    q0 += -qb * gx - qc * gy - q3 * gz;
    q1 +=  qa * gx + qc * gz - q3 * gy;
    q2 +=  qa * gy - qb * gz + q3 * gx;
    q3 +=  qa * gz + qb * gy - qc * gx;

    norm = sqrtf(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
    a->q0 = q0 / norm;
    a->q1 = q1 / norm;
    a->q2 = q2 / norm;
    a->q3 = q3 / norm;
    update_euler(a);
}
