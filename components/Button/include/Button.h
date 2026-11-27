#pragma once

#ifdef __cplusplus
extern "C" {
#endif


#include <stdio.h>
#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "iot_button.h"
#include "button_gpio.h"
/**
 * @brief 各ボタンの個別設定情報をまとめる構造体
*/
typedef struct {
    gpio_num_t gpio_num;        // GPIOピン番号
    button_event_t button_type; // 監視するイベント (例: BUTTON_PRESS_DOWN)
    uint8_t active_level;       // 0: INPUT_PULLUP, 1: INPUT
    button_cb_t cb;             // コールバック関数
} custom_button_t;

/**
 * @brief 単一のボタンを初期化し、イベントコールバックを登録する
 * 
 * @param btn 初期化するボタン設定構造体へのポインタ
 * @return esp_err_t ESP_OK: 成功, その他: 失敗
 */
esp_err_t button_init(custom_button_t *btn);



/**
 * @brief 複数のボタンを初期化し、イベントコールバックを登録する
 * 
 * @param btn 初期化するボタン設定構造体へのポインタ
 * @param num_buttons 初期化するボタンの数
 * @return esp_err_t ESP_OK: 成功, その他: 失敗
 */
esp_err_t buttons_init(custom_button_t *btn, size_t num_buttons);

#ifdef __cplusplus
}
#endif