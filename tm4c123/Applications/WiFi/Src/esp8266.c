/*
 * esp8266.c
 *
 *  Created on: Jul 15, 2026
 *      Author: hadie
 */

#include <string.h>
#include <stdio.h>

#include "esp8266.h"
#include "main.h"
#include "clock_config.h"

#include "driverlib/uart.h"
#include "inc/hw_uart.h"
#include "driverlib/sysctl.h"
#include "driverlib/udma.h"
#include "driverlib/gpio.h"
#include "driverlib/interrupt.h"
#include "inc/hw_ints.h"




//5 SEC
#define ESP_TIMEOUT_DURATION		5000

//Rx buffer size
#define ESP_RX_FULL_LENGTH			512




//DMA UART parameters
static char * rx_buffer[ESP_RX_FULL_LENGTH];
static char * rx_main_buffer[ESP_RX_FULL_LENGTH];
volatile uint16_t rx_data_length = 0;
volatile uint8_t rx_get_flag = 0;





/***************************** UART 0 INIT *************************************/

//USE UART 0 RX DMA -> DMA1 CHANNEL
//get an interrupt of UART RX Timeoutto know receiveing data is finished - 32 bits time waiting
//when define it instartup.c file, save 1 KBytes of RAM and increase speed of run
void USART0_IRQHandler(void)
{
	//what kind of UART Interrupt is happen
	uint32_t status;
	status = UARTIntStatus(UART0_BASE, true);

	//clear Interrupt the flag
	UARTIntClear(UART0_BASE, status);

	//RX Timeout flag
	if(status & UART_INT_RT)
	{
		//safely read data from UART DMA -> Disable DMA Channel
		//disable DMA UART RX channel -> this is enable in ESP8266 command function
		uDMAChannelDisable(UDMA_CH8_UART0RX);
		UARTDMADisable(UART0_BASE, UART_DMA_RX);

		//received data length
		//up counting data bytes register of DMA channel
		//how many bytes remaining from memory array
		uint32_t bytes_left = uDMAChannelSizeGet(UDMA_CH8_UART0RX);
		//calculate how many bytes is received
		rx_data_length = ESP_RX_FULL_LENGTH - bytes_left;

		//if any buytes is received :
		if(rx_data_length > 0)
		{
			//copy data to main buffer with calculated data length
			memcpy(rx_main_buffer, rx_buffer, rx_data_length);
			rx_main_buffer[rx_data_length] = '\0';

			//set getting data flag
			rx_get_flag = 1;

			//Restart DMA for another order
			//clear rx_buffer
			memset(rx_buffer, 0, (sizeof(rx_buffer[0]) * ESP_RX_FULL_LENGTH));

			//one shot used
		}

	}

}


