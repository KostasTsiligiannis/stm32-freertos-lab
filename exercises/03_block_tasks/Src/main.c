#include "FreeRTOS.h"
#include "task.h"
#include "stm32f3xx_hal.h"
#include "SEGGER_SYSVIEW.h"

#define USER_LED_PORT GPIOB
#define USER_LED_PIN  GPIO_PIN_3

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void led_single_pulse_handler(void* parameters);
static void led_double_pulse_handler(void* parameters);
static void led_triple_pulse_handler(void* parameters);

static void led_pulse(uint16_t on_ms, uint16_t off_ms)
{
    HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, GPIO_PIN_SET);
    vTaskDelay(pdMS_TO_TICKS(on_ms));
    HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, GPIO_PIN_RESET);
    vTaskDelay(pdMS_TO_TICKS(off_ms));
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();

    /* Enable trace and DWT cycle counter for SEGGER SystemView over J-Link */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    SEGGER_SYSVIEW_Conf();

    TaskHandle_t single_pulse_task_handle = NULL;
    TaskHandle_t double_pulse_task_handle = NULL;
    TaskHandle_t triple_pulse_task_handle = NULL;
    BaseType_t status;

    status = xTaskCreate(led_single_pulse_handler, "LED_1Pulse_Task", 200, NULL, 2, &single_pulse_task_handle);
    configASSERT(status == pdPASS);

    status = xTaskCreate(led_double_pulse_handler, "LED_2Pulse_Task", 200, NULL, 2, &double_pulse_task_handle);
    configASSERT(status == pdPASS);

    status = xTaskCreate(led_triple_pulse_handler, "LED_3Pulse_Task", 200, NULL, 2, &triple_pulse_task_handle);
    configASSERT(status == pdPASS);

    vTaskStartScheduler();

    while (1) {}
}

static void led_single_pulse_handler(void* parameters)
{
    (void)parameters;
    while (1)
    {
        SEGGER_SYSVIEW_PrintfTarget("1-Pulse Task: single blink");
        led_pulse(120, 700);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

static void led_double_pulse_handler(void* parameters)
{
    (void)parameters;
    while (1)
    {
        SEGGER_SYSVIEW_PrintfTarget("2-Pulse Task: double blink");
        led_pulse(90, 120);
        led_pulse(90, 600);
        vTaskDelay(pdMS_TO_TICKS(800));
    }
}

static void led_triple_pulse_handler(void* parameters)
{
    (void)parameters;
    while (1)
    {
        SEGGER_SYSVIEW_PrintfTarget("3-Pulse Task: triple blink");
        led_pulse(70, 100);
        led_pulse(70, 100);
        led_pulse(70, 500);
        vTaskDelay(pdMS_TO_TICKS(400));
    }
}

static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();

    HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, GPIO_PIN_RESET);

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = USER_LED_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(USER_LED_PORT, &GPIO_InitStruct);
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        while (1) {}
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        while (1) {}
    }
}