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

// Espressif SDK
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "driver/uart.h"
#include "driver/uart_vfs.h"
#include "esp_check.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"

// My Src
#include "pcb_def.h"
// -----------------------------------------------------------
#define BOOT_LINE         "ESP32-S31 Develop F/W\r\n"
#define TX_LINE           "ESP32-S31 test\r\n"
#define TAG               "[UART]"
#define ERR_TAG           "[ERR]"
#define UART_BUF_SIZE     256
#define MAIN_INTERVAL_MS  500

// RGB LED色構造体
typedef struct {
    uint32_t val;
    const char *p_str;
} rgb_led_color_t;

// RGB LED色構造体テーブル
const rgb_led_color_t g_rgb_color_tbl[] = {
    {0, "RED"},
    {30, "ORANGE"},
    {55, "YELLOW"},
    {120, "GREEN"},
    {180, "CYAN"},
    {240, "BLUE"},
    {285, "VIOLET"}
};
#define COLOR_cnt (sizeof(g_rgb_color_tbl) / sizeof(g_rgb_color_tbl[0]))

static rmt_channel_handle_t s_rmt_tx_ch = NULL;
static rmt_encoder_handle_t s_rmt_bytes_encoder = NULL;
static uint8_t s_rgb_led_buf[WS2812_LED_NUM * 3];

static esp_err_t _ws2812_rmt_init(void);
static void _ws2812_cfg_init(void);
static void _ws2812_hsv2rgb(uint32_t h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b);
static void _ws2812_set_color(uint32_t color_val);
static esp_err_t _uart_init(void);
// -----------------------------------------------------------
// [Static関数]

static esp_err_t _ws2812_rmt_init(void)
{
    ESP_LOGI(TAG, "初始化 WS2812: GPIO%d, %d 颗灯珠", WS2812_GPIO, WS2812_LED_NUM);

    rmt_tx_channel_config_t chan_cfg = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .gpio_num = WS2812_GPIO,
        .mem_block_symbols = 48,
        .resolution_hz = RMT_RESOLUTION_HZ,
        .trans_queue_depth = 4,
        .flags.invert_out = false,
        .flags.with_dma = false,
    };
    ESP_RETURN_ON_ERROR(rmt_new_tx_channel(&chan_cfg, &s_rmt_tx_ch),
                        ERR_TAG, "RMT TX Ch Init Fail");

    rmt_bytes_encoder_config_t enc_cfg = {
        .bit0 = {
            .level0 = 1, .duration0 = WS2812_T0H_TICKS,
            .level1 = 0, .duration1 = WS2812_T0L_TICKS,
        },
        .bit1 = {
            .level0 = 1, .duration0 = WS2812_T1H_TICKS,
            .level1 = 0, .duration1 = WS2812_T1L_TICKS,
        },
        .flags.msb_first = 1,
    };
    ESP_RETURN_ON_ERROR(rmt_new_bytes_encoder(&enc_cfg, &s_rmt_bytes_encoder), TAG, "创建字节编码器失败");
    ESP_RETURN_ON_ERROR(rmt_enable(s_rmt_tx_ch), TAG, "RMT Enable Fail");

    return ESP_OK;
}

static void _ws2812_cfg_init(void)
{
    rmt_transmit_config_t tx_cfg = {
        .loop_count = 0,
        .flags.eot_level = 0,
    };
    ESP_ERROR_CHECK(rmt_transmit(s_rmt_tx_ch, s_rmt_bytes_encoder, s_rgb_led_buf, sizeof(s_rgb_led_buf), &tx_cfg));
    ESP_ERROR_CHECK(rmt_tx_wait_all_done(s_rmt_tx_ch, 1000));
    esp_rom_delay_us(WS2812_RESET_US);
}

static void _ws2812_hsv2rgb(uint32_t h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b)
{
    const uint8_t region = (uint8_t)(h / 60);
    const uint8_t rem = (uint8_t)(((h - (uint32_t)region * 60) * 255) / 60);

    const uint8_t p = (uint8_t)((v * (255 - s)) / 255);
    const uint8_t q = (uint8_t)((v * (255 - ((s * rem) / 255))) / 255);
    const uint8_t t = (uint8_t)((v * (255 - ((s * (255 - rem)) / 255))) / 255);

    switch (region) {
        case 0:
            *r = v; *g = t; *b = p;
            break;

        case 1:
            *r = q; *g = v; *b = p;
            break;

        case 2:
            *r = p; *g = v; *b = t;
            break;

        case 3:
            *r = p; *g = q; *b = v;
            break;

        case 4:
            *r = t; *g = p; *b = v;
            break;

        default:
            *r = v; *g = p; *b = q;
            break;
    }
}

static void _ws2812_set_color(uint32_t color_val)
{
    uint8_t i, r, g, b;

    _ws2812_hsv2rgb(color_val % 360, 255, WS2812_BRIGHTNESS, &r, &g, &b);

    for(i = 0; i < WS2812_LED_NUM; i++)
    {
        s_rgb_led_buf[i * 3 + 0] = g;
        s_rgb_led_buf[i * 3 + 1] = r;
        s_rgb_led_buf[i * 3 + 2] = b;
    }

    _ws2812_cfg_init();
}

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
    static uint8_t s_color_idx = 0;

    ESP_ERROR_CHECK(_ws2812_rmt_init());
    ESP_ERROR_CHECK(_uart_init());

    _ws2812_set_color(g_rgb_color_tbl[s_color_idx].val);
    uart_write_bytes(UART_PORT, BOOT_LINE, strlen(BOOT_LINE));

    while (1)
    {
        // uart_write_bytes(UART_PORT, TX_LINE, strlen(TX_LINE));

        _ws2812_set_color(g_rgb_color_tbl[s_color_idx].val);
        s_color_idx = (s_color_idx + 1) % COLOR_cnt;

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
// -----------------------------------------------------------