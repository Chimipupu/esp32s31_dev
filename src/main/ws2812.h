/**
 * @file ws2812.h
 * @author Chimipupu(https://github.com/Chimipupu)
 * @brief WS2812 for ESP32
 * @version 0.1
 * @date 2026-12-09
 * @copyright Copyright (c) 2026 Chimipupu All Rights Reserved.
 */

#ifndef WS2812_H
#define WS2812_H

// -----------------------------------------------------------
// RGB LED色構造体
typedef struct {
    uint32_t val;
    const char *p_str;
} rgb_led_color_t;

extern const rgb_led_color_t g_rgb_color_tbl[];

esp_err_t ws2812_rmt_init(void);
void ws2812_init(void);
void ws2812_set_color(uint32_t color_val);
void ws2812_main(void);
// -----------------------------------------------------------

#endif // WS2812_H