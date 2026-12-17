#include <math.h>
#include "Joystick.h"
#include "esp_log.h"

static const char *TAG = "Joystick";

/**
 * @brief ADC1の共有ハンドル
 */
static adc_oneshot_unit_handle_t s_adc1_handle = NULL;

static int joystick_apply_gain(int norm_val, float gain)
{
    if (!isfinite(gain) || gain <= 0.0f) {
        return 0;
    }
    float scaled = (float)norm_val * gain;
    if (scaled >= (float)JOYSTICK_NORM_MAX) {
        return JOYSTICK_NORM_MAX;
    }
    if (scaled <= (float)JOYSTICK_NORM_MIN) {
        return JOYSTICK_NORM_MIN;
    }
    return (scaled >= 0.0f) ? (int)(scaled + 0.5f) : (int)(scaled - 0.5f);
}

static int joystick_normalize(const joystick_config_t *cfg, int raw)
{
    if (raw >= cfg->deadzone_min && raw <= cfg->deadzone_max) {
        return 0;
    }

    if (raw > cfg->deadzone_max) {
        int span = cfg->adc_max - cfg->deadzone_max;
        if (span <= 0) {
            return JOYSTICK_NORM_MAX;
        }
        int dist = raw - cfg->deadzone_max;
        if (dist >= span) {
            return JOYSTICK_NORM_MAX;
        }
        int norm = (dist * JOYSTICK_NORM_MAX + span / 2) / span;
        return (norm > JOYSTICK_NORM_MAX) ? JOYSTICK_NORM_MAX : norm;
    }

    int span = cfg->deadzone_min - cfg->adc_min;
    if (span <= 0) {
        return JOYSTICK_NORM_MIN;
    }
    int dist = cfg->deadzone_min - raw;
    if (dist >= span) {
        return JOYSTICK_NORM_MIN;
    }
    int mag = (dist * JOYSTICK_NORM_MAX + span / 2) / span;
    if (mag > JOYSTICK_NORM_MAX) {
        mag = JOYSTICK_NORM_MAX;
    }
    return -mag;
}

esp_err_t joystick_init(joystick_config_t *cfg)
{
    if (cfg == NULL) {
        ESP_LOGE(TAG, "ジョイスティック設定ポインタがNULLです");
        return ESP_ERR_INVALID_ARG;
    }
    int adc_min = cfg->adc_min;
    int adc_max = cfg->adc_max;
    if (cfg->adc_min < JOYSTICK_DEFAULT_ADC_MIN || cfg->adc_min > JOYSTICK_DEFAULT_ADC_MAX) {
        ESP_LOGE(TAG, "ADC最小値が不正です: %d", cfg->adc_min);
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->adc_max < JOYSTICK_DEFAULT_ADC_MIN || cfg->adc_max > JOYSTICK_DEFAULT_ADC_MAX) {
        ESP_LOGE(TAG, "ADC最大値が不正です: %d", cfg->adc_max);
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->deadzone < JOYSTICK_DEFAULT_ADC_MIN || cfg->deadzone > JOYSTICK_DEFAULT_ADC_MAX) {
        ESP_LOGE(TAG, "デッドゾーン幅が不正です: %d", cfg->deadzone);
        return ESP_ERR_INVALID_ARG;
    }
    if (!isfinite(cfg->gain) || cfg->gain < 0.0f) {
        ESP_LOGE(TAG, "ゲイン倍率が不正です: %f", (double)cfg->gain);
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->adc_min == 0) {
        adc_min = JOYSTICK_DEFAULT_ADC_MIN;
    }
    if (cfg->adc_max == 0) {
        adc_max = JOYSTICK_DEFAULT_ADC_MAX;
    }
    if (adc_min >= adc_max){
        ESP_LOGE(TAG, "ADC最小値が最大値以上です: min=%d max=%d", adc_min, adc_max);
        return ESP_ERR_INVALID_ARG;
    }
    if (s_adc1_handle == NULL) {
        adc_oneshot_unit_init_cfg_t init_config = {
            .unit_id = ADC_UNIT_1,
            .ulp_mode = ADC_ULP_MODE_DISABLE,
        };
        esp_err_t ret = adc_oneshot_new_unit(&init_config, &s_adc1_handle);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "ADC1の初期化に失敗しました: %s", esp_err_to_name(ret));
            s_adc1_handle = NULL;
            return ret;
        }
        ESP_LOGI(TAG, "ADC1のハンドルを作成しました");
    }

    adc_oneshot_chan_cfg_t chan_config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };
    esp_err_t ret = adc_oneshot_config_channel(s_adc1_handle, cfg->channel, &chan_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "ADC1 CH%dの設定に失敗しました: %s", cfg->channel, esp_err_to_name(ret));
        return ret;
    }
    int center_val = 0;
    int center_count = 0;
    int center_average = 0;
    for (int i = 0; i < 10; i++) {
        esp_err_t read_ret = adc_oneshot_read(s_adc1_handle, cfg->channel, &center_val);
        if (read_ret != ESP_OK) {
            ESP_LOGE(TAG, "ジョイスティックのニュートラル値の読み取りに失敗しました: %s", esp_err_to_name(read_ret));
            return read_ret;
        }
        center_count += center_val;
    }
    center_average = center_count / 10;
    if (center_average < adc_min || center_average > adc_max) {
        ESP_LOGE(TAG, "ジョイスティックのニュートラル値がADC範囲外です: %d (ADC範囲: %d〜%d)", center_average, adc_min, adc_max);
        return ESP_ERR_INVALID_STATE;
    }
    cfg->adc_handle = s_adc1_handle;
    ESP_LOGI(TAG, "ジョイスティックを初期化しました: ADC1 CH%d", cfg->channel);
    cfg->center_val = center_average;
    if (cfg->deadzone == 0) {
        cfg->deadzone = JOYSTICK_DEFAULT_DEADZONE;
    }
    if (cfg->gain == 0.0f) {
        cfg->gain = JOYSTICK_DEFAULT_GAIN;
    }
    cfg->adc_min = adc_min;
    cfg->adc_max = adc_max;
    cfg->deadzone_min = cfg->center_val - cfg->deadzone;
    if (cfg->deadzone_min < cfg->adc_min) {
        cfg->deadzone_min = cfg->adc_min;
    }
    cfg->deadzone_max = cfg->center_val + cfg->deadzone;
    if (cfg->deadzone_max > cfg->adc_max) {
        cfg->deadzone_max = cfg->adc_max;
    }

    cfg->val = cfg->center_val;
    cfg->norm_val = 0;
    cfg->gain_val = 0;
    return ESP_OK;
}

