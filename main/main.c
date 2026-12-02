#define LOG_LOCAL_LEVEL ESP_LOG_NONE //ログレベル変更
#include "esp_log.h"
#include <stdio.h>
#include "esp_log.h"
#include "driver/gpio.h"
#include "Button.h"
#define BUTTON_NUM 2 // ボタンの数を定義
static const char *TAG = "main";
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

custom_button_t Buttons[BUTTON_NUM] = {
    {GPIO_NUM_43, BUTTON_PRESS_DOWN, 0, action_button1_press},
    {GPIO_NUM_43, BUTTON_PRESS_UP, 0, action_button1_press}
};

joystick_config_t Joysticks[2] = {
    {ADC_CHANNEL_0}, // X軸
    {ADC_CHANNEL_3}  // Y軸
};

void app_main(void)
{
    gpio_set_direction(GPIO_NUM_21, GPIO_MODE_OUTPUT);
    buttons_init(Buttons, BUTTON_NUM);
    
}
