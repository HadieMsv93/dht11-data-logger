#ifndef _RTC_HIBERNATE_H_
#define _RTC_HIBERNATE_H_


#include <stdint.h>




typedef struct
{
  volatile uint16_t year;       /*!< specifies the years of calendar.   */
  volatile uint8_t  month;      /*!< specifies the months of calendar.  */
  volatile uint8_t  date;       /*!< specifies the date of calendar.    */
  volatile uint8_t  hour;       /*!< specifies the hours of calendar.   */
  volatile uint8_t  min;        /*!< specifies the minutes of calendar. */
  volatile uint8_t  sec;        /*!< specifies the second of calendar.  */
  volatile uint8_t  week;       /*!< specifies the weeks of calendar.   */

} calendar_type_t;






void RTC_Init(calendar_type_t *calender);


//RTC counter value
void RTC_TimeCountSet(uint32_t seconds);

uint32_t RTC_TimeCountGet(void);



//RTC Calender Type
void RTC_TimeCalenderSet(calendar_type_t *calender);

void RTC_TimeCalenderGet(calendar_type_t *calender);


//Alarm
void RTC_AlarmCountSet(uint32_t compared_seconds);

//true or false
uint8_t RTC_AlarmCountIsMatch(void);

void RTC_AlarmClearFlag(void);


#endif