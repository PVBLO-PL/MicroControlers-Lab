#include "logger.h"
#include <stdint.h>

void Logger_Init(Logger* logger, UART_HandleTypeDef* huart) {
    if (logger == NULL || logger == NULL) {
        return;
    }
    memset(logger->data, 0, LOGGER_SIZE*sizeof(logger->data[0]));
    logger->head = 0;
    logger->huart = huart; // Initialize UART handle
}

void logger_log_data(Logger* logger, const uint32_t dataToLog) {
    if (logger->head < LOGGER_SIZE) {
        logger->data[logger->head] = dataToLog;
        logger->head++;
    }
}

/*
static void logDataCircular(Logger* self, const uint32_t dataToLog) {
    self->data[self->head] = dataToLog;
    self->head = (self->head + 1) % LOG_BUFFER_SIZE;
}
*/

static bool uart_send_string(UART_HandleTypeDef *huart, const char *str) {
    size_t len = strlen(str);
    return HAL_UART_Transmit(huart, (uint8_t *)str, (uint16_t)len, HAL_MAX_DELAY) == HAL_OK;
}

bool logger_stream_json(Logger* logger) {
    if (logger == NULL || logger->huart == NULL) {
        return false;
    }

    if (!uart_send_string(logger->huart, "[\r\n")) {
        return false;
    }

    char lineBuf[100];

    for (uint32_t i = 0; i < logger->head; i++) {
        const char *comma = (i + 1 < logger->head) ? "," : "";
        int len = snprintf(lineBuf, sizeof(lineBuf),
                           "  {\"Index\": %lu, \"Data\": %lu}%s\r\n",
                           (unsigned long)i,
                           (unsigned long)logger->data[i],
                           comma);

        if (len < 0 || (size_t)len >= sizeof(lineBuf)) {
            return false;
        }

        if (HAL_UART_Transmit(logger->huart, (uint8_t *)lineBuf, (uint16_t)len, HAL_MAX_DELAY) != HAL_OK) {
            return false;
        }
    }

    return uart_send_string(logger->huart, "]\r\n");
}

void logger_reset(Logger* logger) {
    memset(logger->data, 0, LOGGER_SIZE*logger->data[0]);
    logger->head = 0;
}