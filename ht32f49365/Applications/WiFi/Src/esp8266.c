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



//DMA UART parameters
static char * rx_buffer[ESP_RX_FULL_LENGTH];
static char * rx_main_buffer[ESP_RX_FULL_LENGTH];
volatile uint16_t rx_data_length = 0;
volatile uint8_t rx_get_flag = 0;





static void Delay_ms(uint32_t dly)
{
	delay_ms(dly);
}





//USE UART 1 RX DMA -> DMA1 CHANNEL 5
//get an interrupt of UART idle line to know receiveing data is finished
void USART1_IRQHandler(void)
{
	//idle line flag
	if(usart_interrupt_flag_get(USART1, USART_IDLEF_FLAG) != RESET)
	{
		//Clear idle flag
		usart_flag_clear(USART1, USART_IDLEF_FLAG);
		//safely read data from DMA -> Disable DMA channel 5 : UART1_RX
		dma_channel_enable(DMA1_CHANNEL5, FALSE);
		//Disable UART1 DMA1 RX
		usart_dma_receiver_enable(USART1, FALSE);

		//received data length
		//up counting data bytes register od DMA channel
		rx_data_length = ESP_RX_FULL_LENGTH - dma_data_number_get(DMA1_CHANNEL5);

		//copy data to main buffer with calculated data length
		memcpy(rx_main_buffer, rx_buffer, rx_data_length);
		rx_main_buffer[rx_data_length] = '\0';

		//set getting data flag
		rx_get_flag = 1;

		//Restart DMA for another order
		//clear rx_buffer
		memset(rx_buffer, 0, (sizeof(rx_main_buffer[0]) * ESP_RX_FULL_LENGTH));
		//sure to deactive DMA USART1 RX
		dma_channel_enable(DMA1_CHANNEL5, FALSE);
	}

	//clear others USART1 interrupt flags to next ocuureance interrupt
	usart_flag_clear(USART1, USART_NERR_FLAG);
}



//esp8266 send AT command
ESP_Status ESP8266_ATCommandSend(char *cmd)
{
	uint8_t i;
	for(i = 0; i < strlen(cmd); i++)
	{
		//Wait until to buffer is empty
		while(usart_flag_get(USART1, USART_RDBF_FLAG) == RESET);
		usart_data_transmit(USART1, (uint8_t)cmd[i]);
	}
	//enable USART1 DMA1 to receive data
	//DMA1 channel 5 : UART1_RX
	dma_channel_enable(DMA1_CHANNEL5, TRUE);
}

//check prefered response with received response
ESP_Status ESP_CheckResponse(char *response, uint32_t timeout)
{
	uint32_t time_start = SystemTick_GetTick();

	while(!rx_get_flag)
	{
		//check timeout
		if((SystemTick_GetTick() - time_start) > timeout)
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
ESP_Status ESP8266_Init(void)
{
	//initialize USART1 GPIO A
	gpio_init_type gpio_InitStruct;
	//Enable GPIO A clock
	crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);
	//UART1_TX : PA9 
	gpio_InitStruct.gpio_pins = GPIO_PINS_9;
	gpio_InitStruct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_InitStruct.gpio_pull = GPIO_PULL_NONE;
	gpio_InitStruct.gpio_mode = GPIO_MODE_MUX;
	gpio_InitStruct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init(GPIOA, &gpio_InitStruct);
	//UART1_RX : PA10
	gpio_InitStruct.gpio_pins = GPIO_PINS_10;
	gpio_InitStruct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_InitStruct.gpio_pull = GPIO_PULL_NONE;
	gpio_InitStruct.gpio_mode = GPIO_MODE_INPUT;
	gpio_InitStruct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init(GPIOA, &gpio_InitStruct);


	//DMA 1 - USART1 RX : Channel 5
	//Enable DMA1 clock
	crm_periph_clock_enable(CRM_DMA1_PERIPH_CLOCK, TRUE);
	//struct configuration
	dma_init_type dma_InitStruct;
	//reset DMA1 CHANNEL 5 Parameters
	dma_reset(DMA1_CHANNEL5);
	dma_default_para_init(&dma_InitStruct);
	dma_InitStruct.peripheral_base_addr		= (uint32_t)USART1->dt;
	dma_InitStruct.memory_base_addr			= (uint32_t)&rx_buffer[0];
	dma_InitStruct.direction				= DMA_DIR_PERIPHERAL_TO_MEMORY;
	dma_InitStruct.buffer_size				= ESP_RX_FULL_LENGTH;
	dma_InitStruct.peripheral_inc_enable	= DMA_PERIPHERAL_INC_ENABLE;
	dma_InitStruct.memory_inc_enable 		= DMA_MEMORY_INC_ENABLE;
	dma_InitStruct.peripheral_data_width	= DMA_PERIPHERAL_DATA_WIDTH_BYTE;
	dma_InitStruct.memory_data_width 		= DMA_MEMORY_DATA_WIDTH_BYTE;
	dma_InitStruct.loop_mode_enable 		= FALSE;
	dma_InitStruct.priority 				= DMA_PRIORITY_MEDIUM;

	dma_init(DMA1_CHANNEL5, &dma_InitStruct);
	//DMA1 CHANNEL 5 don't need to a interrupt 
	//DMA1 CHANNEL 5 select map
	dma_flexible_config(DMA1, FLEX_CHANNEL5, DMA_FLEXIBLE_UART1_RX);
	//enable channel 5 of DMA1
	dma_channel_enable(DMA1_CHANNEL5, TRUE);

	
	//initialize UART1 - TX Polling mode, RX DMA Interrupt on IDLE BUS
	//Enable USART1 clock
	crm_periph_clock_enable(CRM_USART1_PERIPH_CLOCK, TRUE);

	//enable idle line interrupt in UART1
	//NVIC Set priority
	nvic_priority_group_config(NVIC_PRIORITY_GROUP_4);
	//NVIC Enable interrupt
	nvic_irq_enable(USART1_IRQn, 0, 0);

	//initialize USART1 
	usart_init(USART1, 115200, USART_DATA_8BITS, USART_STOP_1_BIT);
	//USART1 NON Parity
	usart_parity_selection_config(USART1, USART_PARITY_NONE);
	//start TX data
	usart_transmitter_enable(USART1, TRUE);
	//start RX data
	usart_receiver_enable(USART1, TRUE);
	//start DMA receiption
	usart_dma_receiver_enable(USART1, TRUE);
	//enable USART1 interrupt on idle line
	usart_interrupt_enable(USART1, USART_IDLE_INT, TRUE);
	//Start USART1
	usart_enable(USART1, TRUE);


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
ESP_Status ESP8266_HTTPMethod_GET(char *host_name, char *url, char *path, char* data)
{
	char request[512];
	ESP_Status state_response;

	//2: GET method, 0 : content type : url, 1 : TCP
	sprintf(request, "AT+HTTPCLIENT=2,0,\"%s\",\"%s\",\"%s\",1,\"%s\"\r\n",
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

