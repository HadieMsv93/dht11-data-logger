from machine import Pin, SPI
import dht
import os
import time
import sdcard


sensor = dht.DHT11(Pin(15))
spi = SPI(
            0,
            baudrate=1000000,
            polarity=0,
            phase=0,
            sck=Pin(18),
            mosi=Pin(19),
            miso=Pin(16)
)
cs=Pin(17, Pin.OUT)

sd = sdcard.SDCard(spi, cs)

os.mount(sd, "/sd")
LOGFILE = "/sd/data.csv"


try:
    f = open(LOGFILE, "r")
    f.close()
except:
    f = open(LOGFILE, "w")
    f.write("Timestamp,Temprature,Humidity/n")
    f.close()
    
print("SD card ready")

while True:
    try:
        sensor.measure()
        temprature = sensor.temprature()
        humidity = sensor.humidity()
        
        timestamp = time.time()
        
        line = "{},{},{}\n".format(
            timestamp,
            temprature,
            humidity
        )
        
        with open(LOGFILE, "a") as f:
            f.write(line)
            
        print(line.strip())
        
    except Exception as e:
        print("Error:", e)
        
    time.sleep(60)