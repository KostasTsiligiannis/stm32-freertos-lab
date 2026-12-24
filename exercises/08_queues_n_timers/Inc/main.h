#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f3xx_hal.h"
#include <string.h>
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "timers.h"

/* Hardware Configuration ----------------------------------------------------*/
#define USER_LED_PORT GPIOB
#define USER_LED_PIN  GPIO_PIN_3

#define RTC_NOTIFY_TIMER_BIT  (1 << 0)  /**< Sent by rtc_report_callback every 1s */

/* Command structure passed by pointer via FreeRTOS notifications ------------*/
typedef struct
{
    uint8_t payload[10];
    uint32_t len;
} command_t;

/* Application states --------------------------------------------------------*/
typedef enum
{
    sMainMenu = 0,
    sLedEffect,
    sRtcMenu,
	sRtcTimeConfig,
	sRtcDateConfig,
	sRtcReport,
} state_t;

/* Exported Global Handles ---------------------------------------------------*/
extern TaskHandle_t handle_cmd_task;
extern TaskHandle_t handle_menu_task;
extern TaskHandle_t handle_print_task;
extern TaskHandle_t handle_led_task;
extern TaskHandle_t handle_rtc_task;
extern RTC_HandleTypeDef hrtc;
extern UART_HandleTypeDef huart2;
extern QueueHandle_t q_data;
extern QueueHandle_t q_print;
extern TimerHandle_t handle_led_timer[3];
extern TimerHandle_t rtc_timer;
extern state_t curr_state;

/* Task & Command Prototypes -------------------------------------------------*/
void menu_task(void *param);
void led_task(void *param);
void print_task(void *param);
void cmd_handler_task(void *param);
void rtc_task(void *param);

void process_command(command_t *cmd);
int extract_command(command_t *cmd);

/* LED Software Timer Effects ------------------------------------------------*/
void led_effect_stop(void);
void led_effect(int n);
void LED_effect1(void);
void LED_effect2(void);
void LED_effect3(void);

void show_time_date(void);
void rtc_configure_time(RTC_TimeTypeDef *time);
void rtc_configure_date(RTC_DateTypeDef *date);
int validate_rtc_information(RTC_TimeTypeDef *time , RTC_DateTypeDef *date);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
