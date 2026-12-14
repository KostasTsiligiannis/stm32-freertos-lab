/**
 * @brief   FreeRTOS Task Notification relay example with interruptible delays on STM32F303K8 (Nucleo-F303K8).
 *
 * @details Three LED pulse tasks share the single onboard user LED (PB3) without
 *          overlapping by passing execution control in a deterministic ring
 *          (1-Pulse -> 2-Pulse -> 3-Pulse -> 1-Pulse) via direct-to-task
 *          notifications. Uses xTaskNotifyWait() with bitmask flags so inter-stage
 *          delays can be immediately aborted/preempted without waiting for the full
 *          timeout. Instrumented for SEGGER SystemView.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "stm32f3xx_hal.h"
#include "SEGGER_SYSVIEW.h"
#include <limits.h>
/* Onboard User LED mapping for Nucleo-F303K8 (LD3 on PB3) */
#define USER_LED_PORT GPIOB
#define USER_LED_PIN  GPIO_PIN_3

/* Notification bitmask flags to distinguish normal relay trigger vs. abort signal */
#define NOTIFY_START_BIT  (1UL << 0)
#define NOTIFY_ABORT_BIT  (1UL << 1)

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static BaseType_t led_pulse_interruptible(uint16_t on_ms, uint16_t off_ms);
static void led_single_pulse_handler(void* parameters);
static void led_double_pulse_handler(void* parameters);
static void led_triple_pulse_handler(void* parameters);

/* Task handles stored at file scope to allow inter-task notifications */
static TaskHandle_t single_pulse_task_handle = NULL;
static TaskHandle_t double_pulse_task_handle = NULL;
static TaskHandle_t triple_pulse_task_handle = NULL;

/**
 * @brief  Generates an LED pulse that can be immediately aborted via NOTIFY_ABORT_BIT.
 * @param  on_ms   Duration in milliseconds for which the LED remains ON.
 * @param  off_ms  Duration in milliseconds for which the LED remains OFF.
 * @retval pdTRUE  If the pulse completed normally.
 * @retval pdFALSE If the pulse was aborted early via notification.
 */
static BaseType_t led_pulse_interruptible(uint16_t on_ms, uint16_t off_ms)
{
    uint32_t notified_value = 0;

    HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, GPIO_PIN_SET);
    if (xTaskNotifyWait(0, NOTIFY_ABORT_BIT, &notified_value, pdMS_TO_TICKS(on_ms)) == pdTRUE)
    {
        if (notified_value & NOTIFY_ABORT_BIT)
        {
            HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, GPIO_PIN_RESET);
            return pdFALSE;
        }
    }

    HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, GPIO_PIN_RESET);
    if (xTaskNotifyWait(0, NOTIFY_ABORT_BIT, &notified_value, pdMS_TO_TICKS(off_ms)) == pdTRUE)
    {
        if (notified_value & NOTIFY_ABORT_BIT)
        {
            return pdFALSE;
        }
    }

    return pdTRUE;
}

/**
 * @brief  Application entry point. Initializes hardware, trace unit, and FreeRTOS tasks.
 * @retval int
 */
int main(void)
{
    /* Initialize HAL library, reset peripherals, and configure SysTick */
    HAL_Init();

    /* Configure system clock (HSI + PLL -> 64 MHz SYSCLK) */
    SystemClock_Config();

    /* Initialize GPIO for onboard LED */
    MX_GPIO_Init();

    /* Enable ARM CoreSight trace and DWT cycle counter for accurate SystemView timestamps */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* Initialize SEGGER SystemView recording */
    SEGGER_SYSVIEW_Conf();

    BaseType_t status;

    /* Create worker tasks with equal priority (2) and 200-word stack each */
    status = xTaskCreate(led_single_pulse_handler, "LED_1Pulse_Task", 200, NULL, 2, &single_pulse_task_handle);
    configASSERT(status == pdPASS);

    status = xTaskCreate(led_double_pulse_handler, "LED_2Pulse_Task", 200, NULL, 2, &double_pulse_task_handle);
    configASSERT(status == pdPASS);

    status = xTaskCreate(led_triple_pulse_handler, "LED_3Pulse_Task", 200, NULL, 2, &triple_pulse_task_handle);
    configASSERT(status == pdPASS);

    /* Seed the notification relay chain by setting NOTIFY_START_BIT on Task 1 */
    xTaskNotify(single_pulse_task_handle, NOTIFY_START_BIT, eSetBits);

    /* Hand control over to the FreeRTOS scheduler (should never return) */
    vTaskStartScheduler();

    while (1)
    {
        /* Execution reaches here only if there was insufficient heap to start the scheduler */
    }
}

/**
 * @brief  Task 1: Waits for start bit, executes a single LED blink, and notifies Task 2.
 * @param  parameters Unused task parameter pointer.
 * @retval None
 */
