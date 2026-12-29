/**
 * @file heater.h
 * @brief Boiler pressure control: pressure sensor -> PID -> heater SSR
 */

#ifndef HEATER_H_
#define HEATER_H_

#include "app_adc.h"
#include "statuses.h"

typedef struct heater_hdlr_t
{
    void (*lp)(void);
    void (*set_setpoint)(uint16_t mbar); /* Set the target pressure in millibar */
    uint16_t (*pressure)(void);          /* Boiler pressure in millibar. Only valid if sensor_ok() */
    bool (*sensor_ok)(void);             /* False on a sensor fault. The heater is held off */
} heater_hdlr_t;

heater_hdlr_t* heater_init(struct adc_hdlr_t* _adc);

#endif /* HEATER_H_ */
