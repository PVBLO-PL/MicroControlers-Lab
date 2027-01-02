#pragma once

#include "stdio.h"
#include "string.h"
#include "main.h"
#include "cmsis_os2.h"

#define LCD_DEFAULT_ADDR (0x27 << 1)

typedef struct LcdDisplay {
    I2C_HandleTypeDef* hi2c;
    uint8_t addr;
    osMutexId_t mutex;
} LcdDisplay;

HAL_StatusTypeDef lcdDisplay_init(LcdDisplay* disp, I2C_HandleTypeDef* hi2c_arg, uint8_t addr_arg);

void lcd_clear(LcdDisplay* disp);
void lcd_set_cursor(LcdDisplay* disp, uint8_t row, uint8_t col);
void lcd_send_string(LcdDisplay* disp, const char *str);
void lcd_clear_cell(LcdDisplay *self, uint8_t row, uint8_t col);
void lcd_print_at(LcdDisplay *self, uint8_t row, uint8_t col, const char *str);
