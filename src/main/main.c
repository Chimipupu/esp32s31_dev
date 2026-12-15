/**
 * @file main.c
 * @author Chimipupu(https://github.com/Chimipupu)
 * @brief ESP32-S31 評価F/W main
 * @version 0.1
 * @date 2026-12-09
 * @copyright Copyright (c) 2026 Chimipupu All Rights Reserved.
 */

// C Std
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>

// Espressif ESP-IDF SDK
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "driver/uart_vfs.h"
#include "esp_check.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "esp_sleep.h"
#include "ulp_lp_core.h"
#include "ulp_main.h"

// My Src
#include "pcb_def.h"
#include "ws2812.h"
// -----------------------------------------------------------
// [コンパイルスイッチ]
// #define DEEPSLEEP_ENABLE
// -----------------------------------------------------------
#if defined(DEEPSLEEP_ENABLE)
// [LP関連]
#define DEEP_SLEEP_AND_LP_CORE_CPU_START_CNT    (30)
#define LP_CORE_CPU_INTERVAL_US                 (1000000U)
extern const uint8_t g_ulp_main_bin_start[] asm("_binary_ulp_main_bin_start");
extern const uint8_t g_ulp_main_bin_end[]   asm("_binary_ulp_main_bin_end");
static void _lp_core_init(void);
#endif

// [UART関連]
#define UART_BUF_SIZE     256
#define MAIN_INTERVAL_MS  500
static esp_err_t _uart_init(void);

// [FreeRTOS関連]
static TaskHandle_t s_core0_task_hdl = NULL;
static TaskHandle_t s_core1_task_hdl = NULL;
static void _core1_task(void *p_arg);
static void _core0_task(void *p_arg);
static void _freertos_init(void);

// [その他]
static const int32_t s_width = 80;
static const int32_t s_height = 40;
static const int32_t s_max_iter = 100;
static void _render_mandelbrot(void);
static bool _is_mandelbrot(float c_re, float c_im, int32_t max_iter);
// -----------------------------------------------------------
// [Static関数]
#if defined(DEEPSLEEP_ENABLE)
static void _lp_core_init(void)
{
    esp_err_t err = ESP_OK;
    size_t bin_size = 0;

    // 1秒周期でLPコアを起動
    ulp_lp_core_cfg_t cfg = {
        .wakeup_source = ULP_LP_CORE_WAKEUP_SOURCE_LP_TIMER,
        .lp_timer_sleep_duration_us = LP_CORE_CPU_INTERVAL_US,
    };

    bin_size = (size_t)(g_ulp_main_bin_end - g_ulp_main_bin_start);
    err = ulp_lp_core_load_binary(g_ulp_main_bin_start, bin_size);
    ESP_ERROR_CHECK(err);

    err = ulp_lp_core_run(&cfg);
    ESP_ERROR_CHECK(err);
}
#endif

static esp_err_t _uart_init(void)
{
    const uart_config_t cfg = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_RETURN_ON_ERROR(uart_param_config(UART_PORT, &cfg),
                        ERR_TAG, "[ERR]UART Cfg Init Fail");

    ESP_RETURN_ON_ERROR(uart_set_pin(UART_PORT,
                                    UART_TX_GPIO,
                                    UART_RX_GPIO,
                                    UART_PIN_NO_CHANGE,
                                    UART_PIN_NO_CHANGE),
                        ERR_TAG, "[ERR]UART Pin Init Fail");

    ESP_RETURN_ON_ERROR(uart_driver_install(UART_PORT, UART_BUF_SIZE * 2, 0, 0, NULL, 0),
                        ERR_TAG, "[ERR]UART Drv Init Fail");

    uart_vfs_dev_use_driver(UART_PORT);

    ESP_LOGI(TAG, "UART0 Init: %d bps, TX = IO%d, RX = IO%d", UART_BAUD_RATE, UART_TX_GPIO, UART_RX_GPIO);

    return ESP_OK;
}

static bool _is_mandelbrot(float c_re, float c_im, int32_t max_iter)
{
    float z_re;
    float z_im;
    float z_re_sq;
    float z_im_sq;
    int32_t iter;
    bool is_escaped;
    bool is_inside;

    z_re = 0.0;
    z_im = 0.0;
    iter = 0;
    is_escaped = false;

    while ((iter < max_iter) && (!is_escaped)) {
        z_re_sq = z_re * z_re;
        z_im_sq = z_im * z_im;

        if ((z_re_sq + z_im_sq) > 4.0) {
            is_escaped = true;
        } else {
            z_im = (2.0 * z_re * z_im) + c_im;
            z_re = z_re_sq - z_im_sq + c_re;
            iter++;
        }
    }

    is_inside = !is_escaped;
    return is_inside;
}

