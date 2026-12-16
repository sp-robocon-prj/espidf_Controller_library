#define LOG_LOCAL_LEVEL ESP_LOG_NONE //ログレベル変更
#include "esp_log.h"
#include <stdio.h>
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
        ESP_LOGI(TAG, "Button %d Press Down\n", button->gpio_num);
        ESP_LOGI(TAG, "Counter: %d\n", iot_button_get_repeat(button_dev));
        gpio_set_level(LED_GPIO, 1);
    }
    if (button->button_type == BUTTON_PRESS_UP) {
        ESP_LOGI(TAG, "Button %d Press Up\n", button->gpio_num);
        ESP_LOGI(TAG, "Pressed Time: %ld ms\n", (long)iot_button_get_pressed_time(button_dev));
        gpio_set_level(LED_GPIO, 0);
    }
}

void action_button2_press_down(void *arg, void *btn)
{
    custom_button_t *button = (custom_button_t *)btn;
    ESP_LOGI(TAG, "Button %d Press Down\n", button->gpio_num);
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
    [JOY_LX] = { .channel = JOY_LX_CH }, // X軸
    [JOY_LY] = { .channel = JOY_LY_CH }, // Y軸
    [JOY_RX] = { .channel = JOY_RX_CH }, // X軸
    [JOY_RY] = { .channel = JOY_RY_CH }, // Y軸
};

void app_main(void)
{
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
    buttons_init(Buttons, BUTTON_NUM);  // ボタンの初期化
    joysticks_init(Joysticks, JOY_NUM); // ジョイスティックの初期化
    while (1) {
        joysticks_read(Joysticks, JOY_NUM); // 生値(val)と正規化値(norm_val)を読み取る
        printf("LX: raw=%d norm=%d | LY: raw=%d norm=%d\n",
               Joysticks[JOY_LX].val, Joysticks[JOY_LX].norm_val,
               Joysticks[JOY_LY].val, Joysticks[JOY_LY].norm_val);
        vTaskDelay(pdMS_TO_TICKS(100)); // 100ms待機
    }
}
