# ESP32-S31 評価F/W個人開発

## 開発環境

- 基板
    - `ESP32-S31 Function Coreboard-1`
    - `Weact ESP32-S31-A CoreBoard`
- SDK
    - ESP-IDF v6.1.1
- OS
    - FreeRTOS
- 最適化
    - `-Os` (サイズ優先)

## ファームウェア構成

- CPU
    - HP Core 0
        - クロック: 320MHz
        - FreeRTOS
            - タスク: `core0_task`
                - 周期: TBD
                - 処理
                    - WS2812のRGB LEDの制御
    - HP Core 1
        - クロック: 320MHz
        - FreeRTOS
            - タスク: `core1_task`
                - 周期: TBD
                - 処理
                    - 単精度FPUと浮動小数の計算能力の評価用にマンデルブロ集合をASCIIで描画
                    - 一定周期(TBD)後にDeepSleep(LP Coreで起床)
    - LP Core
        - クロック: 40MHz
        - 周期: 1秒周期動作
        - OS: 無し
        - メインループ `main()`
            - 一定周期(TBD)でHP Coreを起床
- UART
  - 115200 bps 8N1
  - `printf()`をUARTにポーティング済み