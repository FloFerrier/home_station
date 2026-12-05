/**
 * @file
 */

#include "bthome.h"

#include <stdint.h>

#define BTHOME_DEVICE_INFO (0x40u)
#define BTHOME_OBJECT_PACKET_ID (0x00u)
#define BTHOME_OBJECT_TEMPERATURE (0x02u)
#define BTHOME_OBJECT_HUMIDITY (0x03u)
#define BTHOME_OBJECT_VOLTAGE (0x0Cu)
#define BTHOME_OBJECT_CURRENT (0x5Du)

static size_t bthome_add_u8(uint8_t *data, size_t length, uint8_t object_id,
                            uint8_t value) {
    data[length++] = object_id;
    data[length++] = value;
    return length;
}

static size_t bthome_add_u16(uint8_t *data, size_t length, uint8_t object_id,
                             uint16_t value) {
    data[length++] = object_id;
    data[length++] = (uint8_t)(value & 0xFFu);
    data[length++] = (uint8_t)((value >> 8u) & 0xFFu);
    return length;
}

static size_t bthome_add_s16(uint8_t *data, size_t length, uint8_t object_id,
                             int16_t value) {
    return bthome_add_u16(data, length, object_id, (uint16_t)value);
}

size_t bthome_build_poc(uint8_t *data, uint8_t packet_id) {
    size_t length = 0u;
    data[length++] = 0xD2u;
    data[length++] = 0xFCu;
    data[length++] = BTHOME_DEVICE_INFO;
    length = bthome_add_u8(data, length, BTHOME_OBJECT_PACKET_ID, packet_id);

    static int16_t temperature = 0;
    length =
        bthome_add_s16(data, length, BTHOME_OBJECT_TEMPERATURE, temperature++);

    static uint16_t humidity = 0;
    length = bthome_add_u16(data, length, BTHOME_OBJECT_HUMIDITY, humidity++);

    static uint16_t voltage = 0;
    length = bthome_add_u16(data, length, BTHOME_OBJECT_VOLTAGE, voltage++);

    static int16_t current = 0;
    length = bthome_add_s16(data, length, BTHOME_OBJECT_CURRENT, current++);

    return length;
}
