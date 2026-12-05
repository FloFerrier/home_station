/**
 * @file
 */

#include "rn4871.h"

#include <FreeRTOS.h>
#include <stdio.h>
#include <stm32f4xx_hal.h>
#include <string.h>
#include <task.h>

#include "bthome.h"
#include "log.h"

#define RN4871_RX_BUFFER_SIZE (256u)
#define RN4871_CMD_BUFFER_SIZE (96u)
#define RN4871_CMD_TIMEOUT_MS (500u)
#define RN4871_CMD_MODE_TIMEOUT_MS (1000u)
#define RN4871_CMD_MODE_DELAY_MS (1000u)
#define RN4871_CMD_MODE_RETRIES (3u)
#define RN4871_REBOOT_DELAY_MS (3000u)
#define RN4871_UART_TIMEOUT_MS (1000u)

UART_HandleTypeDef huart3;
DMA_HandleTypeDef hdma_usart3_rx;
DMA_HandleTypeDef hdma_usart3_tx;

extern TaskHandle_t rn4871_task_handle;

static uint8_t rn4871_rx_buffer[RN4871_RX_BUFFER_SIZE] = "";
static char rn4871_rsp_buffer[RN4871_RX_BUFFER_SIZE] = "";
static char rn4871_cmd_buffer[RN4871_CMD_BUFFER_SIZE] = "";

bool rn4871_init(void) {
    /* GPIO Init */
    __HAL_RCC_GPIOC_CLK_ENABLE();
    GPIO_InitTypeDef gpioInit = {
        .Pin = GPIO_PIN_10 | GPIO_PIN_11,
        .Mode = GPIO_MODE_AF_PP,
        .Pull = GPIO_PULLUP,
        .Speed = GPIO_SPEED_FREQ_VERY_HIGH,
        .Alternate = GPIO_AF7_USART3,
    };
    (void)HAL_GPIO_Init(GPIOC, &gpioInit);

    /* DMA Init */
    __HAL_RCC_DMA1_CLK_ENABLE();
    hdma_usart3_rx.Instance = DMA1_Stream1;
    hdma_usart3_rx.Init.Channel = DMA_CHANNEL_4;
    hdma_usart3_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_usart3_rx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_usart3_rx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_usart3_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart3_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_usart3_rx.Init.Mode = DMA_NORMAL;
    hdma_usart3_rx.Init.Priority = DMA_PRIORITY_LOW;
    hdma_usart3_rx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    (void)HAL_DMA_Init(&hdma_usart3_rx);
    __HAL_LINKDMA(&huart3, hdmarx, hdma_usart3_rx);
    hdma_usart3_tx.Instance = DMA1_Stream3;
    hdma_usart3_tx.Init.Channel = DMA_CHANNEL_4;
    hdma_usart3_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    hdma_usart3_tx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_usart3_tx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_usart3_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart3_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_usart3_tx.Init.Mode = DMA_NORMAL;
    hdma_usart3_tx.Init.Priority = DMA_PRIORITY_LOW;
    hdma_usart3_tx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    (void)HAL_DMA_Init(&hdma_usart3_tx);
    __HAL_LINKDMA(&huart3, hdmatx, hdma_usart3_tx);
    HAL_NVIC_SetPriority(USART3_IRQn, 5, 5);
    HAL_NVIC_EnableIRQ(USART3_IRQn);
    HAL_NVIC_SetPriority(DMA1_Stream1_IRQn, 5, 5);
    HAL_NVIC_EnableIRQ(DMA1_Stream1_IRQn);
    HAL_NVIC_SetPriority(DMA1_Stream3_IRQn, 5, 5);
    HAL_NVIC_EnableIRQ(DMA1_Stream3_IRQn);

    /* USART Init*/
    __HAL_RCC_USART3_CLK_ENABLE();
    huart3.Instance = USART3;
    huart3.Init.BaudRate = 115200;
    huart3.Init.WordLength = UART_WORDLENGTH_8B;
    huart3.Init.StopBits = UART_STOPBITS_1;
    huart3.Init.Parity = UART_PARITY_NONE;
    huart3.Init.Mode = UART_MODE_TX_RX;
    huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart3.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_StatusTypeDef halStatus = HAL_UART_Init(&huart3);
    return ((halStatus == HAL_OK) ? true : false);
}

