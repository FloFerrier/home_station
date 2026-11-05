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

#define LED_PWM_TIMER TIM3
#define LED_PWM_CHANNEL TIM_CHANNEL_3
#define LED_PWM_TICK_HZ 1000u
#define LED_PWM_PERIOD_MS_MIN 2u
#define LED_PWM_PERIOD_MS_MAX 65535u
#define LED_PWM_DEFAULT_PERIOD_MS 1000u

static TIM_HandleTypeDef led_pwm_timer;

static GPIO_PinState led_transformLedStateToPinState(led_state_e state) {
    return ((state == LED_STATE_ON) ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

static uint32_t led_pwmGetTimerClock(void) {
    uint32_t pclk1 = HAL_RCC_GetPCLK1Freq();
    uint32_t ppre1 = RCC->CFGR & RCC_CFGR_PPRE1;

    if (ppre1 == RCC_CFGR_PPRE1_DIV1) {
        return pclk1;
    }

    if ((RCC->DCKCFGR & RCC_DCKCFGR_TIMPRE) != 0u) {
        return pclk1 * 4u;
    }

    return pclk1 * 2u;
}

static uint32_t led_pwmGetPrescaler(void) {
    uint32_t timer_clock = led_pwmGetTimerClock();
    uint32_t prescaler = timer_clock / LED_PWM_TICK_HZ;

    if (prescaler == 0u) {
        prescaler = 1u;
    } else if (prescaler > 65536u) {
        prescaler = 65536u;
    }

    return prescaler - 1u;
}

static void led_pwmInit(void) {
    __HAL_RCC_TIM3_CLK_ENABLE();

    led_pwm_timer.Instance = LED_PWM_TIMER;
    led_pwm_timer.Init.Prescaler = led_pwmGetPrescaler();
    led_pwm_timer.Init.CounterMode = TIM_COUNTERMODE_UP;
    led_pwm_timer.Init.Period = LED_PWM_DEFAULT_PERIOD_MS - 1u;
    led_pwm_timer.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    led_pwm_timer.Init.RepetitionCounter = 0u;
    led_pwm_timer.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    (void)HAL_TIM_PWM_Init(&led_pwm_timer);

    TIM_OC_InitTypeDef oc_init = {
        .OCMode = TIM_OCMODE_PWM1,
        .Pulse = 0u,
        .OCPolarity = TIM_OCPOLARITY_LOW,
        .OCFastMode = TIM_OCFAST_DISABLE,
    };
    (void)HAL_TIM_PWM_ConfigChannel(&led_pwm_timer, &oc_init, LED_PWM_CHANNEL);
    (void)HAL_TIM_PWM_Start(&led_pwm_timer, LED_PWM_CHANNEL);
}

void led_init(void) {
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    led_pwmInit();

    for (led_id_e id = LED_ID_BLUE; id <= LED_ID_RED; id++) {
        GPIO_InitTypeDef gpio_init = {
            .Pin = GPIO_CONF[id].pin,
            .Mode = (id == LED_ID_BLUE) ? GPIO_MODE_AF_OD : GPIO_MODE_OUTPUT_OD,
            .Pull = GPIO_NOPULL,
            .Speed = GPIO_SPEED_FREQ_LOW,
            .Alternate = (id == LED_ID_BLUE) ? GPIO_AF2_TIM3 : 0u,
        };
        HAL_GPIO_Init(GPIO_CONF[id].port, &gpio_init);
        if (id != LED_ID_BLUE) {
            GPIO_PinState pin_state =
                led_transformLedStateToPinState(LED_STATE_OFF);
            HAL_GPIO_WritePin(GPIO_CONF[id].port, GPIO_CONF[id].pin, pin_state);
        }
    }
}

static bool led_idIsAvailable(led_id_e id) {
    return ((id > LED_ID_RED) ? false : true);
}

void led_turnOn(led_id_e id) {
    if (!led_idIsAvailable(id)) {
        return;
    }

    if (id == LED_ID_BLUE) {
        __HAL_TIM_SET_COMPARE(&led_pwm_timer, LED_PWM_CHANNEL,
                              __HAL_TIM_GET_AUTORELOAD(&led_pwm_timer));
        return;
    }

    HAL_GPIO_WritePin(GPIO_CONF[id].port, GPIO_CONF[id].pin, GPIO_PIN_RESET);
}

void led_turnOff(led_id_e id) {
    if (!led_idIsAvailable(id)) {
        return;
    }

    if (id == LED_ID_BLUE) {
        __HAL_TIM_SET_COMPARE(&led_pwm_timer, LED_PWM_CHANNEL, 0u);
        return;
    }

    HAL_GPIO_WritePin(GPIO_CONF[id].port, GPIO_CONF[id].pin, GPIO_PIN_SET);
}

void led_blink(led_id_e id, uint32_t period_ms) {
    if (!led_idIsAvailable(id) || (id != LED_ID_BLUE)) {
        return;
    }

    if (period_ms < LED_PWM_PERIOD_MS_MIN) {
        period_ms = LED_PWM_PERIOD_MS_MIN;
    } else if (period_ms > LED_PWM_PERIOD_MS_MAX) {
        period_ms = LED_PWM_PERIOD_MS_MAX;
    }

    uint32_t auto_reload = period_ms - 1u;
    __HAL_TIM_SET_AUTORELOAD(&led_pwm_timer, auto_reload);
    __HAL_TIM_SET_COMPARE(&led_pwm_timer, LED_PWM_CHANNEL,
                          (auto_reload + 1u) / 2u);
    (void)HAL_TIM_GenerateEvent(&led_pwm_timer, TIM_EVENTSOURCE_UPDATE);
}
