import esp8266_handler


#declear WIFI, HTTP, MQTT configurations

#wifi configurations
WIFI_SSID				= "RIMUS_TED"
WIFI_PASSWORD			= "ZZZ09377976176ZZZ"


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



class adafruit:

    def __init__(self):

        self.esp = esp8266_handler.esp8266()

        self.status_wifi = self.esp.ESP8266_WiFiConnection(WIFI_SSID, WIFI_PASSWORD)

        self.status_module = self.esp.ESP8266_Check()

        #broker set
        self.status_broker = self.esp.ESP8266_MQTT_ConnectToBroker(MQTT_BROKER, MQTT_PORT)

        self.status_adafruit = self.esp.ESP8266_MQTT_ConfigureUser(MQTT_Adafruit_ClientID, MQTT_Adafruit_UserName, MQTT_Adafruit_Key)


    #send data to adafruit broker
    def Adafruit_SendData(self, timeStamp, temprature, humidity):

        rx_state = self.esp.ESP8266_MQTT_PublishString(MQTT_TOPIC_TimeStamp, timeStamp);

        if rx_state != esp8266_handler.ESP_Status.get("ESP_OK"):
            return rx_state


        rx_state = self.esp.ESP8266_MQTT_Publish(MQTT_TOPIC_Temprature, temprature)

        if rx_state != esp8266_handler.ESP_Status.get("ESP_OK"):
            return rx_state



        rx_state = self.esp.ESP8266_MQTT_Publish(MQTT_TOPIC_Humidity, humidity)

        if rx_state != esp8266_handler.ESP_Status.get("ESP_OK"):
            return rx_state
