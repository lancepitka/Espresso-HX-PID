/**
 * @file heater.c
 * @brief Boiler pressure control: pressure sensor -> PID -> heater SSR
 *
 * The SSR is time proportioned: it is on for duty * HEATER_WINDOW_MS out of every HEATER_WINDOW_MS.
 */

#include "heater.h"
#include "main.h"
#include "pid.h"
#include "util/logging.h"

/* Sensor: 0-30 PSI, linear over 0.5-4.5V */
#define SENSOR_ZERO_MV  500
#define SENSOR_SPAN_MV  4000
#define SENSOR_MAX_MBAR 2068 /* 30 PSI */

/* Readings outside these limits mean a broken wire, a short or a failed sensor */
#define SENSOR_FAULT_LOW_MV  300U
#define SENSOR_FAULT_HIGH_MV 4700U
/* The sensor must read in range for this long before the heater may turn on */
#define SENSOR_RECOVER_MS 2000U

/* Heater is forced off at or above this pressure, whatever the PID asks for */
#define HEATER_CUTOFF_MBAR 1700U

#define HEATER_PID_MS    250U
#define HEATER_WINDOW_MS 2000U
#define HEATER_MIN_MS    40U /* Shorter pulses, or gaps, are dropped. SSR switches on mains half cycles */
#define HEATER_LOG_MS    1000U

/* Starting gains, picked on a simulated boiler. Units are bar and seconds. Tune on the machine */
#define HEATER_KP     3.0f
#define HEATER_KI     0.02f
#define HEATER_KD     15.0f
#define HEATER_D_TAU  2.0f
#define HEATER_I_ZONE 0.3f

static void heater_lp(void);
static void heater_set_setpoint(uint16_t mbar);
static uint16_t heater_pressure(void);
static bool heater_sensor_ok(void);

static struct heater_hdlr_t heater_hdlr = {
    .lp           = heater_lp,
    .set_setpoint = heater_set_setpoint,
    .pressure     = heater_pressure,
    .sensor_ok    = heater_sensor_ok,
};

static struct
{
    struct adc_hdlr_t* adc;
    struct pid_ctrl_t pid;
    uint16_t setpoint_mbar;
    uint16_t pressure_mbar;
    bool sensorOk;
    float duty;
    uint32_t onMs; /* SSR on time in the current window */
    uint32_t badTick;
    uint32_t pidTick;
    uint32_t windowTick;
    uint32_t logTick;
} heater_dev;

heater_hdlr_t* heater_init(struct adc_hdlr_t* _adc)
{
    if (_adc == NULL)
    {
        return NULL;
    }

    heater_dev.adc       = _adc;
    heater_dev.pid.kp    = HEATER_KP;
    heater_dev.pid.ki    = HEATER_KI;
    heater_dev.pid.kd    = HEATER_KD;
    heater_dev.pid.dTau  = HEATER_D_TAU;
    heater_dev.pid.iZone = HEATER_I_ZONE;
    heater_dev.badTick   = HAL_GetTick();
    heater_dev.logTick   = HAL_GetTick();

    return &heater_hdlr;
}

static void ssr_set(bool on)
{
    HAL_GPIO_WritePin(SSR_EN_GPIO_Port, SSR_EN_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static uint16_t mv_to_mbar(uint32_t mv)
{
    int32_t mbar = ((int32_t)mv - SENSOR_ZERO_MV) * SENSOR_MAX_MBAR / SENSOR_SPAN_MV;
    return (mbar < 0) ? 0U : (uint16_t)mbar;
}

/* Update sensorOk. A fault is immediate, recovery needs SENSOR_RECOVER_MS of good readings */
static void heater_check_sensor(uint32_t mv, uint32_t now)
{
    if (mv < SENSOR_FAULT_LOW_MV || mv > SENSOR_FAULT_HIGH_MV)
    {
        if (heater_dev.sensorOk)
        {
            LOG_ERROR("HEATER", "Pressure sensor fault: %lu mV. Heater off", (unsigned long)mv);
        }
        heater_dev.sensorOk = false;
        heater_dev.badTick  = now;
    }
    else if (!heater_dev.sensorOk && (now - heater_dev.badTick) >= SENSOR_RECOVER_MS)
    {
        heater_dev.sensorOk = true;
        heater_dev.duty     = 0.0f;
        heater_dev.onMs     = 0;
        pid_reset(&heater_dev.pid);
        heater_dev.pidTick    = now;
        heater_dev.windowTick = now - HEATER_WINDOW_MS; /* Start a new window now */
        LOG_INFO("HEATER", "Pressure sensor OK");
    }
}

static uint32_t duty_to_ms(float duty)
{
    uint32_t ms = (uint32_t)(duty * (float)HEATER_WINDOW_MS);

    if (ms < HEATER_MIN_MS)
    {
        return 0;
    }
    if (ms > HEATER_WINDOW_MS - HEATER_MIN_MS)
    {
        return HEATER_WINDOW_MS;
    }
    return ms;
}

static void heater_lp(void)
{
    uint32_t now = HAL_GetTick();
    uint32_t mv  = heater_dev.adc->read();

    heater_check_sensor(mv, now);
    heater_dev.pressure_mbar = mv_to_mbar(mv);

    if (!heater_dev.sensorOk)
    {
        ssr_set(false);
        return;
    }

    uint32_t pidElapsed = now - heater_dev.pidTick;
    if (pidElapsed >= HEATER_PID_MS)
    {
        heater_dev.pidTick = now;
        heater_dev.duty    = pid_update(&heater_dev.pid,
                                     (float)heater_dev.setpoint_mbar / 1000.0f,
                                     (float)heater_dev.pressure_mbar / 1000.0f,
                                     (float)pidElapsed / 1000.0f);
    }

    if ((now - heater_dev.windowTick) >= HEATER_WINDOW_MS)
    {
        heater_dev.windowTick = now;
        heater_dev.onMs       = duty_to_ms(heater_dev.duty);
    }

    bool on = (now - heater_dev.windowTick) < heater_dev.onMs;
    ssr_set(on && heater_dev.pressure_mbar < HEATER_CUTOFF_MBAR);

    /* Once a second, for tuning */
    if ((now - heater_dev.logTick) >= HEATER_LOG_MS)
    {
        heater_dev.logTick = now;
        LOG_INFO("HEATER",
                 "set=%u mbar, pressure=%u mbar, duty=%u%%",
                 heater_dev.setpoint_mbar,
                 heater_dev.pressure_mbar,
                 (unsigned)(heater_dev.duty * 100.0f));
    }
}

static void heater_set_setpoint(uint16_t mbar)
{
    heater_dev.setpoint_mbar = mbar;
}

static uint16_t heater_pressure(void)
{
    return heater_dev.pressure_mbar;
}

static bool heater_sensor_ok(void)
{
    return heater_dev.sensorOk;
}
