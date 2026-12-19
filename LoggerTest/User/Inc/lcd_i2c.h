#include "stdio.h"
#include "string.h"
#include "stdint.h"
#include "main.h"
#include "i2c.h"
#include <stdint.h>

#define LCD_ADDR (0x27 << 1)

typedef struct LcdDisplay {
    I2C_HandleTypeDef* hi2c;
    void (*init)(struct LcdDisplay* self);
    void (*clear)(struct LcdDisplay* self);
    void (*set_cursor)(struct LcdDisplay* self, uint8_t, uint8_t);
    void (*send_string)(struct LcdDisplay* self, const char*);
} LcdDisplay;

void LcdDisplay_Init(LcdDisplay* disp, I2C_HandleTypeDef* hi2c_arg);

/*
void lcd_init(void);
void lcd_clear(void);
void lcd_set_cursor(uint8_t row, uint8_t col);
void lcd_send_string(const char *str);
*/