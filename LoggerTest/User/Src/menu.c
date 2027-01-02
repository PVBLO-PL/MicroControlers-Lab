#include "menu.h"
#include <stdio.h>
#include <string.h>

static void menu_disp(Menu *menu_arg)
{
    for (uint16_t i = 0; i < menu_arg->num_of_opt; i++) {
        char text[21];
        char line[21];
        const char *prefix = (i == menu_arg->curr_opt) ? "> " : "  ";
        snprintf(text, sizeof(text), "%s%s: %lu",
                 prefix, menu_arg->options[i], (unsigned long)menu_arg->data[i]);
        snprintf(line, sizeof(line), "%-20.20s", text);
        lcd_print_at(menu_arg->disp, (uint8_t)i, 0, line);
    }
}

static void menu_update_disp(Menu *menu_arg, int32_t change)
{
    if (change == 0) {
        lcd_print_at(menu_arg->disp, (uint8_t)menu_arg->prev_opt, 0, " ");
        lcd_print_at(menu_arg->disp, (uint8_t)menu_arg->curr_opt, 0, ">");
        return;
    }

    int64_t next_val = (int64_t)menu_arg->data[menu_arg->curr_opt] + change;
    if (next_val < 0) {
        next_val = 0;
    } else if (next_val > UINT32_MAX) {
        next_val = UINT32_MAX;
    }
    menu_arg->data[menu_arg->curr_opt] = (uint32_t)next_val;

    size_t start = strlen(menu_arg->options[menu_arg->curr_opt]) + 4U;
    if (start >= 20U) {
        return;
    }

    char num[16];
    char padded[21];
    int avail = (int)(20U - start);
    snprintf(num, sizeof(num), "%lu", (unsigned long)menu_arg->data[menu_arg->curr_opt]);
    snprintf(padded, (size_t)avail + 1U, "%-*s", avail, num);
    lcd_print_at(menu_arg->disp, (uint8_t)menu_arg->curr_opt, (uint8_t)start, padded);
}

static uint8_t encoder_button_pressed(Menu *menu_arg)
{
    GPIO_PinState raw = HAL_GPIO_ReadPin(ENCODER_BTN_GPIO_Port, ENCODER_BTN_Pin);
    uint32_t now = osKernelGetTickCount();
    uint32_t debounce_ticks = (30U * osKernelGetTickFreq() + 999U) / 1000U;

    if (raw != menu_arg->btn_last_raw) {
        menu_arg->btn_last_change_tick = now;
        menu_arg->btn_last_raw = raw;
    }

    if ((now - menu_arg->btn_last_change_tick) >= debounce_ticks &&
        raw != menu_arg->btn_stable_state) {
        menu_arg->btn_stable_state = raw;
        if (menu_arg->btn_stable_state == GPIO_PIN_RESET) {
            return 1U;
        }
    }

    return 0U;
}

void menu_init(Menu *menu_arg, LcdDisplay *disp_arg, TIM_HandleTypeDef *htim_arg,
               const char *const *options_arg, uint32_t *data_arg, uint16_t count)
{
    if (menu_arg == NULL || disp_arg == NULL || htim_arg == NULL ||
        options_arg == NULL || data_arg == NULL || count == 0 || count > 4) {
        return;
    }

    uint32_t enc_pos = __HAL_TIM_GET_COUNTER(htim_arg) / 4U;

    menu_arg->options = options_arg;
    menu_arg->data = data_arg;
    menu_arg->num_of_opt = count;
    menu_arg->curr_opt = 0;
    menu_arg->prev_opt = 0;
    menu_arg->disp = disp_arg;
    menu_arg->htim = htim_arg;
    menu_arg->mode = false;
    menu_arg->prev_val = enc_pos;
    menu_arg->curr_val = enc_pos;
    menu_arg->btn_stable_state = GPIO_PIN_SET;
    menu_arg->btn_last_raw = GPIO_PIN_SET;
    menu_arg->btn_last_change_tick = osKernelGetTickCount();

    menu_disp(menu_arg);
}

void menu_update(Menu *menu_arg)
{
    if (menu_arg == NULL || menu_arg->num_of_opt == 0) {
        return;
    }

    uint32_t enc_pos = __HAL_TIM_GET_COUNTER(menu_arg->htim) / 4U;

    if (encoder_button_pressed(menu_arg)) {
        menu_arg->mode = !menu_arg->mode;
        menu_arg->prev_val = enc_pos;
        menu_arg->curr_val = enc_pos;
        return;
    }

    int32_t delta = (int32_t)enc_pos - (int32_t)menu_arg->prev_val;
    uint32_t arr_steps = (__HAL_TIM_GET_AUTORELOAD(menu_arg->htim) / 4U) + 1U;
    if (arr_steps > 1U) {
        if (delta > (int32_t)(arr_steps / 2U)) {
            delta -= (int32_t)arr_steps;
        } else if (delta < -(int32_t)(arr_steps / 2U)) {
            delta += (int32_t)arr_steps;
        }
    }

    if (delta == 0) {
        return;
    }

    menu_arg->prev_val = enc_pos;
    menu_arg->curr_val = enc_pos;

    if (!menu_arg->mode) {
        int32_t next_opt = ((int32_t)menu_arg->curr_opt + delta) % (int32_t)menu_arg->num_of_opt;
        if (next_opt < 0) {
            next_opt += (int32_t)menu_arg->num_of_opt;
        }
        menu_arg->curr_opt = (uint16_t)next_opt;
        if (menu_arg->curr_opt != menu_arg->prev_opt) {
            menu_update_disp(menu_arg, 0);
            menu_arg->prev_opt = menu_arg->curr_opt;
        }
    } else {
        menu_update_disp(menu_arg, delta);
    }
}