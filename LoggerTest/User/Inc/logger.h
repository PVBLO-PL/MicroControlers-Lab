#pragma once

#include "stdio.h"
#include "string.h"
#include "stdint.h"
#include "stdlib.h"
#include "stdbool.h"
#include "main.h"
#include <stdint.h>

#define LOGGER_SIZE 1000 // Changeable

typedef struct Logger {
    UART_HandleTypeDef *huart;
    bool is_ready;
    char tx_buf[32];
} Logger;

void logger_init(Logger *self, UART_HandleTypeDef *huart);
bool logger_send_value(Logger *self, uint32_t value);