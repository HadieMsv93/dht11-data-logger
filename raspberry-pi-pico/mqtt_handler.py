import esp8266_handler


#declear WIFI, HTTP, MQTT configurations

#wifi configurations
WIFI_SSID				= "YOUR_SSID"
WIFI_PASSWORD			= "YOUR_PASSWORD"


#MQTT BROKER Configurations
#adafruit feed = mqtt topic
MQTT_BROKER				= "io.adafruit.com"
MQTT_PORT				= 1883
MQTT_Adafruit_UserName	= "YOUR_USER"
MQTT_Adafruit_Key		= "YOUR_KEY"
MQTT_Adafruit_ClientID	= "ESP_DHT"
MQTT_TOPIC_Temprature	= "YOUR_LINK/temprature"
MQTT_TOPIC_Humidity		= "YOUR_LINK/humidity"
MQTT_TOPIC_TimeStamp	= "YOUR_LINK/timestamp"






#do not be accessed WIFI parameters and google sheet secured link in main file
def Adafruit_InitializeWiFi():
	#wifi set
	rx_state = esp8266_handler.ESP8266_Init()

	if rx_state != esp8266_handler.ESP_Status.get("ESP_OK"):
		#if response match to ERROR
		if rx_state == esp8266_handler.ESP_Status.get("ESP_ERROR"):
			return esp8266_handler.ESP_Status.get("ESP_ERROR")
		#timeout
		if rx_state == esp8266_handler.ESP_Status.get("ESP_TIMEOUT"):
			return esp8266_handler.ESP_Status.get("ESP_TIMEOUT")


	rx_state = esp8266_handler.ESP8266_WiFiConnection(WIFI_SSID, WIFI_PASSWORD)

	if rx_state != esp8266_handler.ESP_Status.get("ESP_OK"):
		#if response match to ERROR
		if rx_state == esp8266_handler.ESP_Status.get("ESP_ERROR"):
			return esp8266_handler.ESP_Status.get("ESP_ERROR")
		#timeout
		if rx_state == esp8266_handler.ESP_Status.get("ESP_TIMEOUT"):
			return esp8266_handler.ESP_Status.get("ESP_TIMEOUT")

	#broker set
	rx_state = esp8266_handler.ESP8266_MQTT_ConnectToBroker(MQTT_BROKER, MQTT_PORT)

	if rx_state != esp8266_handler.ESP_Status.get("ESP_OK"):
		#if response match to ERROR
		if rx_state == esp8266_handler.ESP_Status.get("ESP_ERROR"):
			return esp8266_handler.ESP_Status.get("ESP_ERROR")
		#timeout
		if rx_state == esp8266_handler.ESP_Status.get("ESP_TIMEOUT"):
			return esp8266_handler.ESP_Status.get("ESP_TIMEOUT")


	rx_state = esp8266_handler.ESP8266_MQTT_ConfigureUser(MQTT_Adafruit_ClientID, MQTT_Adafruit_UserName, MQTT_Adafruit_Key)

	if rx_state != esp8266_handler.ESP_Status.get("ESP_OK"):
		#if response match to ERROR
		if rx_state == esp8266_handler.ESP_Status.get("ESP_ERROR"):
			return esp8266_handler.ESP_Status.get("ESP_ERROR")
		#timeout
		if rx_state == esp8266_handler.ESP_Status.get("ESP_TIMEOUT"):
			return esp8266_handler.ESP_Status.get("ESP_TIMEOUT")

	return esp8266_handler.ESP_Status.get("ESP_OK")




#send data to adafruit broker
def Adafruit_SendData(timeStamp, temprature, humidity):

	rx_state = esp8266_handler.ESP8266_MQTT_PublishString(MQTT_TOPIC_TimeStamp, timeStamp);

	if rx_state != esp8266_handler.ESP_Status.get("ESP_OK"):
		#if response match to ERROR
		if rx_state == esp8266_handler.ESP_Status.get("ESP_ERROR"):
			return esp8266_handler.ESP_Status.get("ESP_ERROR")
		#timeout
		if rx_state == esp8266_handler.ESP_Status.get("ESP_TIMEOUT"):
			return esp8266_handler.ESP_Status.get("ESP_TIMEOUT")

	rx_state = esp8266_handler.ESP8266_MQTT_Publish(MQTT_TOPIC_Temprature, temprature)

	if rx_state != esp8266_handler.ESP_Status.get("ESP_OK"):
		#if response match to ERROR
		if rx_state == esp8266_handler.ESP_Status.get("ESP_ERROR"):
			return esp8266_handler.ESP_Status.get("ESP_ERROR")
		#timeout
		if rx_state == esp8266_handler.ESP_Status.get("ESP_TIMEOUT"):
			return esp8266_handler.ESP_Status.get("ESP_TIMEOUT")


	rx_state = esp8266_handler.ESP8266_MQTT_Publish(MQTT_TOPIC_Humidity, humidity)

	if rx_state != esp8266_handler.ESP_Status.get("ESP_OK"):
		#if response match to ERROR
		if rx_state == esp8266_handler.ESP_Status.get("ESP_ERROR"):
			return esp8266_handler.ESP_Status.get("ESP_ERROR")
		#timeout
		if rx_state == esp8266_handler.ESP_Status.get("ESP_TIMEOUT"):
			return esp8266_handler.ESP_Status.get("ESP_TIMEOUT")


	return esp8266_handler.ESP_Status.get("ESP_OK")