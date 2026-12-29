/**
 * @file watchdog.h
 * @brief Independent watchdog. Resets the MCU, turning the heater off, if the main loop hangs
 */

#ifndef WATCHDOG_H_
#define WATCHDOG_H_

/** Start the watchdog with a timeout of about 4 seconds. It can't be stopped once started */
void watchdog_start(void);

/** Restart the timeout. Call from the main loop only */
void watchdog_kick(void);

#endif /* WATCHDOG_H_ */
