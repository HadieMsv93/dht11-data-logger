/*
 * http_logger.c
 *
 *  Created on: Jul 16, 2026
 *      Author: hadie
 */

#include <stdio.h>

#include "http_googleSheet.h"





//declear WIFI, HTTP configurations

//wifi configurations
static const char * WIFI_SSID				= "RIMUS_TED";
static const char * WIFI_PASSWORD			= "ZZZ09377976176ZZZ";

//HTTP Connections and google sheet configurations
static const char * HTTP_GoogleSheet_SCRIPT	=
		"https://script.google.com/macros/s/AKfycbwwXYU59gNC9HOZUUz4SDvXKVFOPjFPYQTAeiIzW2h57pWuKejUT4xRLnl5tU3zOjTgPw/exec";



//do not be accessed WIFI parameters and google sheet secured link in main file
ESP_Status GoogleSheet_InitializeWiFi(void)
{
	ESP_Status rx_state;

	rx_state = ESP8266_Init();
	if(rx_state != ESP_OK)
	{
		return rx_state;
	}

	ESP8266_WiFiConnection(WIFI_SSID, WIFI_PASSWORD);
	if(rx_state != ESP_OK)
	{
		return rx_state;
	}

	return ESP_OK;
}


//send data to google sheet
ESP_Status GoogleSheet_SendData(char * timeStamp, float temprature, float humidity)
{
	char cmd[256];
	ESP_Status state_response;


	//google sheet use https -> just need to url + data
	sprintf(cmd, "AT+HTTPCLIENT=2,0,\"%s\"?time=%s&temp=%.1f&hum=%.1f\r\n", HTTP_GoogleSheet_SCRIPT, timeStamp, temprature, humidity);

	ESP8266_ATCommandSend(cmd);

	state_response = ESP_CheckResponse("ERROR", 5000);
	//if response match to ERROR
	if(state_response == ESP_OK)
	{
		return ESP_ERROR;
	}
	//timeout or ok
	return state_response;

}
