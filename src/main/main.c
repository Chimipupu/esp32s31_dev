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

// My Src
#include "pcb_def.h"
#include "ws2812.h"
// -----------------------------------------------------------
#define UART_BUF_SIZE     256
#define MAIN_INTERVAL_MS  500
static esp_err_t _uart_init(void);

static const char *s_p_tag = "HP_CPU";
static TaskHandle_t s_core0_task_hdl = NULL;
static TaskHandle_t s_core1_task_hdl = NULL;
static void _core1_task(void *p_arg);
static void _core0_task(void *p_arg);
static void _freertos_init(void);
// -----------------------------------------------------------
// [Static関数]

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

/**
 * @brief CPU Core0 FreeRTOS Task
 * @param p_arg (Not Use)
 */
static void _core0_task(void *p_arg)
{
    uint32_t cnt = 0;
    BaseType_t core_id = 0;

    (void)p_arg;

    while (1)
    {
        core_id = xPortGetCoreID();
        ESP_LOGI(s_p_tag, "Core %d task: cnt=%" PRIu32, (int)core_id, cnt);
        cnt++;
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
    BaseType_t core_id = 0;

    (void)p_arg;

    while (1)
    {
        core_id = xPortGetCoreID();
        ESP_LOGI(s_p_tag, "Core %d task: cnt=%" PRIu32, (int)core_id, cnt);
        cnt++;

        ws2812_main();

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
        5,                  /* 優先度（数値が大きいほど高優先度） */
        &s_core0_task_hdl,  /* タスクハンドル */
        0                   /* 実行コアID: 0 */
    );

    // CPU Core1 FreeRTOS Task
    ret1 = xTaskCreatePinnedToCore(
        _core1_task,
        "core1_task",
        4096,
        NULL,
        5,
        &s_core1_task_hdl,
        1                   /* 実行コアID: 1 */
    );

    if ((ret0 != pdPASS) || (ret1 != pdPASS)) {
        ESP_LOGE(s_p_tag, "Task create failed: ret0=%d, ret1=%d", (int)ret0, (int)ret1);
    }
}
// -----------------------------------------------------------
// [メイン関数]

void app_main(void)
{
    ESP_ERROR_CHECK(_uart_init()); // UART Init
    printf("ESP32-S31 Develop F/W\r\n");

    ws2812_init();                 // WS2812 Init

    _freertos_init();              // FreeRTOS Start

    vTaskSuspend(NULL);
}
// -----------------------------------------------------------