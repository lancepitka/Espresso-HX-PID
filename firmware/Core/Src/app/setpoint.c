/**
 * @file setpoint.c
 * @brief Desired boiler pressure
 */

#include "setpoint.h"

static uint16_t setpoint_mbar = SETPOINT_DEFAULT_MBAR;

void setpoint_increase(void)
{
    if (setpoint_mbar + SETPOINT_STEP_MBAR <= SETPOINT_MAX_MBAR)
    {
        setpoint_mbar += SETPOINT_STEP_MBAR;
    }
}

void setpoint_decrease(void)
{
    if (setpoint_mbar >= SETPOINT_MIN_MBAR + SETPOINT_STEP_MBAR)
    {
        setpoint_mbar -= SETPOINT_STEP_MBAR;
    }
}

uint16_t setpoint_get_mbar(void)
{
    return setpoint_mbar;
}
