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
#define BOOT_LINE         "ESP32-S31 Develop F/W\r\n"
#define TX_LINE           "ESP32-S31 test\r\n"
#define UART_BUF_SIZE     256
#define MAIN_INTERVAL_MS  500

static esp_err_t _uart_init(void);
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

// -----------------------------------------------------------
// [メイン関数]

void app_main(void)
{
    ESP_ERROR_CHECK(_uart_init());
    ws2812_init();

    uart_write_bytes(UART_PORT, BOOT_LINE, strlen(BOOT_LINE));

    while (1)
    {
        // uart_write_bytes(UART_PORT, TX_LINE, strlen(TX_LINE));

        ws2812_main();

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
// -----------------------------------------------------------