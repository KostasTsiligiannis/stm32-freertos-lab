/**
 * @file    main.c
 * @author  Konstantinos Tsiligiannis
 * @brief   FreeRTOS Dynamic Task Priority Switching (vTaskPrioritySet) on STM32F303K8.
 *
 * @details Demonstrates runtime task priority inversion/swapping on a Nucleo-F303K8
 *          (64 MHz) using `vTaskPrioritySet()` triggered periodically by a TIM2
 *          hardware interrupt (every 3.5 seconds).
 *
 *          Key RTOS Concept Illustrated (Busy-Wait vs. Blocking Delay):
 *          - Task-1 (initial Priority 2) toggles LD3 (PB3) every 100 ms using `HAL_Delay()`.
 *          - Task-2 (initial Priority 3) toggles LD3 (PB3) every 1000 ms using `HAL_Delay()`.
 *          - Unlike `vTaskDelay()`, `HAL_Delay()` is a CPU-bound polling loop that never
 *            places the calling task into the Blocked state. Consequently, the higher-priority
 *            task monopolizes 100% of the CPU (0% Idle time) and starves the lower-priority
 *            task until TIM2 sets `status_switch` and `switch_priority()` swaps their ranks.
 *
 *          Instrumented with SEGGER SystemView for real-time CPU load and preemption analysis.
 */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "stm32f3xx_hal.h"
#include "SEGGER_SYSVIEW.h"

/* Hardware Mapping ----------------------------------------------------------*/
#define USER_LED_PORT GPIOB
#define USER_LED_PIN  GPIO_PIN_3   /**< Onboard User LED (LD3) on Nucleo-F303K8 */

/* Private Variables ---------------------------------------------------------*/

/**
 * @brief Software flag set inside `TIM2_IRQHandler` to request a runtime priority swap.
 * @note  Declared `volatile` to prevent compiler optimization across ISR/Task boundaries.
 */
static volatile BaseType_t status_switch = 0;

static TaskHandle_t task1_handle = NULL;
static TaskHandle_t task2_handle = NULL;

/* Private Function Prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);

static void task1_handler(void *parameters);
static void task2_handler(void *parameters);
static void switch_priority(void);

/* Interrupt Service Routines ------------------------------------------------*/

/**
 * @brief  TIM2 Global Interrupt Handler (Period: 3.5 seconds).
 * @details Clears the update interrupt flag and signals the active task to swap
 *          priorities upon completing its current polling delay.
 * @retval None
 */
void TIM2_IRQHandler(void)
{
    if ((TIM2->SR & TIM_SR_UIF) != 0U)
    {
        /* Clear TIM2 Update Interrupt Flag */
        TIM2->SR &= ~TIM_SR_UIF;

        traceISR_ENTER();
        status_switch = 1;
        traceISR_EXIT();
    }
}

/* Application Entry Point ---------------------------------------------------*/

/**
 * @brief  Main application entry point.
 * @details Configures system clocks (64 MHz), GPIO, ARM CoreSight DWT cycle counter,
 *          SEGGER SystemView, FreeRTOS tasks, and TIM2 before launching the scheduler.
 * @retval int (Never returns under normal RTOS operation)
 */
int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();

    /* Enable ARM CoreSight TRCENA and DWT CYCCNT for sub-microsecond SystemView timestamps */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* Initialize SystemView prior to task creation to capture task metadata */
    SEGGER_SYSVIEW_Conf();

    BaseType_t status;

    /* Task-1 starts at Priority 2 (lower) -> fast 100 ms blink rate */
    status = xTaskCreate(task1_handler, "Task-1", 200, NULL, 2, &task1_handle);
    configASSERT(status == pdPASS);

    /* Task-2 starts at Priority 3 (higher) -> slow 1000 ms blink rate */
    status = xTaskCreate(task2_handler, "Task-2", 200, NULL, 3, &task2_handle);
    configASSERT(status == pdPASS);

    /* Start TIM2 hardware timer (3.5s interrupt interval) */
    MX_TIM2_Init();

    /* Hand control over to the FreeRTOS preemptive scheduler */
    vTaskStartScheduler();

    /* Trap CPU if scheduler fails due to insufficient FreeRTOS heap */
    while (1)
    {
    }
}

/* FreeRTOS Tasks & Priority Control -----------------------------------------*/

