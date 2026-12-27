/*
 * mqtt_logger.c
 *
 *  Created on: Jul 16, 2026
 *      Author: hadie
 */



#include "mqtt_adafruit.h"




//declear WIFI, HTTP, MQTT configurations

//wifi configurations
static const char * WIFI_SSID				= "RIMUS_TED";
static const char * WIFI_PASSWORD			= "ZZZ09377976176ZZZ";


//MQTT BROKER Configurations
//adafruit feed = mqtt topic
static const char * MQTT_BROKER				= "io.adafruit.com";
static const int	MQTT_PORT				= 1883;
static const char * MQTT_Adafruit_UserName	= "Hadie_F";
static const char * MQTT_Adafruit_Key		= "aio_iMnT047is73JCQ6FyzKpIPUWP9xw";
static const char * MQTT_Adafruit_ClientID	= "ESP_DHT";
static const char * MQTT_TOPIC_Temprature	= "https://io.adafruit.com/Hadie_F/feeds/temprature";
static const char * MQTT_TOPIC_Humidity		= "https://io.adafruit.com/Hadie_F/feeds/humidity";
static const char * MQTT_TOPIC_TimeStamp	= "https://io.adafruit.com/Hadie_F/feeds/timestamp";






//do not be accessed WIFI parameters and google sheet secured link in main file
ESP_Status Adafruit_InitializeWiFi(void)
{
	ESP_Status rx_state;
	//wifi set
	rx_state = ESP8266_Init();
	if(rx_state != ESP_OK)
	{
		return rx_state;
	}

	rx_state = ESP8266_WiFiConnection(WIFI_SSID, WIFI_PASSWORD);
	if(rx_state != ESP_OK)
	{
		return rx_state;
	}

	//broker set
	rx_state = ESP8266_MQTT_ConnectToBroker(MQTT_BROKER, MQTT_PORT);
	if(rx_state != ESP_OK)
	{
		return rx_state;
	}

	rx_state = ESP8266_MQTT_ConfigureUser(MQTT_Adafruit_ClientID, MQTT_Adafruit_UserName, MQTT_Adafruit_Key);
	if(rx_state != ESP_OK)
	{
		return rx_state;
	}

	return ESP_OK;
}



//send data to adafruit broker
ESP_Status Adafruit_SendData(char * timeStamp, float temprature, float humidity)
{
	ESP_Status rx_state;

	rx_state = ESP8266_MQTT_PublishString(MQTT_TOPIC_TimeStamp, timeStamp);
	if(rx_state != ESP_OK)
	{
		return rx_state;
	}

	rx_state = ESP8266_MQTT_Publish(MQTT_TOPIC_Temprature, temprature);
	if(rx_state != ESP_OK)
	{
		return rx_state;
	}

	rx_state = ESP8266_MQTT_Publish(MQTT_TOPIC_Humidity, humidity);
	if(rx_state != ESP_OK)
	{
		return rx_state;
	}

	return ESP_OK;
}
