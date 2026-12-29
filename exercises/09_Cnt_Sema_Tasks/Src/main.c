/**
 * @brief   FreeRTOS Counting Semaphore (ISR-to-Task Event Latching) on STM32F303K8.
 *
 * @details Self-contained implementation demonstrating how a FreeRTOS Counting
 *          Semaphore latches 5 rapid events generated inside an Interrupt Service
 *          Routine (`EXTI15_10_IRQHandler`), preventing event loss and immediately
 *          preempting a lower-priority task (`Periodic`).
 */

/* Standard & HAL Includes ---------------------------------------------------*/
#include "stm32f3xx_hal.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* FreeRTOS & SEGGER SystemView Includes -------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "SEGGER_SYSVIEW.h"

/* Hardware Configuration ------------------------------------*/
#define USER_LED_PORT GPIOB
#define USER_LED_PIN  GPIO_PIN_3

/* Global Variables & RTOS Handles -------------------------------------------*/
UART_HandleTypeDef huart2;
SemaphoreHandle_t xCountingSemaphore = NULL;

static char usr_msg[128] = {0};

/* Private Function Prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void prvSetupSoftwareInterrupt(void);
static void printmsg(const char *msg);

static void vHandlerTask(void *pvParameters);
static void vPeriodicTask(void *pvParameters);

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART2_UART_Init();

    /* Enable ARM CoreSight DWT cycle counter for accurate SystemView timestamps */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* Initialize SystemView before task creation */
    SEGGER_SYSVIEW_Conf();

    printmsg("\r\n=== Demo of Counting Semaphore (ISR Event Latching) ===\r\n");

    /* Create Counting Semaphore: Max count = 10, Initial count = 0 */
    xCountingSemaphore = xSemaphoreCreateCounting(10, 0);
    configASSERT(xCountingSemaphore != NULL);

    /* Enable software-triggered EXTI15_10 interrupt in NVIC */
    prvSetupSoftwareInterrupt();

    BaseType_t status;

    /* High-priority Handler Task (Priority 3): preempts Periodic Task immediately */
    status = xTaskCreate(vHandlerTask, "Handler", 160, NULL, 3, NULL);
    configASSERT(status == pdPASS);

    /* Lower-priority Periodic Task (Priority 1): simulates periodic hardware interrupts */
    status = xTaskCreate(vPeriodicTask, "Periodic", 160, NULL, 1, NULL);
    configASSERT(status == pdPASS);

    /* Start FreeRTOS Scheduler */
    vTaskStartScheduler();

    while (1)
    {
    }
}

/* FreeRTOS Tasks ------------------------------------------------------------*/

/**
 * @brief  Consumes latched semaphore tokens one by one and toggles LED PB3.
 */
static void vHandlerTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        /* Block indefinitely until at least one token is available */
        if (xSemaphoreTake(xCountingSemaphore, portMAX_DELAY) == pdTRUE)
        {
            UBaseType_t remaining = uxSemaphoreGetCount(xCountingSemaphore);

            HAL_GPIO_TogglePin(USER_LED_PORT, USER_LED_PIN);
            snprintf(usr_msg, sizeof(usr_msg),
                     "Handler task  - Processing event (Remaining tokens: %u)\r\n",
                     (unsigned int)remaining);
            printmsg(usr_msg);
        }
    }
}

/**
 * @brief  Periodically triggers EXTI15_10_IRQn via software every 1000 ms.
 */
static void vPeriodicTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));

        printmsg("\r\nPeriodic task - Pending the software interrupt...\r\n");

        /* Trigger EXTI15_10_IRQHandler via NVIC ISPR */
        NVIC_SetPendingIRQ(EXTI15_10_IRQn);

        /* Execution resumes here ONLY AFTER Handler task drains all 5 tokens */
        printmsg("Periodic task - Resuming after Handler drained all events.\r\n");
    }
}

/* Interrupt Service Routine & NVIC Setup ------------------------------------*/

static void prvSetupSoftwareInterrupt(void)
{
    /* Priority 6 is safely below configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY (5) */
    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/**
 * @brief  Simulated Button/External Interrupt Handler.
 * @details Gives the counting semaphore 5 consecutive times to demonstrate event
 *          latching without losing rapid interrupts, then forces a context switch.
 */
void EXTI15_10_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    traceISR_ENTER();

    /* Clear pending bit in NVIC */
    NVIC_ClearPendingIRQ(EXTI15_10_IRQn);

    /* Latch 5 rapid events into the counting semaphore */
    xSemaphoreGiveFromISR(xCountingSemaphore, &xHigherPriorityTaskWoken);
    xSemaphoreGiveFromISR(xCountingSemaphore, &xHigherPriorityTaskWoken);
    xSemaphoreGiveFromISR(xCountingSemaphore, &xHigherPriorityTaskWoken);
    xSemaphoreGiveFromISR(xCountingSemaphore, &xHigherPriorityTaskWoken);
    xSemaphoreGiveFromISR(xCountingSemaphore, &xHigherPriorityTaskWoken);

    /* Immediately switch to higher-priority Handler task upon ISR exit */
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);

    traceISR_EXIT();
}

/* Hardware & UART Initialization --------------------------------------------*/

static void printmsg(const char *msg)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)msg, (uint16_t)strlen(msg), HAL_MAX_DELAY);
}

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

static void MX_USART2_UART_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    /* Nucleo-F303K8 ST-Link VCP: PA2 = USART2_TX, PA15 = USART2_RX (AF7) */
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin       = GPIO_PIN_2 | GPIO_PIN_15;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_PULLUP;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    huart2.Instance          = USART2;
    huart2.Init.BaudRate     = 115200;
    huart2.Init.WordLength   = UART_WORDLENGTH_8B;
    huart2.Init.StopBits     = UART_STOPBITS_1;
    huart2.Init.Parity       = UART_PARITY_NONE;
    huart2.Init.Mode         = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK)
    {
        while (1) {}
    }
}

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
