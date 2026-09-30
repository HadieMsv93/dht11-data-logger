/*
 * esp8266.c
 *
 *  Created on: Jul 15, 2026
 *      Author: hadie
 */


#include "esp8266.h"

#include "main.h"
#include <string.h>
#include <stdio.h>


//5 SEC
#define ESP_TIMEOUT_DURATION		5000

//Rx buffer size
#define ESP_RX_FULL_LENGTH			512


extern UART_HandleTypeDef huart1;
extern DMA_HandleTypeDef hdma_usart1_rx;


//DMA UART parameters
static char * rx_buffer[ESP_RX_FULL_LENGTH];
static char * rx_main_buffer[ESP_RX_FULL_LENGTH];
volatile uint16_t rx_data_length = 0;
volatile uint8_t rx_get_flag = 0;






static void Delay_ms(uint32_t dly)
{
	HAL_Delay(dly);
}





//USE UART 1 RX DMA -> DMA1 CHANNEL
//get an interrupt of UART idle line to know receiveing data is finished
void USART1_IRQHandler(void)
{
	//idle line flag
	if(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_IDLE) != RESET)
	{
		//Clear idle flag
		__HAL_UART_CLEAR_FEFLAG(&huart1);
		//safely read data from DMA -> Disable DMA
		HAL_UART_DMAStop(&huart1);

		//received data length
		//up counting data bytes register od DMA channel
		rx_data_length = ESP_RX_FULL_LENGTH - __HAL_DMA_GET_COUNTER(huart1.hdmarx);

		//copy data to main buffer with calculated data length
		memcpy(rx_main_buffer, rx_buffer, rx_data_length);
		rx_main_buffer[rx_data_length] = '\0';

		//set getting data flag
		rx_get_flag = 1;

		//Restart DMA for another order
		//clear rx_buffer
		memset(rx_buffer, 0, (sizeof(rx_buffer[0]) * ESP_RX_FULL_LENGTH));
	}

	//call UART Handle function
	HAL_UART_IRQHandler(&huart1);
}



//esp8266 send AT command
ESP_Status ESP8266_ATCommandSend(char *cmd)
{
	ESP_Status result;

	result = HAL_UART_Transmit(&huart1, (uint8_t *)cmd, strlen(cmd), HAL_MAX_DELAY);
	//enable USART DMA RX to get reponse
	result = HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buffer, ESP_RX_FULL_LENGTH);

	return result;
}

//check prefered response with received response
ESP_Status ESP_CheckResponse(char *response, uint32_t timeout)
{
	uint32_t time_start = HAL_GetTick();

	while(!rx_get_flag)
	{
		//check timeout
		if((HAL_GetTick() - time_start) > timeout)
		{
			return ESP_TIMEOUT;
		}
	}

	//clear line free flag in UART1 DMA
	rx_get_flag = 0;

	//ESP8266 response
	if(strstr((char *)rx_main_buffer, response))
	{
		memset(rx_main_buffer, 0, (sizeof(rx_main_buffer[0]) * ESP_RX_FULL_LENGTH));
		return ESP_OK;
	}

	memset(rx_main_buffer, 0, (sizeof(rx_main_buffer[0]) * ESP_RX_FULL_LENGTH));
	return ESP_ERROR;
}


//ATE ESP8266 Test module
ESP_Status ESP8266_TestModule(void)
{
	ESP8266_ATCommandSend("AT\r\n");

	return ESP_CheckResponse("OK", 1000);
}



//Initialize UART to ESP8266 module
ESP_Status ESP8266_Init(UART_HandleTypeDef *huart)
{
	//enable idle line interrupt in UART1
	__HAL_UART_ENABLE_IT(huart, UART_IT_IDLE);

	//start DMA receiption
	HAL_UART_Receive_DMA(&huart1, (uint8_t *)rx_buffer, ESP_RX_FULL_LENGTH);

	//check module
	ESP8266_TestModule();
	//reset module
	ESP8266_ATCommandSend("AT+RST\r\n");
	ESP_CheckResponse("ready", 1000);
	Delay_ms(1000);
	//set station mode
	ESP8266_ATCommandSend("AT+CHMODE=1\r\n");
	return ESP_CheckResponse("OK", 1000);
}

