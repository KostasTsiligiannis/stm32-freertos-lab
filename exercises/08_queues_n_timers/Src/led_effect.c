#include "main.h"

static void LED_control(int value)
{
    HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, value ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void led_effect_stop(void)
{
    for (int i = 0; i < 3; i++)
    {
        xTimerStop(handle_led_timer[i], portMAX_DELAY);
    }
    LED_control(0);
}

void led_effect(int n)
{
    led_effect_stop();
    if (n >= 1 && n <= 3)
    {
        xTimerStart(handle_led_timer[n - 1], portMAX_DELAY);
    }
}

/* Effect 1: Single pulse pattern (100ms ON, 500ms OFF) */
void LED_effect1(void)
{
    static uint8_t step = 0;
    LED_control(step == 0);
    step = (step + 1) % 6;
}

/* Effect 2: Double pulse pattern (2 quick blinks, then pause) */
void LED_effect2(void)
{
    static uint8_t step = 0;
    LED_control((step == 0) || (step == 2));
    step = (step + 1) % 8;
}

/* Effect 3: Triple pulse pattern (3 quick blinks, then pause) */
void LED_effect3(void)
{
    static uint8_t step = 0;
    LED_control((step == 0) || (step == 2) || (step == 4));
    step = (step + 1) % 10;
}
