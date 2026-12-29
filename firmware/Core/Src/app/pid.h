/**
 * @file pid.h
 * @brief PID controller with a 0.0 to 1.0 output
 */

#ifndef PID_H_
#define PID_H_

#include "statuses.h"

typedef struct pid_ctrl_t
{
    float kp;       /* Output per unit of error */
    float ki;       /* Output per unit of error, per second */
    float kd;       /* Output per unit/second of measurement change */
    float dTau;     /* Derivative low pass time constant, seconds */
    float iZone;    /* The integral is cleared when the measurement is further than this below the setpoint */
    float integral; /* Integral term, in output units */
    float dMeas;    /* Filtered rate of change of the measurement */
    float lastMeas;
    bool primed; /* lastMeas is valid */
} pid_ctrl_t;

/** Clear the controller history. Gains are kept */
void pid_reset(struct pid_ctrl_t* pid);

/** Run one step. dt is the time since the last step in seconds. Returns 0.0 to 1.0 */
float pid_update(struct pid_ctrl_t* pid, float setpoint, float meas, float dt);

#endif /* PID_H_ */
