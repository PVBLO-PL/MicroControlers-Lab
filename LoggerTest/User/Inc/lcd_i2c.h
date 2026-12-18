#include "stdio.h"
#include "string.h"
#include "stdint.h"
#include "main.h"
#include "i2c.h"

#define LCD_ADDR (0x27 << 1)

void lcd_init(void);
void lcd_clear(void);
void lcd_set_cursor(uint8_t row, uint8_t col);
void lcd_send_string(const char *str);