#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include "esp_err.h"
#include "esp_adc/adc_oneshot.h"
#include "soc/adc_channel.h"

#define JOYSTICK_DEFAULT_ADC_MIN            0      ///< 12bit ADCの最小生値
#define JOYSTICK_DEFAULT_ADC_MAX            4095   ///< 12bit ADCの最大生値
#define JOYSTICK_DEFAULT_DEADZONE   100    ///< deadzone未指定(0)時に適用されるデフォルトのデッドゾーン幅
#define JOYSTICK_DEFAULT_GAIN       0.2f   ///< gain未指定(0)時に適用されるデフォルトのゲイン倍率
#define JOYSTICK_NORM_MIN           (-100) ///< 正規化値の最小値
#define JOYSTICK_NORM_MAX           100    ///< 正規化値の最大値

/**
 * @brief 各ジョイスティック軸の個別設定情報をまとめる構造体
 */
typedef struct {
    adc_channel_t channel;                 ///< ジョイスティックのADCチャンネル (ADC_UNIT_1)
    int deadzone;                          ///< デッドゾーン幅 (0または未指定時はデフォルト100を使用)
    int adc_min;                           ///< ジョイスティックのADC生値の最小値 (0または未指定時はデフォルトの0を使用)
    int adc_max;                           ///< ジョイスティックのADC生値の最大値 (0または未指定時はデフォルトの4095を使用)
    float gain;                            ///< gain_val算出時の倍率 (0または未指定時はデフォルト0.2を使用、正の値で指定)
    int center_val;                        ///< ジョイスティックのニュートラル中央値(初回起動時に計測した値)
    int deadzone_min;                      ///< ジョイスティックのデッドゾーンの下限値 (初期化時に自動設定)
    int deadzone_max;                      ///< ジョイスティックのデッドゾーンの上限値 (初期化時に自動設定)
    int val;                               ///< ジョイスティックのADC生値 (0〜4095、デッドゾーン未適用)
    int norm_val;                          ///< デッドゾーン適用済みの正規化値 (-100〜100)
    int gain_val;                          ///< ゲイン倍率(gain)適用済みの正規化値 (-100〜100にクランプ、デフォルト0.2倍時は-20〜20)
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
 * @brief 単一のジョイスティック軸のADC生値（デッドゾーンなし）を読み取り、cfg->val に反映する
 *
 * @param cfg 読み取るジョイスティック設定構造体へのポインタ
 * @return esp_err_t ESP_OK: 成功, その他: 失敗
 */
esp_err_t joystick_read_raw(joystick_config_t *cfg);

/**
 * @brief 複数のジョイスティック軸のADC生値（デッドゾーンなし）を一括で読み取り、cfgs[i].val に反映する
 *
 * @param cfgs 読み取るジョイスティック設定構造体配列へのポインタ
 * @param num_channels 読み取るチャンネル数
 * @return esp_err_t ESP_OK: 成功, その他: 失敗
 */
esp_err_t joysticks_read_raw(joystick_config_t *cfgs, size_t num_channels);

/**
 * @brief 単一のジョイスティック軸を読み取り、ADC生値(cfg->val)、正規化値(cfg->norm_val: -100〜100)、
 *        およびゲイン倍率適用値(cfg->gain_val: -100〜100にクランプ)を更新する
 *
 * @param cfg 読み取るジョイスティック設定構造体へのポインタ
 * @return esp_err_t ESP_OK: 成功, その他: 失敗
 */
esp_err_t joystick_read(joystick_config_t *cfg);

/**
 * @brief 複数のジョイスティック軸を一括で読み取り、各要素のADC生値(val)、正規化値(norm_val: -100〜100)、
 *        およびゲイン倍率適用値(gain_val: -100〜100にクランプ)を更新する
 *
 * @param cfgs 読み取るジョイスティック設定構造体配列へのポインタ
 * @param num_channels 読み取るチャンネル数
 * @return esp_err_t ESP_OK: 成功, その他: 失敗
 */
esp_err_t joysticks_read(joystick_config_t *cfgs, size_t num_channels);

#ifdef __cplusplus
}
#endif
