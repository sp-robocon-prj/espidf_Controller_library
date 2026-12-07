#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include "esp_err.h"
#include "esp_adc/adc_oneshot.h"
#include "soc/adc_channel.h"

/**
 * @brief 各ジョイスティック軸の個別設定情報をまとめる構造体
 */
typedef struct {
    adc_channel_t channel;                 ///< ジョイスティックのADCチャンネル (ADC_UNIT_1)
    int center_val;                        ///< ジョイスティックのニュートラル中央値(初回起動時に計測した値)
    int deadzone_min;                      ///< ジョイスティックのデッドゾーンの最小値
    int deadzone_max;                      ///< ジョイスティックのデッドゾーンの最大値
    int val;                               ///< ジョイスティックの現在の値
    adc_oneshot_unit_handle_t adc_handle;  ///< ADC1ハンドル (初期化時に自動設定)
} joystick_config_t;

/**
 * @brief 単一のジョイスティック軸を初期化する
 *        ADC1ハンドルは内部で初回のみ生成され、全チャンネルで使い回される
 *
 * @param cfg 初期化するジョイスティック設定構造体へのポインタ
 * @return esp_err_t ESP_OK: 成功, その他: 失敗
 */
esp_err_t joystick_init(joystick_config_t *cfg);

/**
 * @brief 複数のジョイスティック軸を一括で初期化する
 *
 * @param cfgs 初期化するジョイスティック設定構造体配列へのポインタ
 * @param num_channels 初期化するチャンネル数
 * @return esp_err_t ESP_OK: 成功, その他: 失敗
 */
 
esp_err_t joysticks_init(joystick_config_t *cfgs, size_t num_channels);

/**
 * @brief 複数のジョイスティック軸のADC生値を一括で読み取り、cfgs[i].val に反映する
 *
 * @param cfgs 読み取るジョイスティック設定構造体配列へのポインタ
 * @param num_channels 読み取るチャンネル数
 * @return esp_err_t ESP_OK: 成功, その他: 失敗
 */
esp_err_t joysticks_read_raw(joystick_config_t *cfgs, size_t num_channels);
/**
 * @brief ジョイスティック軸のADC生値を読み取り、cfg->val に反映する
 *
 * @param cfg 読み取るジョイスティック設定構造体へのポインタ
 * @return esp_err_t ESP_OK: 成功, その他: 失敗
 */
esp_err_t joystick_read_raw(joystick_config_t *cfg);

#ifdef __cplusplus
}
#endif


