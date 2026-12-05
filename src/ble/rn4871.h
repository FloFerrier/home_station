/**
 * @file
 */

#ifndef RN4871_H
#define RN4871_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


bool rn4871_init(void);
bool rn4871_received_start(void);
bool rn4871_provision_beacon(void);
bool rn4871_send_bthome_frame(const uint8_t *data, size_t length);

#endif