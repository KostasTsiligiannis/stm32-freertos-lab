#include "main.h"

/* Global Handles & State ----------------------------------------------------*/
UART_HandleTypeDef huart2;
RTC_HandleTypeDef hrtc;
TaskHandle_t handle_cmd_task   = NULL;
TaskHandle_t handle_menu_task  = NULL;
TaskHandle_t handle_print_task = NULL;
TaskHandle_t handle_led_task   = NULL;
TaskHandle_t handle_rtc_task   = NULL;

QueueHandle_t q_data  = NULL;
QueueHandle_t q_print = NULL;

TimerHandle_t handle_led_timer[3];
TimerHandle_t rtc_timer;

volatile uint8_t user_data;
state_t curr_state = sMainMenu;

/* Private Function Prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void led_effect_callback(TimerHandle_t xTimer);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_RTC_Init(void);
void rtc_report_callback(TimerHandle_t xTimer);

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_RTC_Init();
    MX_USART2_UART_Init();

    /* Enable ARM CoreSight DWT cycle counter for accurate SystemView timestamps */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* Initialize SystemView before task creation so task metadata is captured */
    SEGGER_SYSVIEW_Conf();

    BaseType_t status;

    status = xTaskCreate(menu_task, "menu_task", 130, NULL, 2, &handle_menu_task);
    configASSERT(status == pdPASS);

    status = xTaskCreate(cmd_handler_task, "cmd_task", 130, NULL, 2, &handle_cmd_task);
    configASSERT(status == pdPASS);

    status = xTaskCreate(print_task, "print_task", 130, NULL, 2, &handle_print_task);
    configASSERT(status == pdPASS);

    status = xTaskCreate(led_task, "led_task", 130, NULL, 2, &handle_led_task);
    configASSERT(status == pdPASS);

    status = xTaskCreate(rtc_task, "rtc_task", 140, NULL, 2, &handle_rtc_task);
    configASSERT(status == pdPASS);

    /* Input character queue (1 byte per item) */
    q_data = xQueueCreate(10, sizeof(char));
    configASSERT(q_data != NULL);

    /* Output message queue (4-byte string pointer per item) */
    q_print = xQueueCreate(10, sizeof(char *));
    configASSERT(q_print != NULL);

    /* Create 3 Software Timers (100ms period for non-blocking pulse patterns) */
    for (int i = 0; i < 3; i++) handle_led_timer[i] = xTimerCreate("led_timer", pdMS_TO_TICKS(100), pdTRUE, (void *)(uint32_t)(i + 1), led_effect_callback);

    rtc_timer = xTimerCreate("rtc_timer", pdMS_TO_TICKS(1000), pdTRUE, NULL, rtc_report_callback);

    /* Arm non-blocking 1-byte UART interrupt reception */
    HAL_UART_Receive_IT(&huart2, (uint8_t *)&user_data, 1);

    vTaskStartScheduler();

    while (1)
    {
    }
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

    HAL_NVIC_SetPriority(USART2_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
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

static void MX_RTC_Init(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();

    __HAL_RCC_LSI_ENABLE();
    while (__HAL_RCC_GET_FLAG(RCC_FLAG_LSIRDY) == RESET) {}

    RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_RTC;
    PeriphClkInit.RTCClockSelection    = RCC_RTCCLKSOURCE_LSI;
    HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit);

    __HAL_RCC_RTC_ENABLE();

    hrtc.Instance            = RTC;
    hrtc.Init.HourFormat     = RTC_HOURFORMAT_12;
    hrtc.Init.AsynchPrediv   = 127;
    hrtc.Init.SynchPrediv    = 311; /* ~40 kHz LSI / (128 * 312) = 1 Hz */
    hrtc.Init.OutPut         = RTC_OUTPUT_DISABLE;
    hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
    hrtc.Init.OutPutType     = RTC_OUTPUT_TYPE_OPENDRAIN;
    if (HAL_RTC_Init(&hrtc) != HAL_OK)
    {
        while (1) {}
    }

    /* Initial time & date: 12:00:00 AM, 01-01-2026 */
    RTC_TimeTypeDef sTime = {0};
    sTime.Hours          = 12;
    sTime.Minutes        = 0;
    sTime.Seconds        = 0;
    sTime.TimeFormat     = RTC_HOURFORMAT12_AM;
    sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    sTime.StoreOperation = RTC_STOREOPERATION_RESET;
    HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);

    RTC_DateTypeDef sDate = {0};
    sDate.WeekDay = RTC_WEEKDAY_THURSDAY;
    sDate.Month   = RTC_MONTH_JANUARY;
    sDate.Date    = 1;
    sDate.Year    = 26;
    HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    (void)huart;
    uint8_t dummy;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (!xQueueIsQueueFullFromISR(q_data))
    {
        xQueueSendFromISR(q_data, (void *)&user_data, &xHigherPriorityTaskWoken);
    }
    else
    {
        if (user_data == '\n' || user_data == '\r')
        {
            xQueueReceiveFromISR(q_data, (void *)&dummy, &xHigherPriorityTaskWoken);
            xQueueSendFromISR(q_data, (void *)&user_data, &xHigherPriorityTaskWoken);
        }
    }

    if (user_data == '\n' || user_data == '\r')
    {
        xTaskNotifyFromISR(handle_cmd_task, 0, eNoAction, &xHigherPriorityTaskWoken);
    }

    HAL_UART_Receive_IT(&huart2, (uint8_t *)&user_data, 1);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void rtc_report_callback(TimerHandle_t xTimer)
{
    (void)xTimer;
    if (handle_rtc_task != NULL)
    {
        xTaskNotify(handle_rtc_task, RTC_NOTIFY_TIMER_BIT, eSetBits);
    }
}

void led_effect_callback(TimerHandle_t xTimer)
{
    int id = (uint32_t)pvTimerGetTimerID(xTimer);

    switch (id)
    {
        case 1: LED_effect1(); break;
        case 2: LED_effect2(); break;
        case 3: LED_effect3(); break;
        default: break;
    }
}