bool rn4871_received_start(void) {
    rn4871_rx_buffer[0] = 0;
    (void)HAL_UART_AbortReceive(&huart3);
    HAL_StatusTypeDef status = HAL_UARTEx_ReceiveToIdle_DMA(
        &huart3, rn4871_rx_buffer, RN4871_RX_BUFFER_SIZE);
    __HAL_DMA_DISABLE_IT(&hdma_usart3_rx, DMA_IT_HT);
    return ((status == HAL_OK) ? true : false);
}

static bool rn4871_send(const char *data, size_t length) {
    if ((data == NULL) || (length == 0u)) {
        return false;
    }
    HAL_StatusTypeDef status = HAL_UART_Transmit(
        &huart3, (uint8_t *)data, (uint16_t)length, RN4871_UART_TIMEOUT_MS);
    return ((status == HAL_OK) ? true : false);
}

static bool rn4871_wait_for_token(const char *token, const char *alternate,
                                  uint32_t timeout_ms) {
    size_t used = 0u;
    rn4871_rsp_buffer[0] = '\0';
    TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(timeout_ms);

    for (;;) {
        TickType_t now = xTaskGetTickCount();
        TickType_t remaining = (deadline > now) ? (deadline - now) : 0u;
        if (ulTaskNotifyTake(pdTRUE, remaining) == 0u) {
            log_warn("[BLE] timeout waiting '%s'\r\n", token);
            return false;
        }

        size_t chunk = strnlen((char *)rn4871_rx_buffer, RN4871_RX_BUFFER_SIZE);
        if ((used + chunk) < sizeof(rn4871_rsp_buffer)) {
            memcpy(&rn4871_rsp_buffer[used], rn4871_rx_buffer, chunk);
            used += chunk;
            rn4871_rsp_buffer[used] = '\0';
        }

        bool found =
            ((token != NULL) && (strstr(rn4871_rsp_buffer, token) != NULL)) ||
            ((alternate != NULL) &&
             (strstr(rn4871_rsp_buffer, alternate) != NULL));
        (void)rn4871_received_start();
        if (found) {
            return true;
        }
        if (remaining == 0u) {
            log_warn("[BLE] timeout waiting '%s'\r\n", token);
            return false;
        }
    }
}

static bool rn4871_send_prepared_command(size_t length, const char *expected,
                                         const char *alternate) {
    if (length + 1u >= sizeof(rn4871_cmd_buffer)) {
        return false;
    }
    rn4871_cmd_buffer[length] = '\r';
    rn4871_cmd_buffer[length + 1u] = '\0';

    rn4871_rx_buffer[0] = 0;
    (void)ulTaskNotifyTake(pdTRUE, 0u);
    if (!rn4871_received_start()) {
        return false;
    }

    if (!rn4871_send(rn4871_cmd_buffer, length + 1u)) {
        return false;
    }
    if (expected == NULL) {
        return true;
    }
    return rn4871_wait_for_token(expected, alternate, RN4871_CMD_TIMEOUT_MS);
}

static bool rn4871_send_command(const char *command, const char *expected,
                                const char *alternate) {
    size_t length = strlen(command);
    if (length >= sizeof(rn4871_cmd_buffer)) {
        return false;
    }
    memcpy(rn4871_cmd_buffer, command, length);
    return rn4871_send_prepared_command(length, expected, alternate);
}

static bool rn4871_enter_command_mode(void) {
    static const char newline[] = "\r";
    static const char escape[] = "$$$";

    for (uint32_t attempt = 0u; attempt < RN4871_CMD_MODE_RETRIES; attempt++) {
        rn4871_rx_buffer[0] = 0;
        (void)ulTaskNotifyTake(pdTRUE, 0u);
        vTaskDelay(pdMS_TO_TICKS(RN4871_CMD_MODE_DELAY_MS));
        rn4871_rx_buffer[0] = 0;
        (void)ulTaskNotifyTake(pdTRUE, 0u);

        if (!rn4871_received_start()) {
            return false;
        }
        if (!rn4871_send(newline, sizeof(newline) - 1u)) {
            return false;
        }
        if (rn4871_wait_for_token("CMD>", NULL, RN4871_CMD_TIMEOUT_MS)) {
            log_trace("[BLE] already in command mode\r\n");
            return true;
        }

        if (!rn4871_received_start()) {
            return false;
        }
        if (!rn4871_send(escape, sizeof(escape) - 1u)) {
            return false;
        }
        if (rn4871_wait_for_token("CMD>", NULL, RN4871_CMD_MODE_TIMEOUT_MS)) {
            return true;
        }

        if (!rn4871_received_start()) {
            return false;
        }
        if (!rn4871_send(newline, sizeof(newline) - 1u)) {
            return false;
        }
        if (rn4871_wait_for_token("CMD>", NULL, RN4871_CMD_TIMEOUT_MS)) {
            log_trace("[BLE] command mode (line flush)\r\n");
            return true;
        }
    }
    return false;
}

