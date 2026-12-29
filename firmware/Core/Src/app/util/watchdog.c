/**
 * @file watchdog.c
 * @brief Independent watchdog, driven directly as the HAL IWDG module isn't part of the CubeMX project
 */

#include "watchdog.h"
#include "main.h"

#define IWDG_KEY_START  0xCCCCU
#define IWDG_KEY_UNLOCK 0x5555U
#define IWDG_KEY_RELOAD 0xAAAAU
#define IWDG_PR_DIV32   3U    /* 32kHz LSI / 32 = 1ms per count */
#define IWDG_TIMEOUT_MS 4000U /* Max 4095 */

void watchdog_start(void)
{
    /* Don't reset while halted in the debugger */
    __HAL_RCC_DBGMCU_CLK_ENABLE();
    __HAL_DBGMCU_FREEZE_IWDG();

    IWDG->KR  = IWDG_KEY_START;
    IWDG->KR  = IWDG_KEY_UNLOCK;
    IWDG->PR  = IWDG_PR_DIV32;
    IWDG->RLR = IWDG_TIMEOUT_MS;
    while (IWDG->SR != 0U)
        ;
    IWDG->KR = IWDG_KEY_RELOAD;
}

void watchdog_kick(void)
{
    IWDG->KR = IWDG_KEY_RELOAD;
}
