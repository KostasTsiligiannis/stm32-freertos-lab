/**
 * @file    main.c
 * @author  Konstantinos Tsiligiannis
 * @brief   FreeRTOS Idle Hook Power Saving (__WFI Sleep Mode) on STM32F303K8.
 *
 * @details Demonstrates low-power CPU sleep mode inside `vApplicationIdleHook()` using
 *          the ARM Cortex-M4 `__WFI()` (Wait For Interrupt) instruction on a Nucleo-F303K8.
 *
 *          Visual Verification in SEGGER SystemView:
 *          - Enables `DBGMCU_CR_DBG_SLEEP` so SWD/RTT tracing remains active during Sleep.
 *          - Registers custom SystemView User Events (`WFI_Sleep_Enter` & `WFI_Wakeup`)
 *            to visually pinpoint exact sleep entry and interrupt wakeup boundaries
 *            (triggered by SysTick every 1ms and TIM2 every 2.0s).
 *          - Periodic LED tasks use blocking `vTaskDelay()` to yield the CPU to the Idle
 *            task, maximizing low-power sleep residency.
 */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "stm32f3xx_hal.h"
#include "SEGGER_SYSVIEW.h"
#include "power_saving_logic.h"

/* Hardware Mapping ----------------------------------------------------------*/
#define USER_LED_PORT GPIOB
#define USER_LED_PIN  GPIO_PIN_3   /**< Onboard User LED (LD3) on Nucleo-F303K8 */

/* SEGGER SystemView User Event IDs ------------------------------------------*/
#define SYSVIEW_EVENT_SLEEP_ENTER  35U
#define SYSVIEW_EVENT_SLEEP_WAKEUP 36U

/* Private Variables ---------------------------------------------------------*/
static power_saving_stats_t g_power_stats;

static TaskHandle_t fast_blink_task_handle = NULL;
static TaskHandle_t status_log_task_handle = NULL;

/* Private Function Prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);

static void led_blink_task(void *parameters);
static void periodic_report_task(void *parameters);

/* FreeRTOS Idle Hook --------------------------------------------------------*/

/**
 * @brief  FreeRTOS Idle Task Hook: Places STM32F303K8 into low-power Sleep Mode.
 * @note   Requires `#define configUSE_IDLE_HOOK 1` in `FreeRTOSConfig.h`.
 *         Executed continuously whenever no application tasks are Ready to run.
 * @retval None
 */
void vApplicationIdleHook(void)
{
    if (power_saving_should_sleep(&g_power_stats))
    {
        power_saving_record_enter(&g_power_stats);

        /* Ensure all memory accesses complete before halting CPU clock */
        __DSB();
        __WFI();
        __ISB();

        /* Execution resumes here immediately upon any enabled interrupt (SysTick / TIM2) */
        power_saving_record_exit(&g_power_stats);
    }
}


/* Interrupt Service Routines ------------------------------------------------*/

/**
 * @brief  TIM2 Global Interrupt Handler (Period: 2.0 seconds).
 * @details Demonstrates hardware interrupt wakeup from `__WFI()` Sleep Mode.
 */
void TIM2_IRQHandler(void)
{
    if ((TIM2->SR & TIM_SR_UIF) != 0U)
    {
        TIM2->SR &= ~TIM_SR_UIF;

        traceISR_ENTER();
        /* Simply waking the CPU from WFI; SystemView logs the ISR wakeup event */
        traceISR_EXIT();
    }
}

/* Application Entry Point ---------------------------------------------------*/

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();

    /* CRITICAL: Keep SWD debug & SEGGER RTT clocks active during CPU Sleep (__WFI) */
    HAL_DBGMCU_EnableDBGSleepMode();

    /* Enable ARM CoreSight TRCENA and DWT CYCCNT for sub-microsecond timestamps */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* Initialize power-saving state tracker */
    power_saving_init(&g_power_stats, 1);

    /* Initialize SEGGER SystemView and register human-readable names for WFI events */
    SEGGER_SYSVIEW_Conf();
    SEGGER_SYSVIEW_SendSysDesc("N=WFI_Sleep_Enter,I#35");
    SEGGER_SYSVIEW_SendSysDesc("N=WFI_Wakeup,I#36");

    BaseType_t status;

    /* Periodic LED task (500ms blocking delay -> yields CPU to Idle Hook) */
    status = xTaskCreate(led_blink_task, "LED_Blink_Task", 200, NULL, 2, &fast_blink_task_handle);
    configASSERT(status == pdPASS);

    /* Periodic telemetry task (2000ms blocking delay -> logs sleep cycle count) */
    status = xTaskCreate(periodic_report_task, "Sleep_Stats_Task", 256, NULL, 1, &status_log_task_handle);
    configASSERT(status == pdPASS);

    /* Configure TIM2 to trigger an external wakeup interrupt every 2.0 seconds */
    MX_TIM2_Init();

    /* Start FreeRTOS preemptive scheduler */
    vTaskStartScheduler();

    while (1)
    {
    }
}

/* FreeRTOS Application Tasks ------------------------------------------------*/

/**
 * @brief  Toggles onboard LED PB3 every 500 ms using blocking `vTaskDelay()`.
 */
static void led_blink_task(void *parameters)
{
    (void)parameters;

    while (1)
    {
        SEGGER_SYSVIEW_PrintfTarget("LED_Blink_Task: toggling PB3");
        HAL_GPIO_TogglePin(USER_LED_PORT, USER_LED_PIN);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

/**
 * @brief  Logs total WFI sleep entries every 2000 ms to SystemView Terminal.
 */
static void periodic_report_task(void *parameters)
{
    (void)parameters;

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(2000));
        SEGGER_SYSVIEW_PrintfHost("Sleep Stats: Entered WFI %u times",
                                  (unsigned int)g_power_stats.sleep_enter_count);
    }
}

/* Peripheral Initialization Functions ---------------------------------------*/

/**
 * @brief  Initializes TIM2 to generate an Update Interrupt every 2.0 seconds (at 64 MHz).
 */
static void MX_TIM2_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    TIM2->CR1 = 0U;
    TIM2->PSC = 63999U; /* 64 MHz / 64000 = 1 kHz (1 ms tick) */
    TIM2->ARR = 1999U;  /* 2000 ticks = 2.0 seconds */
    TIM2->EGR = TIM_EGR_UG;
    TIM2->SR  = 0U;
    TIM2->DIER |= TIM_DIER_UIE;

    HAL_NVIC_SetPriority(TIM2_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

    TIM2->CR1 |= TIM_CR1_CEN;
}

/**
 * @brief  Configures GPIOB Pin 3 (LD3) as a low-speed push-pull output.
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
 * @brief  Configures the STM32F303K8 system clock to 64 MHz using HSI and PLL.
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
