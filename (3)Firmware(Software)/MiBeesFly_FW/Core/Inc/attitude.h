/**
 * attitude.h - estimates roll and pitch (and a drifting yaw) from the IMU.
 *
 * Mahony complementary filter: the gyro is integrated for fast, smooth
 * angles, and the accelerometer (which knows where "down" is) slowly pulls
 * roll and pitch back so they do not drift. Yaw has no reference yet and
 * drifts; the compass is added for that in stage 2.
 *
 * Angle signs (body frame X forward, Y right, Z down):
 *   roll  > 0 : right side down
 *   pitch > 0 : nose up
 *   yaw   > 0 : nose turned right (clockwise seen from above)
 */
#ifndef ATTITUDE_H
#define ATTITUDE_H

typedef struct {
    float q0, q1, q2, q3;        /* orientation quaternion, body -> earth */
    float roll_deg, pitch_deg, yaw_deg;
    float kp;                    /* how hard the accelerometer corrects (0.5 .. 2) */
    float ki;                    /* slowly learns gyro bias (0 .. 0.05) */
    float bias_x, bias_y, bias_z;/* integral term, rad/s */
} attitude_t;

/* Start level, or from the accelerometer reading if you pass one (m/s^2, body frame). */
void attitude_init(attitude_t *a, float ax, float ay, float az);

/* One update. gx..gz in rad/s, ax..az in m/s^2 (body frame), dt in seconds. */
void attitude_update(attitude_t *a, float gx, float gy, float gz,
                     float ax, float ay, float az, float dt);

#endif /* ATTITUDE_H */
