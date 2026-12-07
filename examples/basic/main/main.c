#define LOG_LOCAL_LEVEL ESP_LOG_NONE //ログレベル変更
#include "esp_log.h"
#include <stdio.h>
#include "driver/gpio.h"
#include "Button.h"
#include "Joystick.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BUTTON_NUM 2 // ボタンの数を定義
static const char *TAG = "main";
// ボタンのコールバック関数
void action_button1_press(void *arg,void *btn)
{
    button_handle_t button_dev = (button_handle_t)arg;
    custom_button_t *button = (custom_button_t *)btn;
    if(button->button_type == BUTTON_PRESS_DOWN){
        ESP_LOGI(TAG, "Button %d Press Down\n", button->gpio_num);
        ESP_LOGI(TAG, "Counter: %d\n", iot_button_get_repeat(button_dev));
        gpio_set_level(GPIO_NUM_21, 1); // GPIO21をHIGHに設定

    }
    if(button->button_type == BUTTON_PRESS_UP){
        ESP_LOGI(TAG, "Button %d Press Up\n", button->gpio_num);
        ESP_LOGI(TAG, "Pressed Time: %ld ms\n", iot_button_get_pressed_time(button_dev));
        gpio_set_level(GPIO_NUM_21, 0); // GPIO21をLOWに設定
    }
}

void action_button2_press_down(void *arg,void *btn)
{
    custom_button_t *button = (custom_button_t *)btn;
    ESP_LOGI(TAG, "Button %d Press Down\n", button->gpio_num);
}
// ボタンの設定を定義
custom_button_t Buttons[BUTTON_NUM] = {
    {GPIO_NUM_43, BUTTON_PRESS_DOWN, 0, action_button1_press},
    {GPIO_NUM_43, BUTTON_PRESS_UP, 0, action_button1_press}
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
    [JOY_LX] = {ADC1_GPIO3_CHANNEL}, // X軸
    [JOY_LY] = {ADC1_GPIO4_CHANNEL}, // Y軸
    [JOY_RX] = {ADC1_GPIO5_CHANNEL}, // X軸
    [JOY_RY] = {ADC1_GPIO6_CHANNEL}  // Y軸
};

void app_main(void)
{
    gpio_set_direction(GPIO_NUM_21, GPIO_MODE_OUTPUT);
    buttons_init(Buttons, BUTTON_NUM);  // ボタンの初期化
    joysticks_init(Joysticks, JOY_NUM);// ジョイスティックの初期化
    joysticks_read_raw(Joysticks, JOY_NUM); // ジョイスティックの値を読み取る
    while (1) {
        joysticks_read_raw(Joysticks, JOY_NUM); // ジョイスティックの値を読み取る
        vTaskDelay(pdMS_TO_TICKS(100)); // 100ms待機
        printf("%d %d\n", Joysticks[JOY_LX].val,Joysticks[JOY_LY].val); // ジョイスティックの値を表示     
    }
}