/**
 * @brief  Atomically swaps the runtime priorities of Task-1 and Task-2.
 * @details Reads the current priorities of both tasks via `uxTaskPriorityGet()` and
 *          exchanges them using `vTaskPrioritySet()`.
 * @note   The priority of the peer task is raised *before* lowering the calling task's
 *         priority. Raising the peer task triggers an immediate preemptive context switch,
 *         ensuring both priority updates complete cleanly without leaving both tasks at
 *         equal priority.
 * @retval None
 */
static void switch_priority(void)
{
    UBaseType_t p1, p2;
    TaskHandle_t curr;
    BaseType_t do_switch = 0;

    /* Safely read and clear the ISR flag inside a critical section */
    portENTER_CRITICAL();
    if (status_switch)
    {
        status_switch = 0;
        do_switch = 1;
    }
    portEXIT_CRITICAL();

    if (do_switch)
    {
        p1 = uxTaskPriorityGet(task1_handle);
        p2 = uxTaskPriorityGet(task2_handle);

        curr = xTaskGetCurrentTaskHandle();

        SEGGER_SYSVIEW_PrintfTarget("Swapping priorities!");

        if (curr == task1_handle)
        {
            vTaskPrioritySet(task2_handle, p1); /* Raise Task-2 -> immediate preemption */
            vTaskPrioritySet(task1_handle, p2); /* Lower Task-1 (executes when Task-1 resumes) */
        }
        else
        {
            vTaskPrioritySet(task1_handle, p2); /* Raise Task-1 -> immediate preemption */
            vTaskPrioritySet(task2_handle, p1); /* Lower Task-2 (executes when Task-2 resumes) */
        }
    }
}

/**
 * @brief  Task-1: Toggles PB3 every 100 ms using a CPU-bound polling delay (`HAL_Delay`).
 * @param  parameters Unused task parameter pointer.
 * @retval None
 */
static void task1_handler(void *parameters)
{
    (void)parameters;

    while (1)
    {
        SEGGER_SYSVIEW_PrintfTarget("Task-1 (100ms) toggling PB3");
        HAL_GPIO_TogglePin(USER_LED_PORT, USER_LED_PIN);
        HAL_Delay(100);
        switch_priority();
    }
}

/**
 * @brief  Task-2: Toggles PB3 every 1000 ms using a CPU-bound polling delay (`HAL_Delay`).
 * @param  parameters Unused task parameter pointer.
 * @retval None
 */
static void task2_handler(void *parameters)
{
    (void)parameters;

    while (1)
    {
        SEGGER_SYSVIEW_PrintfTarget("Task-2 (1000ms) toggling PB3");
        HAL_GPIO_TogglePin(USER_LED_PORT, USER_LED_PIN);
        HAL_Delay(1000);
        switch_priority();
    }
}

/* Peripheral Initialization Functions ---------------------------------------*/

/**
 * @brief  Initializes TIM2 to generate an Update Interrupt every 3.5 seconds.
 * @note   Timer Clock = 64 MHz (APB1 Timer Clock = 2 * 32 MHz PCLK1).
 *         Tick Frequency = 64 MHz / (63999 + 1) = 1 kHz (1 ms per tick).
 *         Interrupt Period = (3499 + 1) * 1 ms = 3500 ms (3.5 s).
 * @retval None
 */
static void MX_TIM2_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    TIM2->CR1 = 0U;
    TIM2->PSC = 63999U;
    TIM2->ARR = 3499U;
    TIM2->EGR = TIM_EGR_UG;   /* Force update event to load prescaler immediately */
    TIM2->SR  = 0U;           /* Clear pending update flag generated by UG */
    TIM2->DIER |= TIM_DIER_UIE;

    /* NVIC priority 6 is safely below configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY (5) */
    HAL_NVIC_SetPriority(TIM2_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

    TIM2->CR1 |= TIM_CR1_CEN;
}

/**
 * @brief  Configures GPIOB Pin 3 (LD3) as a low-speed push-pull output.
 * @retval None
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
 * @note   SYSCLK = (HSI 8 MHz / 2) * 16 = 64 MHz
 *         HCLK   = 64 MHz (AHB Prescaler = 1)
 *         PCLK1  = 32 MHz (APB1 Prescaler = 2 -> APB1 Timers run at 64 MHz)
 *         PCLK2  = 64 MHz (APB2 Prescaler = 1)
 * @retval None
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
