#pragma once

#include "main.h"
#include "lcd_i2c.h"
#include "stdbool.h"
#include "cmsis_os2.h"

typedef struct Menu {
    const char * const *options;
    uint32_t *data;
    uint16_t num_of_opt; 
    uint8_t prev_opt;
    uint8_t curr_opt;
    LcdDisplay *disp;
    TIM_HandleTypeDef *htim;
    bool mode;
    uint32_t prev_val;
    uint32_t curr_val;
    GPIO_PinState btn_stable_state;
    GPIO_PinState btn_last_raw;
    uint32_t btn_last_change_tick;
} Menu;

void menu_init(Menu *menu_arg, LcdDisplay *disp_arg, TIM_HandleTypeDef *htim_arg, const char * const *options_arg, uint32_t *data_arg, uint16_t count);
void menu_update(Menu *menu_arg);