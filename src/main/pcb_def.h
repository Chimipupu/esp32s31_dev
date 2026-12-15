/**
 * @file pcb_def.h
 * @author Chimipupu(https://github.com/Chimipupu)
 * @brief ESP32-S31 基板定義
 * @version 0.1
 * @date 2026-12-09
 * @copyright Copyright (c) 2026 Chimipupu All Rights Reserved.
 */
#ifndef PCB_DEF_H
#define PCB_DEF_H

// --------------------------------------------------------------------------------------
#define TAG               "[UART]"
#define ERR_TAG           "[ERR]"
#define HP_CPU_TAG        "HP_CPU"

/* UART0 */
#define UART_PORT               UART_NUM_0
#define UART_TX_GPIO            GPIO_NUM_58
#define UART_RX_GPIO            GPIO_NUM_59
#define UART_BAUD_RATE          115200

/* WS2812 */
#if 0
// ESP32-S31 Function Coreboard-1のWS2812ピン = GPIO60
#define WS2812_GPIO             GPIO_NUM_60
#else
// Weact ESP32-S31-A CoreBoardのWS2812ピン = GPIO42
#define WS2812_GPIO             GPIO_NUM_42
#endif
#define WS2812_LED_NUM          1
#define WS2812_BRIGHTNESS       20

/* WS2812: RMT 10MHz, 1tick = 0.1us */
#define RMT_RESOLUTION_HZ       10000000
#define WS2812_T0H_TICKS        3               /* 0.3us */
#define WS2812_T0L_TICKS        9               /* 0.9us */
#define WS2812_T1H_TICKS        9               /* 0.9us */
#define WS2812_T1L_TICKS        3               /* 0.3us */
#define WS2812_RESET_US         80              /* >50us */

// --------------------------------------------------------------------------------------

#endif // PCB_DEF_H