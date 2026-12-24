#include "main.h"

const char *msg_inv = "\r\n//// Invalid option ////\r\n";

void menu_task(void *param)
{
    (void)param;
    uint32_t cmd_addr;
    command_t *cmd;
    int option;

    const char *msg_menu = "\r\n========================\r\n"
                           "|         Menu         |\r\n"
                           "========================\r\n"
                           "LED effect     ----> 0\r\n"
                           "Date and time  ----> 1\r\n"
                           "Stop reporting ----> 2\r\n"
                           "Enter your choice here : ";

    const char *msg_rep_stop = "\r\n[RTC reporting stopped]\r\n";

    while (1)
    {
        xQueueSend(q_print, &msg_menu, portMAX_DELAY);

        /* Wait for command pointer notification from cmd_handler_task */
        xTaskNotifyWait(0, 0, &cmd_addr, portMAX_DELAY);
        cmd = (command_t *)cmd_addr;

        if (cmd->len == 1)
        {
            /* Quick shortcut: pressing 's' stops active RTC reporting immediately */
            if ((cmd->payload[0] == '2') && (xTimerIsTimerActive(rtc_timer) != pdFALSE))
            {
                xTimerStop(rtc_timer, portMAX_DELAY);
                xQueueSend(q_print, &msg_rep_stop, portMAX_DELAY);
                continue;
            }

            option = cmd->payload[0] - '0';
            switch (option)
            {
                case 0:
                    curr_state = sLedEffect;
                    xTaskNotify(handle_led_task, 0, eNoAction);
                    break;
                case 1:
                    curr_state = sRtcMenu;
                    xTaskNotify(handle_rtc_task, 0, eNoAction);
                    break;
                default:
                    xQueueSend(q_print, &msg_inv, portMAX_DELAY);
                    continue;
            }
        }
        else
        {
            xQueueSend(q_print, &msg_inv, portMAX_DELAY);
            continue;
        }

        /* Suspend until selected sub-menu task finishes and notifies menu_task */
        xTaskNotifyWait(0, 0, NULL, portMAX_DELAY);
    }
}

void led_task(void *param)
{
    (void)param;
    uint32_t cmd_addr;
    command_t *cmd;

    const char *msg_led = "\r\n========================\r\n"
                          "|      LED Effect      |\r\n"
                          "========================\r\n"
                          "(none,e1,e2,e3)\r\n"
                          "Enter your choice here : ";

    while (1)
    {
        xTaskNotifyWait(0, 0, NULL, portMAX_DELAY);
        xQueueSend(q_print, &msg_led, portMAX_DELAY);

        xTaskNotifyWait(0, 0, &cmd_addr, portMAX_DELAY);
        cmd = (command_t *)cmd_addr;

        if (cmd->len <= 4)
        {
            if (!strcmp((char *)cmd->payload, "none"))
                led_effect_stop();
            else if (!strcmp((char *)cmd->payload, "e1"))
                led_effect(1);
            else if (!strcmp((char *)cmd->payload, "e2"))
                led_effect(2);
            else if (!strcmp((char *)cmd->payload, "e3"))
                led_effect(3);
            else
                xQueueSend(q_print, &msg_inv, portMAX_DELAY);
        }
        else
        {
            xQueueSend(q_print, &msg_inv, portMAX_DELAY);
        }

        curr_state = sMainMenu;
        xTaskNotify(handle_menu_task, 0, eNoAction);
    }
}

void print_task(void *param)
{
    (void)param;
    char *msg;

    while (1)
    {
        xQueueReceive(q_print, &msg, portMAX_DELAY);
        HAL_UART_Transmit(&huart2, (uint8_t *)msg, (uint16_t)strlen(msg), HAL_MAX_DELAY);
    }
}

void cmd_handler_task(void *param)
{
    (void)param;
    BaseType_t ret;
    command_t cmd;

    while (1)
    {
        ret = xTaskNotifyWait(0, 0, NULL, portMAX_DELAY);
        if (ret == pdTRUE)
        {
            process_command(&cmd);
        }
    }
}

