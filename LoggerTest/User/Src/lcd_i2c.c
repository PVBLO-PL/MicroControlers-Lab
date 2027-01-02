#include "lcd_i2c.h"

#define LCD_MUTEX_TIMEOUT_MS 100U

static const osMutexAttr_t lcd_mutex_attr = {
    .name = "lcdMutex",
    .attr_bits = osMutexPrioInherit
};

static uint32_t lcd_ms_to_ticks(uint32_t ms)
{
    uint32_t tick_freq = osKernelGetTickFreq();
    return (uint32_t)(((uint64_t)ms * tick_freq + 999U) / 1000U);
}

static void lcd_delay_ms(uint32_t ms)
{
    if (ms == 0U) {
        return;
    }
    if (osKernelGetState() == osKernelRunning) {
        /* +1U gwarantuje odczekanie przynajmniej pełnego czasu ms */
        (void)osDelay(lcd_ms_to_ticks(ms) + 1U);
    } else {
        HAL_Delay(ms);
    }
}

static osStatus_t lcd_lock(LcdDisplay *self, uint32_t timeout_ms)
{
    if (self == NULL) {
        return osErrorParameter;
    }
    if (osKernelGetState() != osKernelRunning) {
        return osOK;
    }
    if (self->mutex == NULL) {
        return osError;
    }
    return osMutexAcquire(self->mutex, lcd_ms_to_ticks(timeout_ms));
}

static void lcd_unlock(LcdDisplay *self)
{
    if (self != NULL && self->mutex != NULL &&
        osKernelGetState() == osKernelRunning) {
        (void)osMutexRelease(self->mutex);
    }
}

static void lcd_send_nibble(LcdDisplay *self, uint8_t nibble)
{
    uint8_t data_u = (nibble & 0xF0);
    uint8_t data_t[2];
    data_t[0] = data_u | 0x0C; // BL=1, EN=1, RW=0, RS=0
    data_t[1] = data_u | 0x08; // BL=1, EN=0, RW=0, RS=0
    HAL_I2C_Master_Transmit(self->hi2c, self->addr, data_t, 2, 50);
}

static void lcd_write_byte(LcdDisplay *self, uint8_t val, uint8_t rs)
{
    uint8_t data_u = (val & 0xF0);
    uint8_t data_l = ((val << 4) & 0xF0);
    uint8_t ctrl = rs ? 0x09 : 0x08;

    uint8_t data_t[4];
    data_t[0] = data_u | ctrl | 0x04;
    data_t[1] = data_u | ctrl;
    data_t[2] = data_l | ctrl | 0x04;
    data_t[3] = data_l | ctrl;

    HAL_I2C_Master_Transmit(self->hi2c, self->addr, data_t, 4, 50);
}

static void lcd_send_cmd_unlocked(LcdDisplay *self, uint8_t cmd)
{
    lcd_write_byte(self, cmd, 0);
    if (cmd == 0x01 || cmd == 0x02) {
        lcd_delay_ms(2);
    }
}

static void lcd_send_data_unlocked(LcdDisplay *self, uint8_t data)
{
    lcd_write_byte(self, data, 1);
}

static void lcd_set_cursor_unlocked(LcdDisplay *self, uint8_t row, uint8_t col)
{
    static const uint8_t row_addrs[4] = {0x80, 0xC0, 0x94, 0xD4};
    if (row >= 4 || col >= 20) {
        return;
    }
    lcd_send_cmd_unlocked(self, row_addrs[row] + col);
}

static void lcd_send_string_unlocked(LcdDisplay *self, const char *str)
{
    while (*str) {
        lcd_send_data_unlocked(self, (uint8_t)(*str++));
    }
}

static void lcd_init_unlocked(LcdDisplay *self)
{
    lcd_delay_ms(50);
    lcd_send_nibble(self, 0x30);
    lcd_delay_ms(5);
    lcd_send_nibble(self, 0x30);
    lcd_delay_ms(1);
    lcd_send_nibble(self, 0x30);
    lcd_delay_ms(10);
    lcd_send_nibble(self, 0x20);
    lcd_delay_ms(10);

    lcd_send_cmd_unlocked(self, 0x28);
    lcd_delay_ms(1);
    lcd_send_cmd_unlocked(self, 0x08);
    lcd_delay_ms(1);
    lcd_send_cmd_unlocked(self, 0x01);
    lcd_send_cmd_unlocked(self, 0x06);
    lcd_delay_ms(1);
    lcd_send_cmd_unlocked(self, 0x0C);
    lcd_delay_ms(1);
}

HAL_StatusTypeDef lcdDisplay_init(LcdDisplay *disp, I2C_HandleTypeDef *hi2c_arg, uint8_t addr)
{
    if (disp == NULL || hi2c_arg == NULL) {
        return HAL_ERROR;
    }

    disp->hi2c = hi2c_arg;
    disp->addr = addr;
    disp->mutex = NULL;

    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(disp->hi2c, disp->addr, 3, 100);
    if (status != HAL_OK) {
        return status;
    }

    lcd_init_unlocked(disp);

    disp->mutex = osMutexNew(&lcd_mutex_attr);
    return (disp->mutex != NULL) ? HAL_OK : HAL_ERROR;
}

void lcd_clear(LcdDisplay *self)
{
    if (lcd_lock(self, LCD_MUTEX_TIMEOUT_MS) == osOK) {
        lcd_send_cmd_unlocked(self, 0x01);
        lcd_unlock(self);
    }
}

void lcd_set_cursor(LcdDisplay *self, uint8_t row, uint8_t col)
{
    if (lcd_lock(self, LCD_MUTEX_TIMEOUT_MS) == osOK) {
        lcd_set_cursor_unlocked(self, row, col);
        lcd_unlock(self);
    }
}

void lcd_send_string(LcdDisplay *self, const char *str)
{
    if (str == NULL) {
        return;
    }
    if (lcd_lock(self, LCD_MUTEX_TIMEOUT_MS) == osOK) {
        lcd_send_string_unlocked(self, str);
        lcd_unlock(self);
    }
}

void lcd_clear_cell(LcdDisplay *self, uint8_t row, uint8_t col)
{
    if (row >= 4 || col >= 20) {
        return;
    }
    if (lcd_lock(self, LCD_MUTEX_TIMEOUT_MS) == osOK) {
        lcd_set_cursor_unlocked(self, row, col);
        lcd_send_data_unlocked(self, ' ');
        lcd_unlock(self);
    }
}

void lcd_print_at(LcdDisplay *self, uint8_t row, uint8_t col, const char *str)
{
    if (str == NULL || row >= 4 || col >= 20) {
        return;
    }
    if (lcd_lock(self, LCD_MUTEX_TIMEOUT_MS) == osOK) {
        lcd_set_cursor_unlocked(self, row, col);
        lcd_send_string_unlocked(self, str);
        lcd_unlock(self);
    }
}