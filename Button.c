#include <stdio.h>
#include "Button.h"
#include "esp_err.h"
static const char *TAG = "Button";
esp_err_t button_init(custom_button_t *btn) {
    if (btn == NULL) {
        ESP_LOGE(TAG, "ボタンポインタがNULLです");
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "ボタンを初期化しています: GPIO%d", btn->gpio_num);

    button_config_t btn_cfg = {0};
    button_gpio_config_t gpio_cfg = {
        .gpio_num = btn->gpio_num,
        .active_level = btn->active_level,
    };
    button_handle_t handle = NULL;
    esp_err_t ret = iot_button_new_gpio_device(&btn_cfg, &gpio_cfg, &handle);
    if (ret != ESP_OK || handle == NULL) {
        ESP_LOGE(TAG, "ボタンの初期化に失敗しました: GPIO%d, エラーコード: %s", btn->gpio_num, esp_err_to_name(ret));
        return ESP_FAIL;
    }
    ret = iot_button_register_cb(handle, btn->button_type, NULL, btn->cb, btn);
    if (ESP_OK != ret) {
        ESP_LOGE(TAG, "ボタンのコールバック登録に失敗しました: GPIO%d, エラーコード: %s", btn->gpio_num, esp_err_to_name(ret));
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "ボタンの初期化が完了しました: GPIO%d", btn->gpio_num);
    return ESP_OK;
}

esp_err_t buttons_init(custom_button_t *btn, size_t num_buttons) {
    if (btn == NULL) {
        ESP_LOGE(TAG, "ボタンポインタがNULLです");
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "複数ボタンの初期化を開始します");
    for (int i = 0; i < num_buttons; i++) {
        esp_err_t ret = button_init(&btn[i]);
        if (ESP_OK != ret) {
            ESP_LOGE(TAG, "ボタンの初期化に失敗しました: GPIO%d, エラーコード: %s", btn[i].gpio_num, esp_err_to_name(ret));
            return ESP_FAIL;
        }
    }
    ESP_LOGI(TAG, "複数ボタンの初期化が完了しました");
    return ESP_OK;
}