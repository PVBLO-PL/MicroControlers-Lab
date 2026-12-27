#include "menu.h"
#include "lcd_i2c.h"
#include <stdio.h>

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


static void menu_update_disp(Menu *menu_arg) {
    lcd_clear_cell(menu_arg->disp, menu_arg->prev_opt, 0);
    lcd_set_cursor(menu_arg->disp, menu_arg->curr_opt, 0);
    lcd_send_string(menu_arg->disp, ">");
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
    menu_disp(menu_arg);
}

void menu_update(Menu *menu_arg) {
    menu_arg->curr_opt = (__HAL_TIM_GET_COUNTER(menu_arg->htim) / 4) % menu_arg->num_of_opt;
    if (menu_arg->curr_opt != menu_arg->prev_opt) {
        menu_update_disp(menu_arg);
    }
    menu_arg->prev_opt = menu_arg->curr_opt;
}