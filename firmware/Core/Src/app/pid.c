/**
 * @file pid.c
 * @brief PID controller with a 0.0 to 1.0 output
 */

#include "pid.h"

static float clamp01(float x)
{
    return (x < 0.0f) ? 0.0f : (x > 1.0f) ? 1.0f : x;
}

void pid_reset(struct pid_ctrl_t* pid)
{
    pid->integral = 0.0f;
    pid->dMeas    = 0.0f;
    pid->lastMeas = 0.0f;
    pid->primed   = false;
}

float pid_update(struct pid_ctrl_t* pid, float setpoint, float meas, float dt)
{
    float error = setpoint - meas;

    /* Derivative of the measurement, not the error, so a setpoint change causes no kick */
    if (pid->primed && dt > 0.0f)
    {
        float rate = (meas - pid->lastMeas) / dt;
        pid->dMeas += (rate - pid->dMeas) * dt / (pid->dTau + dt);
    }
    pid->lastMeas = meas;
    pid->primed   = true;

    /* Far below the setpoint the integral says nothing about the power needed to hold it. Clearing it stops
       an overshoot when heating resumes, e.g. after the machine's power saving has cut the heater */
    if (error > pid->iZone)
    {
        pid->integral = 0.0f;
    }

    float pd  = pid->kp * error - pid->kd * pid->dMeas;
    float out = pd + pid->integral;

    /* Anti-windup: don't integrate further into saturation (e.g. during the long warm up) */
    bool windingUp   = (out >= 1.0f) && (error > 0.0f);
    bool windingDown = (out <= 0.0f) && (error < 0.0f);
    if (!windingUp && !windingDown)
    {
        pid->integral = clamp01(pid->integral + pid->ki * error * dt);
    }

    return clamp01(pd + pid->integral);
}
