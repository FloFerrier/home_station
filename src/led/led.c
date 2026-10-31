/**
 * @file
 */

#include "led.h"

#include "stm32f4xx_hal.h"

typedef struct {
    GPIO_TypeDef *port;
    uint32_t pin;
} gpio_conf_s;

const gpio_conf_s GPIO_CONF[] = {
    [LED_ID_BLUE] =
        {
            .port = GPIOB,
            .pin = GPIO_PIN_0,
        },
    [LED_ID_GREEN] =
        {
            .port = GPIOC,
            .pin = GPIO_PIN_1,
        },
    [LED_ID_RED] =
        {
            .port = GPIOC,
            .pin = GPIO_PIN_0,
        },
};

typedef enum {
    LED_STATE_OFF = 0,
    LED_STATE_ON = 1,
} led_state_e;

static GPIO_PinState led_transformLedStateToPinState(led_state_e state) {
    return ((state == LED_STATE_ON) ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void led_init(void) {
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    for (led_id_e id = LED_ID_BLUE; id <= LED_ID_RED; id++) {
        GPIO_InitTypeDef gpio_init = {
            .Pin = GPIO_CONF[id].pin,
            .Mode = GPIO_MODE_OUTPUT_OD,
            .Pull = GPIO_NOPULL,
            .Speed = GPIO_SPEED_FREQ_LOW,
        };
        HAL_GPIO_Init(GPIO_CONF[id].port, &gpio_init);
        GPIO_PinState pin_state =
            led_transformLedStateToPinState(LED_STATE_OFF);
        HAL_GPIO_WritePin(GPIO_CONF[id].port, GPIO_CONF[id].pin, pin_state);
    }
}

static bool led_idIsAvailable(led_id_e id) {
    return ((id > LED_ID_RED) ? false : true);
}

void led_turnOn(led_id_e id) {
    if (led_idIsAvailable(id)) {
        HAL_GPIO_WritePin(GPIO_CONF[id].port, GPIO_CONF[id].pin, GPIO_PIN_RESET);
    }
}

void led_turnOff(led_id_e id) {
    if (led_idIsAvailable(id)) {
        HAL_GPIO_WritePin(GPIO_CONF[id].port, GPIO_CONF[id].pin, GPIO_PIN_SET);
    }
}
