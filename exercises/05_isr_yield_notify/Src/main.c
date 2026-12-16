/**
 * @brief   FreeRTOS ISR-to-Task Notification & Ring Handoff on STM32F303K8 (Nucleo-F303K8).
 *
 * @details Demonstrates deterministic peripheral sharing (onboard LED LD3 on PB3) across
 *          three persistent FreeRTOS worker tasks without mutexes or dynamic task deletion.
 *          A hardware timer interrupt (TIM2, 3.5s period) notifies the active task via
 *          xTaskNotifyFromISR() and triggers an immediate context switch via portYIELD_FROM_ISR().
 *          Execution flow cycles continuously:
 *          Task 1 (1000 ms) -> Task 2 (500 ms) -> Task 3 (200 ms) -> Task 1...
 *
 * @note    Instrumented with SEGGER SystemView for real-time trace analysis.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "stm32f3xx_hal.h"
#include "SEGGER_SYSVIEW.h"

/* Hardware Configuration ----------------------------------------------------*/
#define USER_LED_PORT            GPIOB
#define USER_LED_PIN             GPIO_PIN_3

/* Direct-to-Task Notification Bitmasks --------------------------------------*/
#define NOTIFY_STAGE_SWITCH_BIT  (1UL << 0)  /**< Triggered by TIM2 ISR to advance to next stage */
#define NOTIFY_HANDOFF_START_BIT (1UL << 1)  /**< Triggered by previous task to claim LED ownership */

/* Private Function Prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);

static void led_single_pulse_handler(void *parameters);
static void led_double_pulse_handler(void *parameters);
static void led_triple_pulse_handler(void *parameters);

/* Shared RTOS Handles -------------------------------------------------------*/
static TaskHandle_t single_pulse_task_handle = NULL;
static TaskHandle_t double_pulse_task_handle = NULL;
static TaskHandle_t triple_pulse_task_handle = NULL;

/** @brief Points to the currently active task; updated inside critical sections. */
static TaskHandle_t volatile next_task_handle = NULL;

/**
 * @brief  TIM2 Update Interrupt Service Routine (fires every 3.5 seconds).
 * @details Signals the currently active LED task via bitmask notification and
 *          requests an immediate context switch if a higher-priority task was unblocked.
 */
void TIM2_IRQHandler(void)
{
    if ((TIM2->SR & TIM_SR_UIF) != 0U)
    {
        TIM2->SR &= ~TIM_SR_UIF;

        BaseType_t xHigherPriorityTaskWoken = pdFALSE;

        traceISR_ENTER();

        if (next_task_handle != NULL)
        {
            xTaskNotifyFromISR(next_task_handle,
                               NOTIFY_STAGE_SWITCH_BIT,
                               eSetBits,
                               &xHigherPriorityTaskWoken);
        }

        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);

        traceISR_EXIT();
    }
}

/**
 * @brief  Application entry point. Initializes clocks, GPIO, trace unit, and FreeRTOS tasks.
 */
int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();

    /* Enable ARM CoreSight DWT cycle counter for accurate SystemView timestamps */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* Initialize SystemView before task creation so task metadata is captured */
    SEGGER_SYSVIEW_Conf();

    BaseType_t status;

    status = xTaskCreate(led_single_pulse_handler, "LED_1Pulse_Task", 200, NULL, 3, &single_pulse_task_handle);
    configASSERT(status == pdPASS);

    status = xTaskCreate(led_double_pulse_handler, "LED_2Pulse_Task", 200, NULL, 2, &double_pulse_task_handle);
    configASSERT(status == pdPASS);

    status = xTaskCreate(led_triple_pulse_handler, "LED_3Pulse_Task", 200, NULL, 1, &triple_pulse_task_handle);
    configASSERT(status == pdPASS);

    /* Seed the execution ring by assigning initial ownership to Task 1 */
    next_task_handle = single_pulse_task_handle;
    xTaskNotify(single_pulse_task_handle, NOTIFY_HANDOFF_START_BIT, eSetBits);

    MX_TIM2_Init();
    vTaskStartScheduler();

    /* Execution reaches here only if insufficient FreeRTOS heap was available */
    while (1)
    {
    }
}

/**
 * @brief  Stage 1 Task: Toggles PB3 every 1000 ms until TIM2 ISR signals stage switch.
 * @param  parameters Unused task parameter.
 */