void process_command(command_t *cmd)
{
    if (extract_command(cmd) != 0)
    {
        return;
    }

    switch (curr_state)
    {
        case sMainMenu:
            xTaskNotify(handle_menu_task, (uint32_t)cmd, eSetValueWithOverwrite);
            break;

        case sLedEffect:
            xTaskNotify(handle_led_task, (uint32_t)cmd, eSetValueWithOverwrite);
            break;

        case sRtcMenu:
        case sRtcTimeConfig:
        case sRtcDateConfig:
        case sRtcReport:
            xTaskNotify(handle_rtc_task, (uint32_t)cmd, eSetValueWithOverwrite);
            break;
    }
}

int extract_command(command_t *cmd)
{
    uint8_t item = 0;
    BaseType_t status;

    status = uxQueueMessagesWaiting(q_data);
    if (!status)
        return -1;

    uint8_t i = 0;
    do
    {
        status = xQueueReceive(q_data, &item, 0);
        if (status == pdTRUE && i < sizeof(cmd->payload))
        {
            cmd->payload[i++] = item;
        }
    } while (item != '\n' && item != '\r' && status == pdTRUE);

    if (i >= 1)
    {
        cmd->payload[i - 1] = '\0';
        cmd->len = i - 1;
    }

    return 0;
}

uint8_t getnumber(uint8_t *p, int len)
{
    int value;

    if (len > 1)
        value = (((p[0] - 48) * 10) + (p[1] - 48));
    else
        value = p[0] - 48;

    return (uint8_t)value;
}

