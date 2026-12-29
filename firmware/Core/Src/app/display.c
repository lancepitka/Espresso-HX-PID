/**
 * @file display.c
 * Display abstraction layer implementation for the project.
 */

#include "display.h"
#include "cmn.h"
#include "i2c.h"
#include "sh1106/SH1106.h"
#include "util/logging.h"

typedef struct display_values_t
{
    uint16_t setpoint_cbar; /* 0.01 bar, the resolution shown */
    uint16_t pressure_cbar;
    bool pressure_valid;
} display_values_t;

struct
{
    struct sys_hal_timer_hdlr_t* tmr;
    struct hal_tick_timer_t mlTmr;
    struct hal_tick_timer_t stpTmr;
    enum sys_dev_work_state_t ws;
    I2C_HandleTypeDef* i2cHdlr;

    struct display_values_t values; /* Values to show */
    struct display_values_t shown;  /* Values last drawn */
    bool drawn;                     /* False until the first draw */
    uint8_t next_page;              /* Next page to send. SH1106_PAGES when the screen is up to date */
} display_dev = {
    .ws        = SYS_DEV_WORK_INIT,
    .next_page = SH1106_PAGES,
};

static void display_lp(void);
static void display_set_setpoint(uint16_t mbar);
static void display_set_pressure(uint16_t mbar, bool valid);
static void display_process(void);

static display_hdlr_t display_hdlr = {
    .lp           = display_lp,
    .set_setpoint = display_set_setpoint,
    .set_pressure = display_set_pressure,
};

display_hdlr_t* display_init(struct sys_hal_timer_hdlr_t* _tmr, I2C_HandleTypeDef* _i2c)
{
    if (_tmr == NULL || _i2c == NULL)
    {
        return NULL;
    }

    display_dev.tmr     = _tmr;
    display_dev.i2cHdlr = _i2c;

    display_dev.tmr->start(&display_dev.mlTmr);

    return &display_hdlr;
}

static void display_set_setpoint(uint16_t mbar)
{
    display_dev.values.setpoint_cbar = (mbar + 5U) / 10U;
}

static void display_set_pressure(uint16_t mbar, bool valid)
{
    display_dev.values.pressure_cbar  = (mbar + 5U) / 10U;
    display_dev.values.pressure_valid = valid;
}

static void display_lp(void)
{
    /* A full refresh blocks for ~100ms, long enough to miss a button press, so send one page per loop */
    if (display_dev.next_page < SH1106_PAGES)
    {
        SH1106_UpdatePage(display_dev.next_page++);
        return;
    }

    if (display_dev.tmr->tm(&display_dev.mlTmr, APP_SCHD_100MS) == 0)
    {
        switch (display_dev.ws)
        {
            case SYS_DEV_WORK_INIT:
                if (SH1106_Init(display_dev.i2cHdlr))
                {
                    display_dev.ws = SYS_DEV_WORK_POST;

                    SH1106_Clear();
                    SH1106_GotoXY(12, 0); // 132x64, so leave 2 from both sides, cursor at 10,0
                    SH1106_Puts("PRESSURE", &Font_11x18, 1);
                    SH1106_GotoXY(12, 30); // 132x64, so leave 2 from both sides, cursor at 10,30
                    SH1106_Puts("PID", &Font_11x18, 1);
                    SH1106_UpdateScreen();

                    display_dev.tmr->start(&display_dev.stpTmr);
                    LOG_INFO("DISPLAY", "SH1106 display initialized successfully");
                }
                break;
            case SYS_DEV_WORK_POST:
                if (display_dev.tmr->tm(&display_dev.stpTmr, APP_SCHD_2000MS) == 0)
                {
                    display_dev.ws = SYS_DEV_WORK_OPS;
                    LOG_INFO("DISPLAY", "Entering display operations state");
                }
                break;
            case SYS_DEV_WORK_OPS:
                display_process();
                break;

            default:
                break;
        }
    }
}

static void display_process(void)
{
    struct display_values_t v = display_dev.values;
    char buf[16];

    if (display_dev.drawn && v.setpoint_cbar == display_dev.shown.setpoint_cbar &&
        v.pressure_cbar == display_dev.shown.pressure_cbar && v.pressure_valid == display_dev.shown.pressure_valid)
    {
        return;
    }

    SH1106_Fill(SH1106_COLOR_BLACK);

    /* Measured pressure */
    if (v.pressure_valid)
    {
        snprintf(buf, sizeof(buf), "%u.%02u", v.pressure_cbar / 100U, v.pressure_cbar % 100U);
        SH1106_GotoXY(12, 6);
        SH1106_Puts(buf, &Font_16x26, SH1106_COLOR_WHITE);
        SH1106_GotoXY(82, 13);
        SH1106_Puts("bar", &Font_11x18, SH1106_COLOR_WHITE);
    }
    else
    {
        SH1106_GotoXY(12, 10);
        SH1106_Puts("NO SENSOR", &Font_11x18, SH1106_COLOR_WHITE);
    }

    /* Setpoint */
    snprintf(buf, sizeof(buf), "SET %u.%02u bar", v.setpoint_cbar / 100U, v.setpoint_cbar % 100U);
    SH1106_GotoXY(12, 46);
    SH1106_Puts(buf, &Font_7x10, SH1106_COLOR_WHITE);

    display_dev.shown     = v;
    display_dev.drawn     = true;
    display_dev.next_page = 0;
}
