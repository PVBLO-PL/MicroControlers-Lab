#include "stdio.h"
#include "string.h"
#include "stdint.h"
#include "stdlib.h"
#include "stdbool.h"
#include "main.h"
#include <stdint.h>

#define LOGGER_SIZE 1000 // Changeable

typedef struct Logger {
    uint32_t head;
    UART_HandleTypeDef* huart; // Pointer to UART handle for transmission
    uint32_t data[LOGGER_SIZE];
} Logger;

void Logger_Init(Logger* logger, UART_HandleTypeDef* huart);

void logger_log_data(Logger* logger, const uint32_t dataToLog);
// void logDataCircular(Logger* self, const uint32_t dataToLog);


// bool uart_send_string(UART_HandleTypeDef *huart, const char *str);
bool logger_stream_json(Logger *self);

void logger_reset(Logger* self);