from machine import Pin
import dht


dht_PinNumber = 4

#DHT11 Pin GP10 = 14
#initialize DHT11 pin
def DHT11_Init():
    dht_module = dht.DHT11(machine.Pin(dht_PinNumber))



#DHT11 BEGIN -> start to measurement
def DHT11_begin():
    dht_module.measure()


#get humidity
def DHT11_getHumidity():
    dht_module.humidity()



#temprature
def DHT11_getTemperature():
    dht_module.temprature()

