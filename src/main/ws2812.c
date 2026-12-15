/**
 * @file ws2812.c
 * @author Chimipupu(https://github.com/Chimipupu)
 * @brief WS2812 for ESP32
 * @version 0.1
 * @date 2026-12-09
 * @copyright Copyright (c) 2026 Chimipupu All Rights Reserved.
 */

// Espressif ESP-IDF SDK
#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "esp_check.h"
#include "esp_err.h"
#include "esp_log.h"

// My Src
#include "ws2812.h"
#include "pcb_def.h"

// -----------------------------------------------------------
// RGB LED色構造体テーブル
const rgb_led_color_t g_rgb_color_tbl[] = {
    { 0,                  "RED"    },
    { 30,                 "ORANGE" },
    { 55,                 "YELLOW" },
    { 120,                "GREEN"  },
    { 180,                "CYAN"   },
    { 240,                "BLUE"   },
    { 285,                "VIOLET" },
    { WS2812_COLOR_WHITE, "WHITE"  },
    { WS2812_COLOR_OFF,   "OFF"    }
};
#define COLOR_CNT (sizeof(g_rgb_color_tbl) / sizeof(g_rgb_color_tbl[0]))

static rmt_channel_handle_t s_rmt_tx_ch = NULL;
static rmt_encoder_handle_t s_rmt_bytes_encoder = NULL;
static uint8_t s_rgb_led_buf[WS2812_LED_NUM * 3];
static uint8_t s_color_idx = 0;

static void _ws2812_cfg_init(void);
static esp_err_t _ws2812_rmt_init(void);
static void _ws2812_hsv2rgb(uint32_t h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b);
// -----------------------------------------------------------
// [Static関数]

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

static esp_err_t _ws2812_rmt_init(void)
{
    ESP_LOGI(TAG, "WS2812 Init: GPIO=%d, Num=%d", WS2812_GPIO, WS2812_LED_NUM);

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
    ESP_RETURN_ON_ERROR(rmt_new_bytes_encoder(&enc_cfg, &s_rmt_bytes_encoder), ERR_TAG, "RMT Byte Encoder Create Fail");
    ESP_RETURN_ON_ERROR(rmt_enable(s_rmt_tx_ch), ERR_TAG, "RMT Enable Fail");

    return ESP_OK;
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

// -----------------------------------------------------------
// [API]
void ws2812_set_color(uint32_t color_val)
{
    uint8_t i, r, g, b;

    if (color_val == WS2812_COLOR_OFF) {
        // 消灯（RGBすべて0）
        r = 0;
        g = 0;
        b = 0;
    } else if (color_val == WS2812_COLOR_WHITE) {
        // 白色（彩度 s = 0 でHSV変換）
        _ws2812_hsv2rgb(0, 0, WS2812_BRIGHTNESS, &r, &g, &b);
    } else {
        // 通常の色相指定（彩度 s = 255 でHSV変換）
        _ws2812_hsv2rgb(color_val % 360, 255, WS2812_BRIGHTNESS, &r, &g, &b);
    }

    for (i = 0; i < WS2812_LED_NUM; i++)
    {
        s_rgb_led_buf[i * 3 + 0] = g;
        s_rgb_led_buf[i * 3 + 1] = r;
        s_rgb_led_buf[i * 3 + 2] = b;
    }

    _ws2812_cfg_init();
}

void ws2812_init(void)
{
    ESP_ERROR_CHECK(_ws2812_rmt_init());

    ws2812_set_color(g_rgb_color_tbl[s_color_idx].val);
}

void ws2812_main(void)
{
    ws2812_set_color(g_rgb_color_tbl[s_color_idx].val);

    // printf("[DEBUG] WS2812: Color = %s\r\n", g_rgb_color_tbl[s_color_idx].p_str);

    s_color_idx = (s_color_idx + 1) % COLOR_CNT;
}
// -----------------------------------------------------------