/**
 * @file
 */

#ifndef LED_H
#define LED_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    LED_ID_BLUE = 0,
    LED_ID_GREEN = 1,
    LED_ID_RED = 2,
} led_id_e;

/* Per default, leds are off */
void led_init(void);

void led_turnOn(led_id_e id);
void led_turnOff(led_id_e id);
void led_blink(led_id_e id, uint32_t period_ms);

#endif /* LED_H */
