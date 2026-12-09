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
// 特殊色定義（色相 0〜359 の範囲外の値を割り当て）
#define WS2812_COLOR_OFF    (0xFFFFFFFFUL)
#define WS2812_COLOR_WHITE  (0xFFFFFFFEUL)

// RGB LED色構造体
typedef struct {
    uint32_t val;
    const char *p_str;
} rgb_led_color_t;

// RGB LED色構造体テーブル
extern const rgb_led_color_t g_rgb_color_tbl[];

void ws2812_init(void);
void ws2812_set_color(uint32_t color_val);
void ws2812_main(void);
// -----------------------------------------------------------

#endif // WS2812_H