static void led_single_pulse_handler(void* parameters)
{
    (void)parameters;
    uint32_t notified_value = 0;

    while (1)
    {
        /* Block indefinitely until NOTIFY_START_BIT arrives; clear all bits on exit */
        xTaskNotifyWait(0, ULONG_MAX, &notified_value, portMAX_DELAY);

        if (notified_value & NOTIFY_START_BIT)
        {
            SEGGER_SYSVIEW_PrintfTarget("1-Pulse Task: single blink");

            if (led_pulse_interruptible(120, 700) == pdTRUE)
            {
                /* Interruptible inter-stage pause before passing control to Task 2 */
                if (xTaskNotifyWait(0, NOTIFY_ABORT_BIT, &notified_value, pdMS_TO_TICKS(200)) == pdFALSE)
                {
                    xTaskNotify(double_pulse_task_handle, NOTIFY_START_BIT, eSetBits);
                    continue;
                }
            }

            /* Reached if NOTIFY_ABORT_BIT interrupted either the pulse or the pause */
            HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, GPIO_PIN_RESET);
            SEGGER_SYSVIEW_PrintfTarget("1-Pulse Task: sequence aborted");
        }
    }
}

/**
 * @brief  Task 2: Waits for start bit, executes a double LED blink, and notifies Task 3.
 * @param  parameters Unused task parameter pointer.
 * @retval None
 */
static void led_double_pulse_handler(void* parameters)
{
    (void)parameters;
    uint32_t notified_value = 0;

    while (1)
    {
        /* Block indefinitely until NOTIFY_START_BIT arrives; clear all bits on exit */
        xTaskNotifyWait(0, ULONG_MAX, &notified_value, portMAX_DELAY);

        if (notified_value & NOTIFY_START_BIT)
        {
            SEGGER_SYSVIEW_PrintfTarget("2-Pulse Task: double blink");

            if ((led_pulse_interruptible(90, 120) == pdTRUE) &&
                (led_pulse_interruptible(90, 600) == pdTRUE))
            {
                /* Interruptible inter-stage pause before passing control to Task 3 */
                if (xTaskNotifyWait(0, NOTIFY_ABORT_BIT, &notified_value, pdMS_TO_TICKS(200)) == pdFALSE)
                {
                    xTaskNotify(triple_pulse_task_handle, NOTIFY_START_BIT, eSetBits);
                    continue;
                }
            }

            HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, GPIO_PIN_RESET);
            SEGGER_SYSVIEW_PrintfTarget("2-Pulse Task: sequence aborted");
        }
    }
}

/**
 * @brief  Task 3: Waits for start bit, executes a triple LED blink, and notifies Task 1.
 * @param  parameters Unused task parameter pointer.
 * @retval None
 */
static void led_triple_pulse_handler(void* parameters)
{
    (void)parameters;
    uint32_t notified_value = 0;

    while (1)
    {
        /* Block indefinitely until NOTIFY_START_BIT arrives; clear all bits on exit */
        xTaskNotifyWait(0, ULONG_MAX, &notified_value, portMAX_DELAY);

        if (notified_value & NOTIFY_START_BIT)
        {
            SEGGER_SYSVIEW_PrintfTarget("3-Pulse Task: triple blink");

            if ((led_pulse_interruptible(70, 100) == pdTRUE) &&
                (led_pulse_interruptible(70, 100) == pdTRUE) &&
                (led_pulse_interruptible(70, 500) == pdTRUE))
            {
                /* Interruptible inter-stage pause before wrapping back around to Task 1 */
                if (xTaskNotifyWait(0, NOTIFY_ABORT_BIT, &notified_value, pdMS_TO_TICKS(200)) == pdFALSE)
                {
                    xTaskNotify(single_pulse_task_handle, NOTIFY_START_BIT, eSetBits);
                    continue;
                }
            }

            HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, GPIO_PIN_RESET);
            SEGGER_SYSVIEW_PrintfTarget("3-Pulse Task: sequence aborted");
        }
    }
}

/**
 * @brief  Configures GPIOB Pin 3 as a push-pull output for the onboard user LED.
 * @retval None
 */
static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Ensure LED starts in the OFF state */
    HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, GPIO_PIN_RESET);

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin   = USER_LED_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(USER_LED_PORT, &GPIO_InitStruct);
}

/**
 * @brief  Configures the STM32F303K8 system clock using HSI and PLL.
 * @note   HSI (8 MHz) / 2 * 16 = 64 MHz SYSCLK, 64 MHz HCLK, 32 MHz APB1, 64 MHz APB2.
 * @retval None
 */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* Enable HSI oscillator and configure PLL (x16) */
    RCC_OscInitStruct.OscillatorType      = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState            = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState        = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource       = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLMUL          = RCC_PLL_MUL16;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        while (1) {}
    }

    /* Select PLL as system clock source and configure AHB/APB bus prescalers */
    RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                       RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        while (1) {}
    }
}
