/**
 * @file
 */

#ifndef BTHOME_H
#define BTHOME_H

#include <stdint.h>
#include <stddef.h>

#define BTHOME_SERVICE_DATA_SIZE_MAX (26u)
#define BTHOME_PACKET_INTERVAL_MS (1000u)

size_t bthome_build_poc(uint8_t *data, uint8_t packet_id);

#endif