import dht_handler
import sdCard_handler
import http_handler
import mqtt_handler
import rtc_handler





#RTC
#send data every 2 hours = 2*60*60 = 7200




def main():

    #initializing
    #initialize system config
    #system clock
    
    #DHT11 Pin Configure
    dht_handler.DHT11_Init()
    #mount SD card in SPI Bus
    sdCard_handler.CSVFile_MountCreate()
    #init esp8266 module and wifi connection in http protocol
    http_handler.GoogleSheet_InitializeWiFi()

    #init esp8266 module and wifi connection and set adafruit broker in mqtt protocol
    mqtt_handler.Adafruit_InitializeWiFi()
    

    #RTC data
    #set calender and time of now
    #DateTime Tuple : (year, month, day, hour, minute, second)
    time_date = (2026, 8, 17, 13, 0, 0)
    #init RTC
    rtc_handler.RTC_Init(time_date)
    #RTC Alarm 0
    #every 2 hours 
    alarm_time = (time_date[0], time_date[1], time_date[2], time_date[3] + 2, time_date[4], time_date[5])
    #set Alarm
    rtc_handler.RTC_AlarmCountSet(alarm_time)

   

    while(1):
    
        #logging data every 2 hours
        #check RTC 2 hours Alarm
        if rtc_handler.RTC_AlarmCountIsMatch():
                
            #clear alarm flag -> countint to next two hours
            rtc_handler.RTC_AlarmClearFlag()

            dht_handler.DHT11_begin()
            temprature = dht_handler.DHT11_getTemperature()
            humidity = dht_handler.DHT11_getHumidity()


            #RTC -> get RTC time count
            #get date and time
            time_date = rtc_handler.RTC_DateTimeGet()
            
            #set another Alarm
            #RTC Alarm 0
            #every 2 hours 
            alarm_time = (time_date[0], time_date[1], time_date[2], time_date[3] + 2, time_date[4], time_date[5])
            #set Alarm
            rtc_handler.RTC_AlarmCountSet(alarm_time)
            
            #2026-07-18T19:30:00Z
            timeStamp = f"{time_date[0]:04d}-{time_date[1]:04d}-{time_date[2]:04d}T{time_date[3]:02d}:{time_date[4]:02d}:{time_date[5]:02d}Z"

            #write on SD card
            sdCard_handler.CSVFile_WriteData(timeStamp, temprature, humidity)

            #send data to google sheet with http protocol
            http_handler.GoogleSheet_SendData(timeStamp, temprature, humidity)

            #send data to google sheet with http protocol
            mqtt_handler.Adafruit_SendData(timeStamp, temprature, humidity)
