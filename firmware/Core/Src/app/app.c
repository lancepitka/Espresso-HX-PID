/**
 * @file app.c
 * @brief Application code for Pressure PID Controller
 */

#include "app.h"
#include "app_adc.h"
#include "button.h"
#include "display.h"
#include "heater.h"
#include "i2c.h"
#include "setpoint.h"
#include "statuses.h"
#include "util/logging.h"
#include "util/timer.h"
#include "util/watchdog.h"

static struct sys_hal_timer_hdlr_t* tmrHdlr;
static struct adc_hdlr_t* adcHdlr;
static struct button_hdlr_t* buttonHdlr;
static struct display_hdlr_t* displayHdlr;
static struct heater_hdlr_t* heaterHdlr;

static void app_process_buttons(void);

void app(void)
{
    /* Set log level */
    Log_SetLevel(LOG_LEVEL_INFO);

    /* Print startup message */
    printf("=============================================\r\n");
    printf("      Espresso Pressure Controller \r\n");
    printf("=============================================\r\n\r\n");

    bool stat = false;

    /* Init Drivers */
    stat = (tmrHdlr = _sys_init_timer_hdlr()) == NULL;
    stat |= (adcHdlr = app_adc_init(tmrHdlr)) == NULL;
    stat |= (buttonHdlr = button_init(tmrHdlr)) == NULL;
    stat |= (displayHdlr = display_init(tmrHdlr, &hi2c2)) == NULL;
    stat |= (heaterHdlr = heater_init(adcHdlr)) == NULL;

    if (stat)
    {
        LOG_ERROR("APP", "Failed to initialize drivers");
        return;
    }

    heaterHdlr->set_setpoint(setpoint_get_mbar());
    displayHdlr->set_setpoint(setpoint_get_mbar());

    watchdog_start();

    while (1)
    {
        adcHdlr->lp();
        buttonHdlr->lp();
        app_process_buttons();
        heaterHdlr->lp();
        displayHdlr->set_pressure(heaterHdlr->pressure(), heaterHdlr->sensor_ok());
        displayHdlr->lp();
        watchdog_kick();
    }
}

/* LH button (SW_UP) raises the pressure setpoint, RH button (SW_DOWN) lowers it */
static void app_process_buttons(void)
{
    bool up   = buttonHdlr->lhButton->short_press();
    bool down = buttonHdlr->rhButton->short_press();

    if (!up && !down)
    {
        return;
    }

    if (up)
    {
        setpoint_increase();
    }
    if (down)
    {
        setpoint_decrease();
    }

    uint16_t mbar = setpoint_get_mbar();
    heaterHdlr->set_setpoint(mbar);
    displayHdlr->set_setpoint(mbar);
    LOG_INFO("APP", "Pressure setpoint: %u.%02u bar", mbar / 1000U, (mbar % 1000U) / 10U);
}
