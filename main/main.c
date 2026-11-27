#include <stdio.h>
#include "Button.h"
#define BUTTON_NUM 2 // ボタンの数を定義

void action_button1_press(void *arg,void *btn)
{
    button_handle_t button_dev = (button_handle_t)arg;
    custom_button_t *button = (custom_button_t *)btn;
    if(button->button_type == BUTTON_PRESS_DOWN){
        printf("Button %d Press Down\n", button->gpio_num);
        printf("Counter: %d\n", iot_button_get_repeat(button_dev));

    }
    if(button->button_type == BUTTON_PRESS_UP){
        printf("Button %d Press Up\n", button->gpio_num);
        printf("Pressed Time: %ld ms\n", iot_button_get_pressed_time(button_dev));
    }
}

void action_button2_press_down(void *arg,void *btn)
{
    custom_button_t *button = (custom_button_t *)btn;
    printf("Button %d Press Down\n", button->gpio_num);
}

custom_button_t Buttons[BUTTON_NUM] = {
    {GPIO_NUM_23, BUTTON_PRESS_DOWN, 0, action_button1_press},
    {GPIO_NUM_23, BUTTON_PRESS_UP, 0, action_button1_press}
};

void app_main(void)
{
    buttons_init(Buttons, BUTTON_NUM);
}