static void led_single_pulse_handler(void *parameters)
{
    (void)parameters;
    uint32_t notify_val = 0;

    while (1)
    {
        /* Block indefinitely until granted LED ownership by Task 3 (or initial seed) */
        xTaskNotifyWait(0, NOTIFY_HANDOFF_START_BIT, &notify_val, portMAX_DELAY);

        while (1)
        {
            SEGGER_SYSVIEW_PrintfTarget("1-Pulse Task: toggling PB3");
            HAL_GPIO_TogglePin(USER_LED_PORT, USER_LED_PIN);

            /* Wait 1000 ms or wake immediately upon TIM2 stage switch notification */
            if (xTaskNotifyWait(0, NOTIFY_STAGE_SWITCH_BIT, &notify_val, pdMS_TO_TICKS(1000)) == pdTRUE)
            {
                if (notify_val & NOTIFY_STAGE_SWITCH_BIT)
                {
                    /* Atomically update ISR target pointer before unblocking the next task */
                    portENTER_CRITICAL();
                    next_task_handle = double_pulse_task_handle;
                    portEXIT_CRITICAL();

                    SEGGER_SYSVIEW_PrintfTarget("1-Pulse Task: handoff to 2-Pulse Task");
                    xTaskNotify(double_pulse_task_handle, NOTIFY_HANDOFF_START_BIT, eSetBits);
                    break;
                }
            }
        }
    }
}

/**
 * @brief  Stage 2 Task: Toggles PB3 every 500 ms until TIM2 ISR signals stage switch.
 * @param  parameters Unused task parameter.
 */
static void led_double_pulse_handler(void *parameters)
{
    (void)parameters;
    uint32_t notify_val = 0;

    while (1)
    {
        /* Block indefinitely until granted LED ownership by Task 1 */
        xTaskNotifyWait(0, NOTIFY_HANDOFF_START_BIT, &notify_val, portMAX_DELAY);

        while (1)
        {
            SEGGER_SYSVIEW_PrintfTarget("2-Pulse Task: toggling PB3");
            HAL_GPIO_TogglePin(USER_LED_PORT, USER_LED_PIN);

            /* Wait 500 ms or wake immediately upon TIM2 stage switch notification */
            if (xTaskNotifyWait(0, NOTIFY_STAGE_SWITCH_BIT, &notify_val, pdMS_TO_TICKS(500)) == pdTRUE)
            {
                if (notify_val & NOTIFY_STAGE_SWITCH_BIT)
                {
                    portENTER_CRITICAL();
                    next_task_handle = triple_pulse_task_handle;
                    portEXIT_CRITICAL();

                    SEGGER_SYSVIEW_PrintfTarget("2-Pulse Task: handoff to 3-Pulse Task");
                    xTaskNotify(triple_pulse_task_handle, NOTIFY_HANDOFF_START_BIT, eSetBits);
                    break;
                }
            }
        }
    }
}

/**
 * @brief  Stage 3 Task: Toggles PB3 every 200 ms until TIM2 ISR signals stage switch.
 * @param  parameters Unused task parameter.
 */
static void led_triple_pulse_handler(void *parameters)
{
    (void)parameters;
    uint32_t notify_val = 0;

    while (1)
    {
        /* Block indefinitely until granted LED ownership by Task 2 */
        xTaskNotifyWait(0, NOTIFY_HANDOFF_START_BIT, &notify_val, portMAX_DELAY);

        while (1)
        {
            SEGGER_SYSVIEW_PrintfTarget("3-Pulse Task: toggling PB3");
            HAL_GPIO_TogglePin(USER_LED_PORT, USER_LED_PIN);

            /* Wait 200 ms or wake immediately upon TIM2 stage switch notification */
            if (xTaskNotifyWait(0, NOTIFY_STAGE_SWITCH_BIT, &notify_val, pdMS_TO_TICKS(200)) == pdTRUE)
            {
                if (notify_val & NOTIFY_STAGE_SWITCH_BIT)
                {
                    portENTER_CRITICAL();
                    next_task_handle = single_pulse_task_handle;
                    portEXIT_CRITICAL();

                    SEGGER_SYSVIEW_PrintfTarget("3-Pulse Task: handoff to 1-Pulse Task");
                    xTaskNotify(single_pulse_task_handle, NOTIFY_HANDOFF_START_BIT, eSetBits);
                    break;
                }
            }
        }
    }
}

/**
 * @brief  Configures TIM2 to generate an update interrupt every 3.5 seconds.
 * @note   Timer clock = 64 MHz; PSC = 63999 (1 kHz tick); ARR = 3499 (3.5 s period).
 *         NVIC priority is set to 6, safely below configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY (5).
 */
static void MX_TIM2_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    TIM2->CR1 = 0;
    TIM2->PSC = 63999;
    TIM2->ARR = 3499;
    TIM2->EGR = TIM_EGR_UG;
    TIM2->SR  = 0;
    TIM2->DIER |= TIM_DIER_UIE;

    HAL_NVIC_SetPriority(TIM2_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

    TIM2->CR1 |= TIM_CR1_CEN;
}

/**
 * @brief  Configures GPIOB Pin 3 (LD3) as a push-pull output.
 */
static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();

    HAL_GPIO_WritePin(USER_LED_PORT, USER_LED_PIN, GPIO_PIN_RESET);

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin   = USER_LED_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(USER_LED_PORT, &GPIO_InitStruct);
}

/**
 * @brief  Configures the system clock to 64 MHz using HSI (8 MHz / 2) and PLL (x16).
 */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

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
