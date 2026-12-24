#include "stm32f3xx_hal.h"
#include "SEGGER_SYSVIEW_FreeRTOS.h"

extern UART_HandleTypeDef huart2;

void USART2_IRQHandler(void)
{
    traceISR_ENTER();
    HAL_UART_IRQHandler(&huart2);
    traceISR_EXIT();
}

void NMI_Handler(void) { while (1) {} }
void HardFault_Handler(void) { while (1) {} }
void MemManage_Handler(void) { while (1) {} }
void BusFault_Handler(void) { while (1) {} }
void UsageFault_Handler(void) { while (1) {} }
void DebugMon_Handler(void) {}
