#include "menu.h"
#include <stdio.h>
#include "string.h"

static void menu_disp(Menu *menu_arg) {
    for (uint16_t i = 0; i < menu_arg->num_of_opt; i++) {
        lcd_set_cursor(menu_arg->disp, i, 0);
        if (i == 0) {
            lcd_send_string(menu_arg->disp, "> ");
        }
        else {
            lcd_send_string(menu_arg->disp, "  ");
        }
        lcd_send_string(menu_arg->disp, menu_arg->options[i]);
        char buff[10];
        snprintf(buff, sizeof(buff), ": %ld", menu_arg->data[i]);
        lcd_send_string(menu_arg->disp, buff);
    }
}


static void menu_update_disp(Menu *menu_arg, uint32_t change) {
    if (change == 0) {
        lcd_clear_cell(menu_arg->disp, menu_arg->prev_opt, 0);
        lcd_set_cursor(menu_arg->disp, menu_arg->curr_opt, 0);
        lcd_send_string(menu_arg->disp, ">");
    }
    else {
        size_t start = strlen(menu_arg->options[menu_arg->curr_btn_state]) + 4;
        for (uint16_t i = start; i < 20; i++) {
            lcd_clear_cell(menu_arg->disp, menu_arg->curr_opt, i);
        }
        lcd_set_cursor(menu_arg->disp, menu_arg->curr_opt, start);
        char buff[10];
        snprintf(buff, sizeof(buff), "%ld", menu_arg->data[menu_arg->curr_opt] += change);
        lcd_send_string(menu_arg->disp, buff);
    }
}

static uint8_t encoder_button_pressed(void) {
    static GPIO_PinState stable_state = GPIO_PIN_SET; // Pull-up: 1 = released
    static GPIO_PinState last_raw = GPIO_PIN_SET;
    static uint32_t last_change_ms = 0;

    GPIO_PinState raw = HAL_GPIO_ReadPin(Encoder_Btn_GPIO_Port, Encoder_Btn_Pin);
    uint32_t now = HAL_GetTick();

    if (raw != last_raw) {
        last_change_ms = now;
        last_raw = raw;
    }

    if ((now - last_change_ms) >= 30U && raw != stable_state) {
        stable_state = raw;
        if (stable_state == GPIO_PIN_RESET) {
            return 1;
        }
    }

    return 0;
}

void Menu_Init(Menu *menu_arg, LcdDisplay *disp_arg, TIM_HandleTypeDef *htim_arg, const char *const *options_arg, uint32_t *data_arg, uint16_t count) {
    if (menu_arg == NULL || count > 4) {
        return;
    }

    menu_arg->options = options_arg;
    menu_arg->data = data_arg;
    menu_arg->num_of_opt = count;
    menu_arg->curr_opt = 0;
    menu_arg->prev_opt = 0;
    menu_arg->disp = disp_arg;
    menu_arg->htim = htim_arg;
    menu_arg->prev_btn_state = 0;
    menu_arg->curr_btn_state = 0;
    menu_arg->mode = false;
    menu_arg->prev_val = 0;
    menu_arg->curr_val = 0;
    menu_disp(menu_arg);
}

void menu_update(Menu *menu_arg) {
    menu_arg->curr_btn_state = encoder_button_pressed();
    if (menu_arg->curr_btn_state != menu_arg->prev_btn_state && menu_arg->curr_btn_state == 1) {
        menu_arg->mode = !menu_arg->mode;
    }
    if (!menu_arg->mode) {
        menu_arg->curr_opt = (__HAL_TIM_GET_COUNTER(menu_arg->htim) / 4) % menu_arg->num_of_opt;
        if (menu_arg->curr_opt != menu_arg->prev_opt) {
            menu_update_disp(menu_arg, 0);
        }
        menu_arg->prev_opt = menu_arg->curr_opt;
    }
    else {
        menu_arg->curr_val = __HAL_TIM_GET_COUNTER(menu_arg->htim) / 4;
        if (menu_arg->curr_val != menu_arg->prev_val) {
            if (__HAL_TIM_IS_TIM_COUNTING_DOWN(menu_arg->htim)) {
                menu_update_disp(menu_arg, -1);
            }
            else {
                menu_update_disp(menu_arg, 1);
            }
        }
        menu_arg->prev_val = menu_arg->curr_val;
    }
}