static void _render_mandelbrot(void)
{
    int32_t x;
    int32_t y;
    float re_min;
    float re_max;
    float im_min;
    float im_max;
    float c_re;
    float c_im;
    bool is_inside;
    char ch;

    re_min = -2.0;
    re_max = 1.0;
    im_min = -1.2;
    im_max = 1.2;

    for (y = 0; y < s_height; y++)
    {
        c_im = im_min + (((float)y / (float)(s_height - 1)) * (im_max - im_min));

        for (x = 0; x < s_width; x++)
        {
            c_re = re_min + (((float)x / (float)(s_width - 1)) * (re_max - re_min));
            is_inside = _is_mandelbrot(c_re, c_im, s_max_iter);

            if (is_inside) {
                ch = '#';
            } else {
                ch = ' ';
            }

            printf("%c", ch);
        }

        printf("\n");
    }
}

/**
 * @brief CPU Core0 FreeRTOS Task
 * @param p_arg (Not Use)
 */
static void _core0_task(void *p_arg)
{
    // uint32_t cnt = 0;
    // BaseType_t core_id = 0;

    (void)p_arg;

    while (1)
    {
        // core_id = xPortGetCoreID();
        // ESP_LOGI(HP_CPU_TAG, "Core %d task: cnt=%" PRIu32, (int)core_id, cnt);
        // cnt++;

        ws2812_main();

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

/**
 * @brief CPU Core1 FreeRTOS Task
 * @param p_arg (Not Use)
 */
static void _core1_task(void *p_arg)
{
    uint32_t cnt = 0;
    // BaseType_t core_id = 0;

    (void)p_arg;

    while (1)
    {
        // core_id = xPortGetCoreID();
        // ESP_LOGI(HP_CPU_TAG, "Core %d task: cnt=%" PRIu32, (int)core_id, cnt);
        cnt++;

        _render_mandelbrot();

#if defined(DEEPSLEEP_ENABLE)
        static uint8_t s_cnt = 0;

        if(s_cnt >= DEEP_SLEEP_AND_LP_CORE_CPU_START_CNT) {
            // LPコアからの起床を有効化してDeep Sleepへ移行
            printf(LOG_ANSI_COLOR(LOG_ANSI_COLOR_YELLOW)
                    "ESP32-S31 HP Core CPU DeepSleep! I Will Wake Up by LP Core CPU! Good Bye!\r\n"
                    LOG_ANSI_COLOR(LOG_ANSI_COLOR_RESET));

            // RGB LED(WS2812): 消灯
            ws2812_set_color(WS2812_COLOR_OFF);

            // DeepSleep開始(起床要因: LP Core CPU)
            ESP_ERROR_CHECK(esp_sleep_enable_ulp_wakeup());
            esp_deep_sleep_start();
        } else {
            s_cnt++;
        }
#endif

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

static void _freertos_init(void)
{
    BaseType_t ret0 = pdFAIL;
    BaseType_t ret1 = pdFAIL;

    // CPU Core0 FreeRTOS Task
    ret0 = xTaskCreatePinnedToCore(
        _core0_task,        /* タスク関数 */
        "core0_task",       /* タスク名 */
        4096,               /* スタックサイズ（バイト単位） */
        NULL,               /* タスク引数 */
        3,                  /* 優先度（数値が大きいほど高優先度） */
        &s_core0_task_hdl,  /* タスクハンドル */
        0                   /* 実行コアID: 0 */
    );

    // CPU Core1 FreeRTOS Task
    ret1 = xTaskCreatePinnedToCore(
        _core1_task,        /* タスク関数 */
        "core1_task",       /* タスク名 */
        4096,               /* スタックサイズ（バイト単位） */
        NULL,               /* タスク引数 */
        1,                  /* 優先度（数値が大きいほど高優先度） */
        &s_core1_task_hdl,  /* タスクハンドル */
        1                   /* 実行コアID: 1 */
    );

    if ((ret0 != pdPASS) || (ret1 != pdPASS)) {
        ESP_LOGE(HP_CPU_TAG, "Task create failed: ret0=%d, ret1=%d", (int)ret0, (int)ret1);
    }
}
// -----------------------------------------------------------
// [メイン関数]

void app_main(void)
{
    ESP_ERROR_CHECK(_uart_init()); // UART Init
    printf("ESP32-S31 Develop F/W\r\n");

    // 起床要因をチェック
#if defined(DEEPSLEEP_ENABLE)
    esp_sleep_wakeup_cause_t cause = ESP_SLEEP_WAKEUP_UNDEFINED;

    cause = esp_sleep_get_wakeup_causes();
    if(cause & BIT(ESP_SLEEP_WAKEUP_ULP)) {
        printf(LOG_ANSI_COLOR(LOG_ANSI_COLOR_GREEN)
                "Wake Up by LP core!\r\n"
                LOG_ANSI_COLOR(LOG_ANSI_COLOR_RESET));
    } else {
        _lp_core_init();
    }
#endif

    ws2812_init();                 // WS2812 Init
    ws2812_set_color(WS2812_COLOR_OFF);

    _freertos_init();              // FreeRTOS Start

    vTaskSuspend(NULL);
}
// -----------------------------------------------------------