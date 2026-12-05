/**
 * @file
 */

#include "ble.h"

#include <FreeRTOS.h>
#include <stdbool.h>
#include <stm32f4xx_hal.h>
#include <task.h>

#include "bthome.h"
#include "log.h"
#include "rn4871.h"


#ifndef pdMS_TO_TICKS
#define pdMS_TO_TICKS(xTimeInMs) ((TickType_t)(xTimeInMs))
#endif

void ble_task(void *params) {
    (void)params;

    bool init_ok = rn4871_init();
    log_trace("[BLE] init=%u\r\n", (unsigned)init_ok);
    (void)init_ok;
    (void)rn4871_received_start();

    static uint8_t bthome_packet_id = 0;
    static uint8_t bthome_service_data[BTHOME_SERVICE_DATA_SIZE_MAX] = {0};
    bool provisioned = rn4871_provision_beacon();
    if (!provisioned) {
        log_error("[BLE] provisioning failed\r\n");
    }

    while (1) {
        if (provisioned) {
            size_t length =
                bthome_build_poc(bthome_service_data, bthome_packet_id);
            (void)rn4871_send_bthome_frame(bthome_service_data, length);
            bthome_packet_id++;
        }
        vTaskDelay(pdMS_TO_TICKS(BTHOME_PACKET_INTERVAL_MS));
    }
}
