#pragma once

#include "main.h"
#include <stdint.h>
#include "lcd_i2c.h"
#include "stdbool.h"

typedef struct Menu {
    const char * const *options;
    uint32_t *data;
    uint16_t num_of_opt; 
    uint8_t prev_opt;
    uint8_t curr_opt;
    LcdDisplay *disp;
    TIM_HandleTypeDef *htim;
    uint8_t prev_btn_state;
    uint8_t curr_btn_state;
    bool mode;
    uint8_t prev_val;
    uint8_t curr_val;
} Menu;

void Menu_Init(Menu *menu_arg, LcdDisplay *disp_arg, TIM_HandleTypeDef *htim_arg, const char * const *options_arg, uint32_t *data_arg, uint16_t count);
void menu_update(Menu *menu_arg);