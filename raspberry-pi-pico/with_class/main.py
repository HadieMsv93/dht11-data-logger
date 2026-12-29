from dht_handler import dht11
from sdCard_handler import sd_spi
from http_handler import GoogleSheet
from mqtt_handler import Adafruit
from rtc_handler import real_time


#DHT 11 PIN
dht_PinNumber = 4

#SD CARD MOUNT PATH
SD_MOUNT_DIR = "/sd"
SD_FILE_PATH = "/sd/datalog.csv"

#wifi configurations
WIFI_SSID				= "RIMUS_TED"
WIFI_PASSWORD			= "ZZZ09377976176ZZZ"

#HTTP Connections and google sheet configurations
HTTP_GoogleSheet_SCRIPT	= "https://script.google.com/macros/s/AKfycbwwXYU59gNC9HOZUUz4SDvXKVFOPjFPYQTAeiIzW2h57pWuKejUT4xRLnl5tU3zOjTgPw/exec"

#MQTT BROKER Configurations
#adafruit feed = mqtt topic
MQTT_BROKER				= "io.adafruit.com"
MQTT_PORT				= 1883
MQTT_Adafruit_UserName	= "Hadie_F"
MQTT_Adafruit_Key		= "aio_iMnT047is73JCQ6FyzKpIPUWP9xw"
MQTT_Adafruit_ClientID	= "ESP_DHT"
MQTT_TOPIC_Temprature	= "https://io.adafruit.com/Hadie_F/feeds/temprature"
MQTT_TOPIC_Humidity		= "https://io.adafruit.com/Hadie_F/feeds/humidity"
MQTT_TOPIC_TimeStamp	= "https://io.adafruit.com/Hadie_F/feeds/timestamp"


#RTC
#send data every 2 hours = 2*60*60 = 7200


#initializing
#initialize system config
#system clock

#DHT11 Pin Configure
dht = dht11(dht_PinNumber)

#mount SD card in SPI Bus
sd = sd_spi(spi_id=0,
            spi_miso=16,
            spi_mosi=19,
            spi_sck=18,
            spi_cs=17,
            spi_baudrate=100000, 
            sd_directory=SD_MOUNT_DIR, 
            sd_file=SD_FILE_PATH)

#init esp8266 module and wifi connection in http protocol
googlesheet = GoogleSheet(uart_id = 0, 
                          uart_tx = 0, 
                          uart_rx = 1, 
                          uart_baudrate = 115200,
                          wifi_ssid = WIFI_SSID, 
                          wifi_password = WIFI_PASSWORD, 
                          googlesheet = HTTP_GoogleSheet_SCRIPT)

#init esp8266 module and wifi connection and set adafruit broker in mqtt protocol
adafruit = Adafruit(uart_id = 0, 
                    uart_tx = 0, 
                    uart_rx = 1, 
                    uart_baudrate = 115200,
                    wifi_ssid = WIFI_SSID, 
                    wifi_password = WIFI_PASSWORD,
                    mqtt_broker = MQTT_BROKER, 
                    mqtt_port = MQTT_PORT, 
                    adafruit_username = MQTT_Adafruit_UserName,
                    adafruit_key = MQTT_Adafruit_Key, 
                    adafruit_clientid = MQTT_Adafruit_ClientID,
                    topic_temprature = MQTT_TOPIC_Temprature, 
                    topic_humidity = MQTT_TOPIC_Humidity, 
                    topic_timestamp = MQTT_TOPIC_TimeStamp)


#RTC data
#set calender and time of now
#DateTime Tuple : (year, month, day, hour, minute, second)
time_date = (2026, 8, 17, 13, 0, 0)
#init RTC
rtc = real_time(time_date)
#RTC Alarm 0
#every 2 hours 
alarm_time = (time_date[0], time_date[1], time_date[2], time_date[3] + 2, time_date[4], time_date[5])
#set Alarm
rtc.RTC_AlarmCountSet(alarm_time)

   
while True:

    #logging data every 2 hours
    #check RTC 2 hours Alarm
    if rtc.RTC_AlarmCountIsMatch():
            
        #clear alarm flag -> countint to next two hours
        rtc.RTC_AlarmClearFlag()

        dht.DHT11_begin()
        temprature = dht.DHT11_getTemperature()
        humidity = dht.DHT11_getHumidity()


        #RTC -> get RTC time count
        #get date and time
        time_date = rtc.RTC_DateTimeGet()
        
        #set another Alarm
        #RTC Alarm 0
        #every 2 hours 
        alarm_time = (time_date[0], time_date[1], time_date[2], time_date[3] + 2, time_date[4], time_date[5])
        #set Alarm
        rtc.RTC_AlarmCountSet(alarm_time)
        
        #2026-07-18T19:30:00Z
        timeStamp = f"{time_date[0]:04d}-{time_date[1]:04d}-{time_date[2]:04d}T{time_date[3]:02d}:{time_date[4]:02d}:{time_date[5]:02d}Z"

        #write on SD card
        sd.CSVFile_WriteData(timeStamp, temprature, humidity)

        #send data to google sheet with http protocol
        googlesheet.GoogleSheet_SendData(timeStamp, temprature, humidity)

        #send data to google sheet with http protocol
        adafruit.Adafruit_SendData(timeStamp, temprature, humidity)
