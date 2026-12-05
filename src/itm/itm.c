/**
 * @file
 */

#include "itm.h"

#include <stddef.h>

#ifdef TEST
#include "core_cm4.h"
#else
#include "stm32f4xx_hal.h"
#endif  // TEST

bool itm_init(void) {
#ifndef TEST
    /* Enable stimulus port 0. The ITM master enable (TCR) is left to the
     * debugger so that ITM_SendChar stays a no-op when no SWO sink is
     * attached, instead of blocking on a FIFO nobody drains. */
    ITM->LAR = 0xC5ACCE55u;
    ITM->TER |= 1u;
#endif  // TEST
    return true;
}

bool itm_send(const char* format, ...) {
    if (format == NULL) {
        return false;
    }

    for (const char* character = format; *character != '\0'; character++) {
        (void)ITM_SendChar((uint32_t)(uint8_t)*character);
    }

    return true;
}