//get wifi infor mation : SSID, Password
ESP_Status ESP8266_WiFiConnection(const char *ssid, const char *pass)
{
	char cmd[128];

	sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, pass);

	ESP8266_ATCommandSend(cmd);

	return ESP_CheckResponse("WIFI CONNECTED", 20000);
}


/********************************* TCP *******************************/
//open TCP socket for TCP/IP connection
ESP_Status ESP8266_TCPOpenConnection(char *host_name, int port)
{
	char cmd[128];

	sprintf(cmd, "CIPSTART=\"TCP\",\"%s\",%d\r\n", host_name, port);

	ESP8266_ATCommandSend(cmd);
	return ESP_CheckResponse("CONNECT", 10000);
}

//close tcp socket connection
ESP_Status ESP8266_TCPCloseConnection(void)
{
	ESP8266_ATCommandSend("AT+CIPCLOSE\r\n");
	return ESP_CheckResponse("OK", 3000);
}


ESP_Status ESP8266_TCPWrite(char *data)
{
	char cmd[32];

	sprintf(cmd, "AT+CIPSEND=%d\r\n", strlen(data));

	ESP8266_ATCommandSend(cmd);

	return ESP_CheckResponse("SEND OK", 5000);
}



/******************************** HTTP ********************************/
//declear HTTP url
//domain name, port, ? , parameter as to send data
//HTTP GET METHOD
//method + url
ESP_Status ESP8266_HTTPMethod_GET(char *host_name, char *url, char *path, char *data)
{
	char request[512];
	ESP_Status state_response;

	//2: GET method, 0 : content type : url, 1 : TCP
	sprintf(request, "AT+HTTPCLIENT=2,0,\"%s\",\"%s\",\"%s\", 1,\"%s\"\r\n",
						url, host_name, path, data);

	ESP8266_ATCommandSend(request);


	state_response = ESP_CheckResponse("ERROR", 5000);
	//if response match to ERROR
	if(state_response == ESP_OK)
	{
		return ESP_ERROR;
	}
	//timeout or ok
	return state_response;
}




/******************************* MQTT ***************************************/
//broker and dashboard : Adafruit IO
//MQTT Client configuration : client's information in a broker : ID, username, password
//port : 1883, ip : host_domainName : io.adafruit.com
ESP_Status ESP8266_MQTT_ConfigureUser(const char* client_id, const char* userName, const char* password)
{
	char cmd[256];

	//LINK ID : 0, scheme : tcp : 1, client_id, userName, password, AUTHENTICATION : NOT USED : ""
	sprintf(cmd, "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"\r\n", client_id, userName, password);

	ESP8266_ATCommandSend(cmd);
	return ESP_CheckResponse("OK", 2000);
}


//connect to a MQTT broker: AT+MQTTCONN=0, broker IP, port
ESP_Status ESP8266_MQTT_ConnectToBroker(const char* broker_ip, const int port)
{
	char cmd[128];
	//Link ID, port, reconnect
	sprintf(cmd, "AT+MQTTCONN=0,1,\"%s\",%d,1\r\n", broker_ip, port);

	ESP8266_ATCommandSend(cmd);
	return ESP_CheckResponse("OK", 5000);
}


//mqtt publish : AT+MQTTPUB=0, MQTT topic, data payload
ESP_Status ESP8266_MQTT_Publish(const char* topic, float payload)
{
	char cmd[256];
	//ID, topic, payload data, QOS, Retain
	sprintf(cmd, "AT+MQTTPUB=0,\"%s\",\"%.1f\",0,0\r\n", topic, payload);

	ESP8266_ATCommandSend(cmd);
	return ESP_CheckResponse("OK", 3000);
}

//mqtt publish : AT+MQTTPUB=0, MQTT topic, string data payload
ESP_Status ESP8266_MQTT_PublishString(const char* topic, char * payload)
{
	char cmd[256];
	//ID, topic, payload data, QOS, Retain
	sprintf(cmd, "AT+MQTTPUB=0,\"%s\",\"%s\",0,0\r\n", topic, payload);

	ESP8266_ATCommandSend(cmd);
	return ESP_CheckResponse("OK", 3000);
}