static bool rn4871_send_ib_service_data(const uint8_t *data, size_t length) {
    static const char hex[] = "0123456789ABCDEF";
    static const char prefix[] = "IB,16,";
    const size_t prefix_length = sizeof(prefix) - 1u;

    if ((data == NULL) || (length == 0u) ||
        (length > BTHOME_SERVICE_DATA_SIZE_MAX)) {
        return false;
    }
    if ((prefix_length + (length * 2u) + 2u) >= sizeof(rn4871_cmd_buffer)) {
        return false;
    }

    memcpy(rn4871_cmd_buffer, prefix, prefix_length);
    size_t position = prefix_length;
    for (size_t index = 0u; index < length; index++) {
        rn4871_cmd_buffer[position++] = hex[(data[index] >> 4u) & 0x0Fu];
        rn4871_cmd_buffer[position++] = hex[data[index] & 0x0Fu];
    }

    return rn4871_send_prepared_command(position, "AOK", NULL);
}

bool rn4871_send_bthome_frame(const uint8_t *data, size_t length) {
    if ((data == NULL) || (length == 0)) {
        return false;
    }
    if (!rn4871_send_command("IB,Z", "AOK", NULL)) {
        log_error("[BLE] IB,Z failed\r\n");
        return false;
    }
    if (!rn4871_send_command("IB,01,06", "AOK", NULL)) {
        log_error("[BLE] IB flags failed\r\n");
        return false;
    }
    if (!rn4871_send_ib_service_data(data, length)) {
        log_error("[BLE] IB service data failed\r\n");
        return false;
    }
    return true;
}

bool rn4871_provision_beacon(void) {
    if (!rn4871_enter_command_mode()) {
        log_error("[BLE] command mode failed\r\n");
        return false;
    }
    if (!rn4871_send_command("SC,1", "AOK", NULL)) {
        log_error("[BLE] SC,1 failed\r\n");
        return false;
    }
    if (!rn4871_send_command("SS,20", "AOK", NULL)) {
        log_error("[BLE] SS,20 failed\r\n");
        return false;
    }
    if (!rn4871_send_command("STB,0640", "AOK", NULL)) {
        log_error("[BLE] STB failed\r\n");
        return false;
    }
    if (!rn4871_send_command("R,1", "Rebooting", "%REBOOT%")) {
        log_error("[BLE] R,1 response not received\r\n");
    }
    vTaskDelay(pdMS_TO_TICKS(RN4871_REBOOT_DELAY_MS));
    if (!rn4871_enter_command_mode()) {
        log_error("[BLE] command mode after reboot failed\r\n");
        return false;
    }
    log_trace("[BLE] BTHome beacon ready\r\n");
    return true;
}

void DMA1_Stream1_IRQHandler(void) { HAL_DMA_IRQHandler(&hdma_usart3_rx); }

void DMA1_Stream3_IRQHandler(void) { HAL_DMA_IRQHandler(&hdma_usart3_tx); }

void USART3_IRQHandler(void) { HAL_UART_IRQHandler(&huart3); }

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size) {
    if (huart->Instance == USART3) {
        if (Size < RN4871_RX_BUFFER_SIZE) {
            rn4871_rx_buffer[Size] = 0;
        } else {
            rn4871_rx_buffer[RN4871_RX_BUFFER_SIZE - 1u] = 0;
        }
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        if (rn4871_task_handle != NULL) {
            vTaskNotifyGiveFromISR(rn4871_task_handle,
                                   &xHigherPriorityTaskWoken);
        }
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART3) {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        if (rn4871_task_handle != NULL) {
            vTaskNotifyGiveFromISR(rn4871_task_handle,
                                   &xHigherPriorityTaskWoken);
        }
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}