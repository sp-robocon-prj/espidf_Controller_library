#include <stdio.h>
#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "Button.h"
#include "Joystick.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#ifndef BTN1_GPIO
#if CONFIG_IDF_TARGET_ESP32S3
#define BTN1_GPIO           GPIO_NUM_43
#else
#define BTN1_GPIO           GPIO_NUM_9
#endif
#endif

#ifndef LED_GPIO
#if CONFIG_IDF_TARGET_ESP32S3
#define LED_GPIO            GPIO_NUM_21
#else
#define LED_GPIO            GPIO_NUM_8
#endif
#endif

#ifndef JOY_LX_CH
#if CONFIG_IDF_TARGET_ESP32S3
#define JOY_LX_CH           ADC1_GPIO3_CHANNEL
#define JOY_LY_CH           ADC1_GPIO4_CHANNEL
#define JOY_RX_CH           ADC1_GPIO5_CHANNEL
#define JOY_RY_CH           ADC1_GPIO6_CHANNEL
#else
#define JOY_LX_CH           ADC1_GPIO1_CHANNEL
#define JOY_LY_CH           ADC1_GPIO2_CHANNEL
#define JOY_RX_CH           ADC1_GPIO3_CHANNEL
#define JOY_RY_CH           ADC1_GPIO4_CHANNEL
#endif
#endif

#define BUTTON_NUM 2 // ボタンの数を定義
static const char *TAG = "main";

// ボタンのコールバック関数
void action_button1_press(void *arg, void *btn)
{
    button_handle_t button_dev = (button_handle_t)arg;
    custom_button_t *button = (custom_button_t *)btn;
    if (button->button_type == BUTTON_PRESS_DOWN) {
        ESP_LOGI(TAG, "Button %d Press Down", button->gpio_num);
        ESP_LOGI(TAG, "Counter: %d", iot_button_get_repeat(button_dev));
        gpio_set_level(LED_GPIO, 1);
    }
    if (button->button_type == BUTTON_PRESS_UP) {
        ESP_LOGI(TAG, "Button %d Press Up", button->gpio_num);
        ESP_LOGI(TAG, "Pressed Time: %ld ms", (long)iot_button_get_pressed_time(button_dev));
        gpio_set_level(LED_GPIO, 0);
    }
}

// ボタンの設定を定義
custom_button_t Buttons[BUTTON_NUM] = {
    { BTN1_GPIO, BUTTON_PRESS_DOWN, 0, action_button1_press },
    { BTN1_GPIO, BUTTON_PRESS_UP,   0, action_button1_press },
};

// ジョイスティックのIDを定義
typedef enum {
    JOY_LX,
    JOY_LY,
    JOY_RX,
    JOY_RY,
    JOY_NUM // 自動で要素数になる
} joystick_id_t;

// ジョイスティックの設定を定義
joystick_config_t Joysticks[JOY_NUM] = {
    [JOY_LX] = { .channel = JOY_LX_CH },                                             // デフォルト (deadzone=100, 0〜4095, gain=0.2)
    [JOY_LY] = { .channel = JOY_LY_CH, .deadzone = 150 },                            // デッドゾーン幅を個別指定
    [JOY_RX] = { .channel = JOY_RX_CH, .adc_min = 0, .adc_max = 4095 },              // 実測レンジに合わせて変更可 (例: 300〜3800)
    [JOY_RY] = { .channel = JOY_RY_CH, .gain = 0.5f },                               // ゲイン倍率を個別指定 (未指定時は 0.2)
};

void app_main(void)
{
    ESP_ERROR_CHECK(gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(buttons_init(Buttons, BUTTON_NUM));   // ボタンの初期化
    ESP_ERROR_CHECK(joysticks_init(Joysticks, JOY_NUM));  // ジョイスティックの初期化

    while (1) {
        if (joysticks_read(Joysticks, JOY_NUM) == ESP_OK) { // 生値(val)・正規化値(norm_val)・ゲイン適用値(gain_val)を読み取る
            printf("LX: raw=%4d norm=%4d gain=%4d | LY: raw=%4d norm=%4d gain=%4d | RX: raw=%4d norm=%4d gain=%4d | RY: raw=%4d norm=%4d gain=%4d\n",
                   Joysticks[JOY_LX].val, Joysticks[JOY_LX].norm_val, Joysticks[JOY_LX].gain_val,
                   Joysticks[JOY_LY].val, Joysticks[JOY_LY].norm_val, Joysticks[JOY_LY].gain_val,
                   Joysticks[JOY_RX].val, Joysticks[JOY_RX].norm_val, Joysticks[JOY_RX].gain_val,
                   Joysticks[JOY_RY].val, Joysticks[JOY_RY].norm_val, Joysticks[JOY_RY].gain_val);
        }
        vTaskDelay(pdMS_TO_TICKS(100)); // 100ms待機
    }
}