//Init UART 0
static void UART0_Init(void)
{
	//init system clock of gpio A, uart, dma
	SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
	SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);

	//wait for peripheral clock is ready
	while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA));
	while(!SysCtlPeripheralReady(SYSCTL_PERIPH_UART0));

	//set GPIOA1, GPIOA0 as ALTERNATIVE FUNCTION : USART_TX and USART_RX
	GPIOPinConfigure(GPIO_PA0_U0RX);
	GPIOPinConfigure(GPIO_PA1_U0TX);
	GPIOPinTypeUART(GPIO_PORTA_BASE, (GPIO_PIN_0 | GPIO_PIN_1));

	//USART0 configuration
	//115200 baudrate, 1 bit stop, no parity, 8 bit data length 
	UARTConfigSetExpClk(UART0_BASE,
						SysCtlClockGet(),
						115200,
						UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);
	//clear usart 0 interrupt
	UARTIntClear(UART0_BASE, UART_INT_DMATX | UART_INT_DMARX | UART_INT_TX | UART_INT_RX);


	//Initialize DMA
	//enable DMA clock
	SysCtlPeripheralEnable(SYSCTL_PERIPH_UDMA);
	//wait for dma clock is ready
	while(!SysCtlPeripheralReady(SYSCTL_PERIPH_UDMA));
	//Enable DMA module
	uDMAEnable();
	//DMA configuration -> set 1024 aligned bytes as control structures table for DMA source and destination settings
	//#pragma DATA_ALIGN(ucControlTable, 1024)
	uint8_t ucControlTable[1024] __attribute__((aligned(1024)));
	//set address of DMA structure table pointer
	uDMAControlBaseSet(ucControlTable);
	//set DMA transfer mode to basic : single shot, not continous mode
	uDMAChannelAttributeDisable(UDMA_CH8_UART0RX, UDMA_ATTR_ALTSELECT);
	uDMAChannelAttributeEnable(UDMA_CH8_UART0RX, UDMA_ATTR_HIGH_PRIORITY);
	//set data length, data size, increment source address and destination increment, use just a single buffer
	//arbitration : DMA bus controlling : set bytes to check other devices that use DMA bus
	uDMAChannelControlSet(	UDMA_CH8_UART0RX | UDMA_PRI_SELECT, 
							UDMA_SIZE_8 | UDMA_SRC_INC_NONE | UDMA_DST_INC_8 | UDMA_ARB_4);
	
  	//set these functions when want to start transfering data
	//set transfer parameters : DMA mode, source address, destination address, total beffer capacity
	
	//enable DMA USART RX channel

	//enable UART RX DMA
	UARTDMAEnable(UART0_BASE, UART_DMA_RX);
	//do not use FIFO
	//configure TX FIFO to 3 bytes for sending a command that has at least 3 letters : AT\r\n
	//configure RX FIFO to 2 bytes for receiving a response that has at least 2 letters : OK
	UARTFIFODisable(UART0_BASE);

	//interrupt service routine
	//when define it instartup.c file, save 1 KBytes of RAM and increase speed of run
	//UARTIntRegister(UART0_BASE, USART0_IRQHandler);
	//Enable receive timeout interrupt - wait for 32 bits
	UARTIntEnable(UART0_BASE, UART_INT_RT);
	//enable genera interrupt
	IntEnable(INT_UART0_TM4C123);
	//enable processor responding to interrupt
	IntMasterEnable();

	//enable UART0
	UARTEnable(UART0_BASE);
}


//UART0 TX Polling
static ESP_Status UART0_SendString(char *sdata, uint8_t size, uint16_t timeout_ms)
{
	uint8_t i;
	uint32_t time_ms = SysTick_GetTick();

	for(i = 0; i < size; i++)
	{
		//check timeout
		if(SysTick_GetTick() - time_ms > timeout_ms)
		{
			return ESP_TIMEOUT;
		}

		//check UART Data Register is empty
		while(!UARTSpaceAvail(UART0_BASE));
		//send data to UART DATA Register
		UARTCharPutNonBlocking(UART0_BASE, sdata[i]);
	}

	return ESP_OK;
}

/**************************************** ESP8266 AT COMMAND MODE *****************************/
//esp8266 send AT command
ESP_Status ESP8266_ATCommandSend(char *cmd)
{
	ESP_Status result; 

	//enable USART DMA RX to get reponse
	//re configure UART RX DMA channel
	uDMAChannelDisable(UDMA_CH8_UART0RX);
	//set transfer parameters : DMA mode, source address, destination address, total beffer capacity
	uDMAChannelTransferSet(	UDMA_CH8_UART0RX | UDMA_PRI_SELECT, 
							UDMA_MODE_BASIC,
							(void *)(UART0_BASE + UART_O_DR),
							rx_buffer,
							ESP_RX_FULL_LENGTH);

	//enable DMA USART RX channel
	uDMAChannelEnable(UDMA_CH8_UART0RX);
	//enable UART RX DMA
	UARTDMAEnable(UART0_BASE, UART_DMA_RX);


	//send AT command to ESP8266 module
	result = UART0_SendString(cmd, strlen(cmd), 200);


	return result;
}

//check prefered response with received response
ESP_Status ESP_CheckResponse(char *response, uint32_t timeout)
{
	uint32_t time_start = SysTick_GetTick();

	while(!rx_get_flag)
	{
		//check timeout
		if((SysTick_GetTick() - time_start) > timeout)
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
	//enable Rx timeout interrupt in UART0
	//start UART RX DMA receiption
	UART0_Init();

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

