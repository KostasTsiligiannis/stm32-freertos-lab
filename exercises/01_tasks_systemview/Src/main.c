#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "stm32f3xx_hal.h"

#define DWT_CTRL    (*(volatile uint32_t*)0xE0001000)

void SystemClock_Config(void);
static void task1_handler(void* parameters);
static void task2_handler(void* parameters);

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    /* Enable trace and DWT cycle counter */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    SEGGER_SYSVIEW_Conf();

    TaskHandle_t task1_handle;
    TaskHandle_t task2_handle;
    BaseType_t status;

    status = xTaskCreate(task1_handler, "Task-1", 200, "Hello world from Task-1", 2, &task1_handle);
    configASSERT(status == pdPASS);

    status = xTaskCreate(task2_handler, "Task-2", 200, "Hello world from Task-2", 2, &task2_handle);
    configASSERT(status == pdPASS);

    vTaskStartScheduler();

    while (1) {}
}

static void task1_handler(void* parameters)
{
    char msg[100];
    while (1)
    {
        snprintf(msg, 100, "%s\n", (char*)parameters);
        SEGGER_SYSVIEW_PrintfTarget(msg);

        /* Μικρή καθυστέρηση CPU ώστε να μην μπουκώνει το RTT buffer */
        for (volatile uint32_t i = 0; i < 50000; i++);

        //taskYIELD(); // Σχολίασέ το (//taskYIELD();) αν θέλεις να δεις Round-Robin κάθε 1ms στο SysTick!
    }
}

static void task2_handler(void* parameters)
{
    char msg[100];
    while (1)
    {
        snprintf(msg, 100, "%s\n", (char*)parameters);
        SEGGER_SYSVIEW_PrintfTarget(msg);

        /* Μικρή καθυστέρηση CPU ώστε να μην μπουκώνει το RTT buffer */
        for (volatile uint32_t i = 0; i < 50000; i++);

        //taskYIELD(); // Σχολίασέ το (//taskYIELD();) αν θέλεις να δεις Round-Robin κάθε 1ms στο SysTick!
    }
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
        while(1);
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK

                                |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        while(1);
    }
}
