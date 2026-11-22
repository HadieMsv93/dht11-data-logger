from machine import Pin
import dht


dht_PinNumber = 4


class dht11:

    #DHT11 Pin GP10 = 14
    #initialize DHT11 pin
    def __Init__(self):
        self.dht_module = dht.DHT11(machine.Pin(dht_PinNumber))

    #DHT11 BEGIN -> start to measurement
    def DHT11_begin(self):
        self.dht_module.measure()

    #get humidity
    def DHT11_getHumidity(self):
        self.dht_module.humidity()

    #temprature
    def DHT11_getTemperature(self):
        self.dht_module.temprature()


