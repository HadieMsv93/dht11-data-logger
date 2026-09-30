
#include "rtc_time.h"

#include "main.h"

//time global library
#include <time.h>

#include "driverlib/sysctl.h"
#include "driverlib/hibernate.h"



//check the flag
volatile uint8_t timer_flag = 0;
//RTC ISR
//when define it instartup.c file, save 1 KBytes of RAM and increase speed of run
void RTC_IRQHandler(void)
{
    uint32_t status;
    status = HibernateIntStatus(true);


    if(status & HIBERNATE_INT_RTC_MATCH_0)
	{
		timer_flag = 1;

        //clear status flag
        HibernateIntClear(HIBERNATE_INT_RTC_MATCH_0);

        //wait for finish the write operation
	}
}


void RTC_Init(calendar_type_t *calender)
{
    //enable Hibernate clock
    SysCtlPeripheralEnable(SYSCTL_PERIPH_HIBERNATE);
    //wait for the clock is ready
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_HIBERNATE));

    //enable Hibernation module with system clock source for Hibernation clock
    HibernateEnableExpClk(SysCtlClockGet());
    //enable Hibernate clock source : External 32.768 KHz crystal
    HibernateClockConfig(HIBERNATE_OSC_HIGHDRIVE);

    //when define it instartup.c file, save 1 KBytes of RAM and increase speed of run
    //register RTC ISR
    //HibernateIntRegister(RTC_IRQHandler);

    //Enable RTC Interrupt
    HibernateIntEnable(HIBERNATE_INT_RTC_MATCH_0);
    //enable Hibernate module
    HibernateRTCEnable();

    //set calender
    RTC_TimeCalenderSet(calender);
}


void RTC_TimeCountSet(uint32_t seconds)
{
    //set the counter value based on seconds
    HibernateRTCSet(seconds);
}


uint32_t RTC_TimeCountGet(void)
{
    //get the counter value based on seconds
    return HibernateRTCGet();
}



//Calender type
void RTC_TimeCalenderSet(calendar_type_t *calender)
{
    //time.h -> struct_tm.h
    struct tm *time_ptr = {0};

    time_ptr->tm_sec    = calender->sec;
    time_ptr->tm_min    = calender->min;
    time_ptr->tm_hour   = calender->hour;
    time_ptr->tm_mday   = calender->date;
    time_ptr->tm_mon    = calender->month;
    time_ptr->tm_year   = calender->year;
    time_ptr->tm_wday   = calender->week;

    HibernateCalendarSet(time_ptr);
}


void RTC_TimeCalenderGet(calendar_type_t *calender)
{
    //time.h -> struct_tm.h
    struct tm *time_ptr  = {0};
    HibernateCalendarGet(time_ptr);

    calender->sec   = time_ptr->tm_sec;
    calender->min   = time_ptr->tm_min;
    calender->hour  = time_ptr->tm_hour;
    calender->date  = time_ptr->tm_mday;
    calender->month = time_ptr->tm_mon;
    calender->year  = time_ptr->tm_year;
    calender->week  = time_ptr->tm_wday;
}



//Alarm
void RTC_AlarmCountSet(uint32_t compared_seconds)
{
    //get current time seconds
    uint32_t current_seconds;
    current_seconds = HibernateRTCGet();

    //set alarm senconds duration
    uint32_t alarm_seconds;
    alarm_seconds = current_seconds + compared_seconds;
    //RTC match register 0
    HibernateRTCMatchSet(0, alarm_seconds);
}


//true or false
uint8_t RTC_AlarmCountIsMatch(void)
{
    return timer_flag;
}


void RTC_AlarmClearFlag(void)
{
    timer_flag = 0;
}