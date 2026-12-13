#include "logger.h"

#define LOG_BUFFER_SIZE (sizeof(self->data) / sizeof(self->data[0]))

static void logData(Logger* self, const uint32_t dataToLog);
static void logDataCircular(Logger* self, const uint32_t dataToLog);

static bool UartSendString(UART_HandleTypeDef *huart, const char *str);
static bool streamJson(Logger *self);

static void reset(Logger* self);

static uint32_t getDataSize(Logger* self);

Logger* Logger_Init(UART_HandleTypeDef* huart) {
    Logger* logger = (Logger*)malloc(sizeof(Logger));
    if (logger == NULL) {
        return NULL; // Memory allocation failed
    }
    memset(logger->data, 0, sizeof(logger->data));
    logger->head = 0;
    logger->logFunction = logData;
    logger->streamFunction = streamJson;
    logger->resetFunction = reset;
    logger->getDataSize = getDataSize;
    logger->huart = huart; // Initialize UART handle
    return logger;
}

static void logData(Logger* self, const uint32_t dataToLog) {
    if (self->head < LOG_BUFFER_SIZE) {
        self->data[self->head] = dataToLog;
        self->head++;
    }
}

static void logDataCircular(Logger* self, const uint32_t dataToLog) {
    self->data[self->head] = dataToLog;
    self->head = (self->head + 1) % LOG_BUFFER_SIZE;
}

static bool UartSendString(UART_HandleTypeDef *huart, const char *str) {
    size_t len = strlen(str);
    return HAL_UART_Transmit(huart, (uint8_t *)str, (uint16_t)len, HAL_MAX_DELAY) == HAL_OK;
}

static bool streamJson(Logger *self) {
    if (self == NULL || self->huart == NULL) {
        return false;
    }

    if (!UartSendString(self->huart, "[\r\n")) {
        return false;
    }

    char lineBuf[100];

    for (uint32_t i = 0; i < self->head; i++) {
        const char *comma = (i + 1 < self->head) ? "," : "";
        int len = snprintf(lineBuf, sizeof(lineBuf),
                           "  {\"Index\": %lu, \"Data\": %lu}%s\r\n",
                           (unsigned long)i,
                           (unsigned long)self->data[i],
                           comma);

        if (len < 0 || (size_t)len >= sizeof(lineBuf)) {
            return false;
        }

        if (HAL_UART_Transmit(self->huart, (uint8_t *)lineBuf, (uint16_t)len, HAL_MAX_DELAY) != HAL_OK) {
            return false;
        }
    }

    return UartSendString(self->huart, "]\r\n");
}

static void reset(Logger* self) {
    memset(self->data, 0, sizeof(self->data));
    self->head = 0;
}

static uint32_t getDataSize(Logger* self) {
    return LOG_BUFFER_SIZE;
}