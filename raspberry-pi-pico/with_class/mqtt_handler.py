from esp8266_handler import esp8266
from esp8266_handler import ESP_Status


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



class Adafruit(esp8266):

    def __init__(self, uart_id=0, uart_tx=0, uart_rx=1, uart_baudrate=115200,
                 wifi_ssid=WIFI_SSID, wifi_password=WIFI_PASSWORD, mqtt_broker=MQTT_BROKER, mqtt_port=MQTT_PORT, 
                 adafruit_username=MQTT_Adafruit_UserName,adafruit_key=MQTT_Adafruit_Key, adafruit_clientid=MQTT_Adafruit_ClientID,
                 topic_temprature=MQTT_TOPIC_Temprature, topic_humidity=MQTT_TOPIC_Humidity, topic_timestamp=MQTT_TOPIC_TimeStamp):

        super().__init__(uart_id, uart_tx, uart_rx, uart_baudrate)

        self.wifi_ssid = wifi_ssid
        self.wifi_password = wifi_password
        self.mqtt_broker = mqtt_broker
        self.mqtt_port = mqtt_port, 
        self.adafruit_username = adafruit_username
        self.adafruit_key = adafruit_key
        self.adafruit_clientid = adafruit_clientid,
        self.topic_temprature = topic_temprature
        self.topic_humidity = topic_humidity
        self.topic_timestamp = topic_timestamp

        self.status_wifi = self.ESP8266_WiFiConnection(wifi_ssid, wifi_password)

        self.status_module = self.ESP8266_Check()

        #broker set
        self.status_broker = self.ESP8266_MQTT_ConnectToBroker(mqtt_broker, mqtt_port)

        self.status_adafruit = self.ESP8266_MQTT_ConfigureUser(adafruit_clientid, adafruit_username, adafruit_key)


    #send data to adafruit broker
    def Adafruit_SendData(self, timeStamp, temprature, humidity):

        rx_state = self.ESP8266_MQTT_PublishString(self.topic_timestamp, timeStamp)

        if rx_state != ESP_Status.get("ESP_OK"):
            return rx_state


        rx_state = self.ESP8266_MQTT_Publish(self.topic_temprature, temprature)

        if rx_state != ESP_Status.get("ESP_OK"):
            return rx_state



        rx_state = self.ESP8266_MQTT_Publish(self.topic_humidity, humidity)

        if rx_state != ESP_Status.get("ESP_OK"):
            return rx_state
