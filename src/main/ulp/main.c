/**
 * @file main.c
 * @author Chimipupu(https://github.com/Chimipupu)
 * @brief ESP32-S31 LPコア main
 * @version 0.1
 * @date 2026-12-10
 * @copyright Copyright (c) 2026 Chimipupu All Rights Reserved.
 */

#include <stdint.h>
#include <stdbool.h>
#include "ulp_lp_core_utils.h"
#include "ulp_lp_core_gpio.h"

// -----------------------------------------------------------
#define HP_CORE_WAKE_UP_SEC     (0x30UL)
// -----------------------------------------------------------
// [HPコア <-> LP CPU間共有メモリ]
volatile uint32_t g_loop_cnt = 0;

// -----------------------------------------------------------
int main(void)
{
    g_loop_cnt++;

    // 1秒周期動作なので、30秒経ったらHPコアのCPUをDeepSleepから起床
    if (g_loop_cnt >= HP_CORE_WAKE_UP_SEC) {
        g_loop_cnt = 0;

        // HP CPUを起床
        ulp_lp_core_wakeup_main_processor();
    }

    return 0;
}
// -----------------------------------------------------------