void rtc_task(void *param)
{
    (void)param;

    const char *msg_rtc1 = "\r\n========================\r\n"
                           "|         RTC          |\r\n"
                           "========================\r\n";

    const char *msg_rtc2 = "Configure Time            ----> 0\r\n"
                           "Configure Date            ----> 1\r\n"
                           "Enable reporting          ----> 2\r\n"
                           "Exit                      ----> 3\r\n"
                           "Enter your choice here : ";

    const char *msg_rtc_hh     = "\r\nEnter hour(1-12): ";
    const char *msg_rtc_mm     = "\r\nEnter minutes(0-59): ";
    const char *msg_rtc_ss     = "\r\nEnter seconds(0-59): ";

    const char *msg_rtc_dd     = "\r\nEnter date(1-31): ";
    const char *msg_rtc_mo     = "\r\nEnter month(1-12): ";
    const char *msg_rtc_day    = "\r\nEnter day(1-7 sun:1): ";
    const char *msg_rtc_yr     = "\r\nEnter year(0-99): ";

    const char *msg_conf       = "\r\nConfiguration successful\r\n";
    const char *msg_rtc_report = "\r\nEnable time&date reporting(y/n)?: ";

    uint32_t notify_val = 0;
    command_t *cmd;
    static int rtc_state = 0;
    int menu_code;

    RTC_TimeTypeDef time = {0};
    RTC_DateTypeDef date = {0};

    #define HH_CONFIG     0
    #define MM_CONFIG     1
    #define SS_CONFIG     2

    #define DATE_CONFIG   0
    #define MONTH_CONFIG  1
    #define DAY_CONFIG    2
    #define YEAR_CONFIG   3

    while (1)
    {
        xTaskNotifyWait(0, 0xFFFFFFFFUL, &notify_val, portMAX_DELAY);

        if ((notify_val & RTC_NOTIFY_TIMER_BIT) != 0U)
        {
            show_time_date();
            continue;
        }

        xQueueSend(q_print, &msg_rtc1, portMAX_DELAY);
        show_time_date();
        xQueueSend(q_print, &msg_rtc2, portMAX_DELAY);

        while (curr_state != sMainMenu)
        {
            xTaskNotifyWait(0, 0xFFFFFFFFUL, &notify_val, portMAX_DELAY);

            if ((notify_val & RTC_NOTIFY_TIMER_BIT) != 0U)
            {
                show_time_date();
                continue;
            }

            cmd = (command_t *)notify_val;

            switch (curr_state)
            {
                case sRtcMenu:
                {
                    if (cmd->len == 1)
                    {
                        menu_code = cmd->payload[0] - '0';
                        switch (menu_code)
                        {
                            case 0:
                                curr_state = sRtcTimeConfig;
                                xQueueSend(q_print, &msg_rtc_hh, portMAX_DELAY);
                                break;
                            case 1:
                                curr_state = sRtcDateConfig;
                                xQueueSend(q_print, &msg_rtc_dd, portMAX_DELAY);
                                break;
                            case 2:
                                curr_state = sRtcReport;
                                xQueueSend(q_print, &msg_rtc_report, portMAX_DELAY);
                                break;
                            case 3:
                                curr_state = sMainMenu;
                                break;
                            default:
                                curr_state = sMainMenu;
                                xQueueSend(q_print, &msg_inv, portMAX_DELAY);
                                break;
                        }
                    }
                    else
                    {
                        curr_state = sMainMenu;
                        xQueueSend(q_print, &msg_inv, portMAX_DELAY);
                    }
                    break;
                }

                case sRtcTimeConfig:
                {
                    switch (rtc_state)
                    {
                        case HH_CONFIG:
                        {
                            uint8_t hour = getnumber(cmd->payload, cmd->len);
                            time.Hours = hour;
                            rtc_state = MM_CONFIG;
                            xQueueSend(q_print, &msg_rtc_mm, portMAX_DELAY);
                            break;
                        }
                        case MM_CONFIG:
                        {
                            uint8_t min = getnumber(cmd->payload, cmd->len);
                            time.Minutes = min;
                            rtc_state = SS_CONFIG;
                            xQueueSend(q_print, &msg_rtc_ss, portMAX_DELAY);
                            break;
                        }
                        case SS_CONFIG:
                        {
                            uint8_t sec = getnumber(cmd->payload, cmd->len);
                            time.Seconds = sec;
                            if (!validate_rtc_information(&time, NULL))
                            {
                                rtc_configure_time(&time);
                                xQueueSend(q_print, &msg_conf, portMAX_DELAY);
                                show_time_date();
                            }
                            else
                            {
                                xQueueSend(q_print, &msg_inv, portMAX_DELAY);
                            }
                            rtc_state = 0;
                            curr_state = sMainMenu;
                            break;
                        }
                    }
                    break;
                }

                case sRtcDateConfig:
                {
                    switch (rtc_state)
                    {
                        case DATE_CONFIG:
                        {
                            uint8_t d = getnumber(cmd->payload, cmd->len);
                            date.Date = d;
                            rtc_state = MONTH_CONFIG;
                            xQueueSend(q_print, &msg_rtc_mo, portMAX_DELAY);
                            break;
                        }
                        case MONTH_CONFIG:
                        {
                            uint8_t month = getnumber(cmd->payload, cmd->len);
                            date.Month = month;
                            rtc_state = DAY_CONFIG;
                            xQueueSend(q_print, &msg_rtc_day, portMAX_DELAY);
                            break;
                        }
                        case DAY_CONFIG:
                        {
                            uint8_t day = getnumber(cmd->payload, cmd->len);
                            date.WeekDay = day;
                            rtc_state = YEAR_CONFIG;
                            xQueueSend(q_print, &msg_rtc_yr, portMAX_DELAY);
                            break;
                        }
                        case YEAR_CONFIG:
                        {
                            uint8_t year = getnumber(cmd->payload, cmd->len);
                            date.Year = year;

                            if (!validate_rtc_information(NULL, &date))
                            {
                                rtc_configure_date(&date);
                                xQueueSend(q_print, &msg_conf, portMAX_DELAY);
                                show_time_date();
                            }
                            else
                            {
                                xQueueSend(q_print, &msg_inv, portMAX_DELAY);
                            }

                            curr_state = sMainMenu;
                            rtc_state = 0;
                            break;
                        }
                    }
                    break;
                }

                case sRtcReport:
                {
                    if (cmd->len == 1)
                    {
                        if (cmd->payload[0] == 'y')
                        {
                            if (xTimerIsTimerActive(rtc_timer) == pdFALSE)
                                xTimerStart(rtc_timer, portMAX_DELAY);
                        }
                        else if (cmd->payload[0] == 'n')
                        {
                            xTimerStop(rtc_timer, portMAX_DELAY);
                        }
                        else
                        {
                            xQueueSend(q_print, &msg_inv, portMAX_DELAY);
                        }
                    }
                    else
                    {
                        xQueueSend(q_print, &msg_inv, portMAX_DELAY);
                    }

                    curr_state = sMainMenu;
                    break;
                }

                default:
                    curr_state = sMainMenu;
                    break;
            }
        }

        xTaskNotify(handle_menu_task, 0, eNoAction);
    }
}
