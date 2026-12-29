/**
 * @file setpoint.h
 * @brief Desired boiler pressure
 *
 * Stored as integer millibar so repeated steps never accumulate rounding error.
 */

#ifndef SETPOINT_H_
#define SETPOINT_H_

#include "statuses.h"

#define SETPOINT_DEFAULT_MBAR 1100U /* 1.10 bar */
#define SETPOINT_STEP_MBAR    50U   /* 0.05 bar */
#define SETPOINT_MIN_MBAR     500U  /* 0.50 bar */
#define SETPOINT_MAX_MBAR     1500U /* 1.50 bar */

/** Raise the setpoint by one step, limited to SETPOINT_MAX_MBAR */
void setpoint_increase(void);

/** Lower the setpoint by one step, limited to SETPOINT_MIN_MBAR */
void setpoint_decrease(void);

/** Get the setpoint in millibar */
uint16_t setpoint_get_mbar(void);

#endif /* SETPOINT_H_ */