esp_err_t joysticks_init(joystick_config_t *cfgs, size_t num_channels)
{
    if (cfgs == NULL || num_channels == 0) {
        ESP_LOGE(TAG, "引数が不正です");
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "複数ジョイスティック(%u ch)の初期化を開始します", (unsigned)num_channels);
    for (size_t i = 0; i < num_channels; i++) {
        esp_err_t ret = joystick_init(&cfgs[i]);
        if (ret != ESP_OK) {
            return ret;
        }
    }
    ESP_LOGI(TAG, "複数ジョイスティックの初期化が完了しました");
    return ESP_OK;
}

esp_err_t joystick_read_raw(joystick_config_t *cfg)
{
    if (cfg == NULL) {
        ESP_LOGE(TAG, "ジョイスティック設定ポインタがNULLです");
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->adc_handle == NULL) {
        ESP_LOGE(TAG, "ジョイスティックのADCハンドルが未初期化です");
        return ESP_ERR_INVALID_STATE;
    }
    int raw = 0;
    esp_err_t ret = adc_oneshot_read(cfg->adc_handle, cfg->channel, &raw);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "ADCチャンネル%dの読み取りに失敗しました: %s",
                 cfg->channel, esp_err_to_name(ret));
        return ret;
    }

    cfg->val = raw;
    return ESP_OK;
}

esp_err_t joysticks_read_raw(joystick_config_t *cfgs, size_t num_channels)
{
    if (cfgs == NULL || num_channels == 0) {
        ESP_LOGE(TAG, "引数が不正です");
        return ESP_ERR_INVALID_ARG;
    }

    for (size_t i = 0; i < num_channels; i++) {
        esp_err_t ret = joystick_read_raw(&cfgs[i]);
        if (ret != ESP_OK) {
            return ret;
        }
    }
    return ESP_OK;
}

esp_err_t joystick_read(joystick_config_t *cfg)
{
    esp_err_t ret = joystick_read_raw(cfg);
    if (ret != ESP_OK) {
        return ret;
    }

    cfg->norm_val = joystick_normalize(cfg, cfg->val);
    cfg->gain_val = joystick_apply_gain(cfg->norm_val, cfg->gain);
    return ESP_OK;
}

esp_err_t joysticks_read(joystick_config_t *cfgs, size_t num_channels)
{
    if (cfgs == NULL || num_channels == 0) {
        ESP_LOGE(TAG, "引数が不正です");
        return ESP_ERR_INVALID_ARG;
    }

    for (size_t i = 0; i < num_channels; i++) {
        esp_err_t ret = joystick_read(&cfgs[i]);
        if (ret != ESP_OK) {
            return ret;
        }
    }
    return ESP_OK;
}
