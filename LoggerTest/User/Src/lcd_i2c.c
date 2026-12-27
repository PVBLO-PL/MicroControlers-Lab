#include "lcd_i2c.h"

static void lcd_send_nibble(LcdDisplay* disp, uint8_t nibble)
{
    if (disp == NULL) {
        return;
    }
    uint8_t data_u = (nibble & 0xF0);
    uint8_t data_t[2];
    data_t[0] = data_u | 0x0C; // BL=1, EN=1, RW=0, RS=0
    data_t[1] = data_u | 0x08; // BL=1, EN=0, RW=0, RS=0
    HAL_I2C_Master_Transmit(disp->hi2c, disp->addr, data_t, 2, 50);
}

static void lcd_write_byte(LcdDisplay* disp, uint8_t val, uint8_t rs)
{
    if (disp == NULL) {
        return;
    }
    uint8_t data_u = (val & 0xF0);
    uint8_t data_l = ((val << 4) & 0xF0);
    uint8_t ctrl = rs ? 0x09 : 0x08; // BL=1 (0x08), RS=1 dla danych (0x01)

    uint8_t data_t[4];
    data_t[0] = data_u | ctrl | 0x04; // EN=1 (starsze 4 bity)
    data_t[1] = data_u | ctrl;        // EN=0
    data_t[2] = data_l | ctrl | 0x04; // EN=1 (młodsze 4 bity)
    data_t[3] = data_l | ctrl;        // EN=0

    HAL_I2C_Master_Transmit(disp->hi2c, disp->addr, data_t, 4, 50);
}

static void lcd_send_cmd(LcdDisplay* disp, uint8_t cmd)
{
    lcd_write_byte(disp, cmd, 0);
    if (cmd == 0x01 || cmd == 0x02) {
        HAL_Delay(2); // clear i home wymagają ponad 1,5 ms
    }
}

static void lcd_send_data(LcdDisplay* disp, uint8_t data)
{
    lcd_write_byte(disp, data, 1);
}

static void lcd_init(LcdDisplay* disp)
{
    if (disp == NULL) {
        return;
    }
    HAL_Delay(50);          // odczekanie po włączeniu zasilania
    lcd_send_nibble(disp, 0x30);
    HAL_Delay(5);
    lcd_send_nibble(disp, 0x30);
    HAL_Delay(1);
    lcd_send_nibble(disp, 0x30);
    HAL_Delay(10);
    lcd_send_nibble(disp, 0x20);  // przełączenie w tryb 4-bitowy
    HAL_Delay(10);

    lcd_send_cmd(disp, 0x28);     // tryb 4-bitowy, 2 linie, czcionka 5x8
    HAL_Delay(1);
    lcd_send_cmd(disp, 0x08);     // wyłączenie ekranu
    HAL_Delay(1);
    lcd_send_cmd(disp, 0x01);     // wyczyszczenie ekranu
    lcd_send_cmd(disp, 0x06);     // kursor przesuwa się w prawo
    HAL_Delay(1);
    lcd_send_cmd(disp, 0x0C);     // włączenie ekranu, bez kursora
    HAL_Delay(1);
}

void lcd_clear(LcdDisplay* disp)
{
    lcd_send_cmd(disp, 0x01);
}

void lcd_set_cursor(LcdDisplay* disp, uint8_t row, uint8_t col)
{
    static const uint8_t row_addrs[4] = {0x80, 0xC0, 0x94, 0xD4};
    if (row >= 4 || col >= 20) {
        return;
    }
    lcd_send_cmd(disp, row_addrs[row] + col);
}

void lcd_send_string(LcdDisplay* disp, const char *str)
{
    while (*str) {
        lcd_send_data(disp, (uint8_t)(*str++));
    }
}

void lcd_clear_cell(LcdDisplay *disp, uint8_t row, uint8_t col)
{
    if (disp == NULL || row >= 4 || col >= 20) {
        return;
    }
    lcd_set_cursor(disp, row, col);
    lcd_send_data(disp, ' ');
}

HAL_StatusTypeDef LcdDisplay_Init(LcdDisplay* disp, I2C_HandleTypeDef* hi2c_arg, uint8_t addr_arg) {
    if (hi2c_arg == NULL || disp == NULL) {
        return HAL_ERROR;
    }
    disp->hi2c = hi2c_arg;
    disp->addr = addr_arg;

    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(disp->hi2c, disp->addr, 3, HAL_MAX_DELAY);
    if (status != HAL_OK) {
        return status;
    }

    lcd_init(disp);
    return HAL_OK;
}