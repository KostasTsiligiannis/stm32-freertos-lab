#include "unity.h"
#include <stdint.h>

/* Minimal HAL RTC struct definitions for off-target host testing */
typedef struct
{
    uint8_t Hours;
    uint8_t Minutes;
    uint8_t Seconds;
} RTC_TimeTypeDef;

typedef struct
{
    uint8_t WeekDay;
    uint8_t Month;
    uint8_t Date;
    uint8_t Year;
} RTC_DateTypeDef;

/* Prototype of the pure validation function under test */
int validate_rtc_information(RTC_TimeTypeDef *time, RTC_DateTypeDef *date);

/* Include only the validation logic or link against a clean unit */
int validate_rtc_information(RTC_TimeTypeDef *time, RTC_DateTypeDef *date)
{
    if (time != NULL)
    {
        if ((time->Hours == 0) || (time->Hours > 12) || (time->Minutes > 59) || (time->Seconds > 59))
        {
            return 1;
        }
    }

    if (date != NULL)
    {
        if ((date->Date == 0) || (date->Date > 31) ||
            (date->WeekDay == 0) || (date->WeekDay > 7) ||
            (date->Year > 99) ||
            (date->Month == 0) || (date->Month > 12))
        {
            return 1;
        }
    }

    return 0;
}

void setUp(void) {}
void tearDown(void) {}

void test_valid_time_returns_zero(void)
{
    RTC_TimeTypeDef t = { .Hours = 12, .Minutes = 59, .Seconds = 59 };
    TEST_ASSERT_EQUAL_INT(0, validate_rtc_information(&t, NULL));
}

void test_invalid_time_returns_one(void)
{
    RTC_TimeTypeDef t_zero_hr = { .Hours = 0, .Minutes = 10, .Seconds = 10 };
    RTC_TimeTypeDef t_high_hr = { .Hours = 13, .Minutes = 10, .Seconds = 10 };
    RTC_TimeTypeDef t_high_min = { .Hours = 10, .Minutes = 60, .Seconds = 10 };

    TEST_ASSERT_EQUAL_INT(1, validate_rtc_information(&t_zero_hr, NULL));
    TEST_ASSERT_EQUAL_INT(1, validate_rtc_information(&t_high_hr, NULL));
    TEST_ASSERT_EQUAL_INT(1, validate_rtc_information(&t_high_min, NULL));
}

void test_valid_date_returns_zero(void)
{
    RTC_DateTypeDef d = { .Date = 31, .Month = 12, .WeekDay = 7, .Year = 26 };
    TEST_ASSERT_EQUAL_INT(0, validate_rtc_information(NULL, &d));
}

void test_invalid_date_returns_one(void)
{
    RTC_DateTypeDef d_zero_day = { .Date = 0, .Month = 5, .WeekDay = 2, .Year = 26 };
    RTC_DateTypeDef d_high_mon = { .Date = 15, .Month = 13, .WeekDay = 2, .Year = 26 };
    RTC_DateTypeDef d_high_yr  = { .Date = 15, .Month = 5, .WeekDay = 2, .Year = 100 };

    TEST_ASSERT_EQUAL_INT(1, validate_rtc_information(NULL, &d_zero_day));
    TEST_ASSERT_EQUAL_INT(1, validate_rtc_information(NULL, &d_high_mon));
    TEST_ASSERT_EQUAL_INT(1, validate_rtc_information(NULL, &d_high_yr));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_valid_time_returns_zero);
    RUN_TEST(test_invalid_time_returns_one);
    RUN_TEST(test_valid_date_returns_zero);
    RUN_TEST(test_invalid_date_returns_one);
    return UNITY_END();
}
