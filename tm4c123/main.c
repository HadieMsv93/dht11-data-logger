
#include "main.h"

#include <stdio.h>

#include "dht.h"
#include "csv_file.h"
#include "http_googleSheet.h"
#include "mqtt_adafruit.h"

#include "rtc_time.h"
#include "clock_config.h"




//RTC
//send data every 2 hours = 2*60*60 = 7200
static const uint32_t SET_HOURS_EVERY_LOGING = 7200;




int main(void)
{

    //initializing
    //initialize system config
    SystemClockConfig();
    //Initialize systick
    SysTick_Init();
    //DHT11 Pin Configure
    DHT11_Init();
    //mount SD card in SPI Bus
    CSVFile_MountCreate();
    //init esp8266 module and wifi connection in http protocol
    GoogleSheet_InitializeWiFi(); 

    //init esp8266 module and wifi connection and set adafruit broker in mqtt protocol
    Adafruit_InitializeWiFi();
    

    //Declear Parameters
    //DHT11
    float temprature;
    float humidity;

    //RTC data
    calendar_type_t time_date;
    //set calender and time of now
    time_date.date  = 26;
    time_date.month = 7;
    time_date.year  = 2026;
    time_date.hour  = 13;
    time_date.min   = 0;
    time_date.sec   = 0;
    RTC_Init(&time_date);

    //RTC Alarm A
    uint32_t alarm_time;
    //send data an time as ISO8601 format : char t_buf[25] = "%04d-%02d-%02dT%02d:%02d:%02dZ"
    char timeStamp[30];

    //get time and add step time
    alarm_time = RTC_TimeCountGet();
    //set an Alarm every 2 hours
    alarm_time += SET_HOURS_EVERY_LOGING;
    //set Alarm
    RTC_AlarmCountSet(alarm_time);

   

    while(1)
    {

        //logging data every 2 hours
        //check RTC 2 hours Alarm
        if(RTC_AlarmCountIsMatch())
        {
		    //clear alarm flag -> countint to next two hours
		    RTC_AlarmClearFlag();

            DHT11_begin();
            temprature = DHT11_getTemperature();
            humidity = DHT11_getHumidity();


            //RTC -> get RTC time count
            //get date and time
            RTC_TimeCalenderGet(&time_date);
            //2026-07-18T19:30:00Z
            sprintf(timeStamp, "%04d-%02d-%02dT%02d:%02d:%02dZ",
                                time_date.year,
                                time_date.month,
                                time_date.date,
                                time_date.hour,
                                time_date.min,
                                time_date.sec);
            
            //set another Alarm
            //get time and add step time
            alarm_time = RTC_TimeCountGet();
            //set an Alarm every hours
            alarm_time += SET_HOURS_EVERY_LOGING;
            //set Alarm
            RTC_TimeCountSet(alarm_time);



            //write on SD card
            CSVFile_WriteData(timeStamp, temprature, humidity);

            //send data to google sheet with http protocol
            GoogleSheet_SendData(timeStamp, temprature, humidity);

            //send data to google sheet with http protocol
            Adafruit_SendData(timeStamp, temprature, humidity);
        }

    }

	return 0;
}