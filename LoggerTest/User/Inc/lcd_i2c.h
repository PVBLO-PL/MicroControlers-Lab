#pragma once

#include "stdio.h"
#include "string.h"
#include "stdint.h"
#include "main.h"
#include "i2c.h"

typedef struct LcdDisplay {
    I2C_HandleTypeDef* hi2c;
    uint8_t addr;
} LcdDisplay;

HAL_StatusTypeDef LcdDisplay_Init(LcdDisplay* disp, I2C_HandleTypeDef* hi2c_arg, uint8_t addr_arg);

void lcd_clear(LcdDisplay* disp);
void lcd_set_cursor(LcdDisplay* disp, uint8_t row, uint8_t col);
void lcd_send_string(LcdDisplay* disp, const char *str);
void lcd_clear_cell(LcdDisplay *self, uint8_t row, uint8_t col);
