/*
 * esp8266.h
 *
 *  Created on: Jul 15, 2026
 *      Author: hadie
 */

#ifndef WIFI_INC_ESP8266_H_
#define WIFI_INC_ESP8266_H_


#include <stdint.h>
#include "main.h"


//USE UART 1 RX DMA -> DMA1 CHANNEL
//get an interrupt of UART idle line to know receiveing data is finished





typedef enum
{
	ESP_OK = 0,
	ESP_ERROR = 1,
	/*HAL_TIMEOUT  = 0x03U*/
	ESP_TIMEOUT = 3

} ESP_Status;






//esp8266 send AT command
ESP_Status ESP8266_ATCommandSend(char *cmd);

//check prefered response with received response
ESP_Status ESP_CheckResponse(char *response, uint32_t timeout);


//ATE ESP8266 Test module
ESP_Status ESP8266_TestModule(void);


//Initialize UART to ESP8266 module
ESP_Status ESP8266_Init(UART_HandleTypeDef *huart);

//get wifi infor mation : SSID, Password
ESP_Status ESP8266_WiFiConnection(const char *ssid, const char *pass);


/********************************* TCP *******************************/
//open TCP socket for TCP/IP connection
ESP_Status ESP8266_TCPOpenConnection(char *host_name, int port);

//close tcp socket connection
ESP_Status ESP8266_TCPCloseConnection(void);

//send data
ESP_Status ESP8266_TCPWrite(char *data);



/******************************** HTTP ********************************/
//declear HTTP url
//domain name, port, ? , parameter as to send data
//HTTP GET METHOD
//method + url
ESP_Status ESP8266_HTTPMethod_GET(char *host_name, char *url, char *path, char* data);




/******************************* MQTT ***************************************/
//broker and dashboard : Adafruit IO
//MQTT Client configuration : client's information in a broker : ID, username, password
//port : 1883, ip : host_domainName : io.adafruit.com
ESP_Status ESP8266_MQTT_ConfigureUser(const char* client_id, const char* userName, const char* password);


//connect to a MQTT broker: AT+MQTTCONN=0, broker IP, port
ESP_Status ESP8266_MQTT_ConnectToBroker(const char* broker_ip, const int port);


//mqtt publish : AT+MQTTPUB=0, MQTT topic, data payload
ESP_Status ESP8266_MQTT_Publish(const char* topic, float payload);


ESP_Status ESP8266_MQTT_PublishString(const char* topic, char * payload);



#endif /* WIFI_INC_ESP8266_H_ */
