#include "stdio.h"
#include "string.h"
#include "stdint.h"
#include "stdlib.h"
#include "stdbool.h"
#include "main.h"

typedef struct Logger {
    uint32_t data[1000];
    uint32_t head;
    void (*logFunction)(struct Logger*, const uint32_t);
    bool (*streamFunction)(struct Logger*);
    void (*resetFunction)(struct Logger*);
    uint32_t (*getDataSize)(struct Logger*);
    UART_HandleTypeDef* huart; // Pointer to UART handle for transmission
} Logger;

Logger* Logger_Init(UART_HandleTypeDef* huart);

/*
void logData(Logger* self, const uint32_t dataToLog);
void logDataCircular(Logger* self, const uint32_t dataToLog);

bool UartSendString(UART_HandleTypeDef *huart, const char *str);
bool streamJson(Logger *self);

void reset(Logger* self);

uint32_t getDataSize(Logger* self);
*/