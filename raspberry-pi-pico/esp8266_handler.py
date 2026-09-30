from machine import UART
from rp2 import DMA
import time


#5 SEC
ESP_TIMEOUT_DURATION	= 5000

#Rx buffer size
ESP_RX_FULL_LENGTH      = 512

#USART0 Data Register
USART0_DR_ADDRS			= 0x40034000

#DMA UART parameters
rx_buffer 		= bytearray(ESP_RX_FULL_LENGTH)
rx_main_buffer	= bytearray(ESP_RX_FULL_LENGTH)
rx_data_length 	= 0
rx_get_flag 	= 0

#UART0
uart = UART(0)
#Set a DMA channel
dma = DMA()



ESP_Status = {
    			"ESP_OK": 0, 
                "ESP_ERROR": 1,
                "ESP_TIMEOUT": 3
            }


#***************************** UART 0 INIT *************************************

#USE UART 0 RX DMA -> DMA1 CHANNEL
#get an interrupt of UART RX IDLE LINE
def USART0_IRQHandler():

	#received data length
	#up counting data bytes register of DMA channel
	rx_data_length = ESP_RX_FULL_LENGTH - dma.count()

	#if any buytes is received :
	if rx_data_length > 0:
		#copy data to main buffer with calculated data length
		ctypes.memmove(rx_main_buffer, rx_buffer, rx_data_length)

		rx_main_buffer[rx_data_length] = '\0'

		#set getting data flag
		rx_get_flag = 1

		#Restart DMA for another order
		#clear rx_buffer
		rx_buffer[:] = [0] * len(rx_buffer)

		#one shot used




#Init UART 0
def UART0_Init():
	#USART0 configuration
	#115200 baudrate, 1 bit stop, no parity, 8 bit data length 
	uart.init(baudrate=115200,bits=8,parity=None,stop=1)

	#enable interrupt on RX UART IDLE
	uart.irq(handler=USART0_IRQHandler,trigger=uart.IRQ_RXIDLE,hard=True)

	#Initialize DMA
	#DMA data packet control
	ctrl = dma.pack_ctrl(
							enable=True,high_pri=False,size=0,
							inc_read=False,inc_write=True,
							treq_sel=DREQ_UART0_RX
						)
	dma.config(
				read=USART0_DR_ADDRS,
				write=rx_buffer,
				count=ESP_RX_FULL_LENGTH,
				ctrl=ctrl,
				trigger=True
			)




#UART0 TX Polling
def UART0_SendString(sdata, size, timeout_ms):
	time_start = time.ticks_ms()

	for i in range(size):
		#check timeout
		if(time.ticks_ms() - time_start) > timeout_ms:
			return ESP_Status.get("ESP_TIMEOUT")
		
		#send data to UART DATA Register
		uart.write(sdata[i])

		#check UART Data has been send
		uart.txdone() 

	return ESP_Status.get("ESP_OK")


#**************************************** ESP8266 AT COMMAND MODE *****************************/
#esp8266 send AT command
def ESP8266_ATCommandSend(cmd):
	#enable USART DMA RX to get reponse
	#re configure UART RX DMA channel
	ctrl = dma.pack_ctrl(
							enable=True,high_pri=False,size=0,
							inc_read=False,inc_write=True,
							treq_sel=DREQ_UART0_RX
						)
	dma.config(
				read=USART0_DR_ADDRS,
				write=rx_buffer,
				count=ESP_RX_FULL_LENGTH,
				ctrl=ctrl,
				trigger=True
			)


	#send AT command to ESP8266 module
	result = UART0_SendString(cmd, len(cmd), 200)

	return result



#check prefered response with received response
def ESP_CheckResponse(response, timeout):

	time_start = time.ticks_ms()

	while rx_get_flag == 0:
		#check timeout
		if (time.ticks_ms() - time_start) > timeout:
			return ESP_Status.get("ESP_TIMEOUT")

	#clear line free flag in UART1 DMA
	rx_get_flag = 0

	#ESP8266 response
	if rx_main_buffer.find(response) != (-1):
		rx_main_buffer[:] = [0] * len(rx_main_buffer)
		return ESP_Status.get("ESP_OK")
	
	rx_main_buffer[:] = [0] * len(rx_main_buffer)

	return ESP_Status.get("ESP_ERROR")



#ATE ESP8266 Test module
def ESP8266_TestModule():
	ESP8266_ATCommandSend("AT\r\n")
	return ESP_CheckResponse("OK", 1000)



#Initialize UART to ESP8266 module
def ESP8266_Init():
	#enable Rx timeout interrupt in UART0
	#start UART RX DMA receiption
	UART0_Init()

	#check module
	ESP8266_TestModule()
	#reset module
	ESP8266_ATCommandSend("AT+RST\r\n")
	ESP_CheckResponse("ready", 1000)
	time.sleep_ms(1000)
	#set station mode
	ESP8266_ATCommandSend("AT+CHMODE=1\r\n")
	return ESP_CheckResponse("OK", 1000)


#get wifi information : SSID, Password
def ESP8266_WiFiConnection(ssid, password):
	cmd = bytearray(128)

	cmd = f'AT+CWJAP="{ssid}","{password}"\r\n'

	ESP8266_ATCommandSend(cmd)

	return ESP_CheckResponse("WIFI CONNECTED", 20000)



#********************************* TCP *******************************/
#open TCP socket for TCP/IP connection
def ESP8266_TCPOpenConnection(host_name, port):
	cmd = bytearray(128)

	cmd = f'CIPSTART="TCP","{host_name}",{port}\r\n'

	ESP8266_ATCommandSend(cmd)
	return ESP_CheckResponse("CONNECT", 10000)


#close tcp socket connection
def ESP8266_TCPCloseConnection():
	ESP8266_ATCommandSend("AT+CIPCLOSE\r\n")
	return ESP_CheckResponse("OK", 3000)



def ESP8266_TCPWrite(data):
	cmd = bytearray(32)

	cmd = f"AT+CIPSEND=%d\r\n", len(data)

	ESP8266_ATCommandSend(cmd)

	return ESP_CheckResponse("SEND OK", 5000)




#******************************** HTTP ********************************/
#declear HTTP url
#domain name, port, ? , parameter as to send data
#HTTP GET METHOD
#method + url
def ESP8266_HTTPMethod_GET(host_name, url, path, data):
	request = bytearray(512)

	#2: GET method, 0 : content type : url, 1 : TCP
	request = f'AT+HTTPCLIENT=2,0,"{url}","{host_name}","{path}" 1,"{data}"\r\n'

	ESP8266_ATCommandSend(request)

	state_response = ESP_CheckResponse("ERROR", 5000)
	#if response match to ERROR
	if state_response == ESP_Status.get("ESP_OK"):
		return ESP_Status.get("ESP_ERROR")

	#timeout
	if state_response == ESP_Status.get("ESP_TIMEOUT"):
		return ESP_Status.get("ESP_TIMEOUT")

	return ESP_Status.get("ESP_OK")



#******************************* MQTT ***************************************/
#broker and dashboard : Adafruit IO
#MQTT Client configuration : client's information in a broker : ID, username, password
#port : 1883, ip : host_domainName : io.adafruit.com
def ESP8266_MQTT_ConfigureUser(client_id, userName, password):
	cmd = bytearray(256)

	#LINK ID : 0, scheme : tcp : 1, client_id, userName, password, AUTHENTICATION : NOT USED : ""
	cmd = f'AT+MQTTUSERCFG=0,1,"{client_id}","{userName}","{password}",0,0,""\r\n'

	ESP8266_ATCommandSend(cmd)
	return ESP_CheckResponse("OK", 2000)



#connect to a MQTT broker: AT+MQTTCONN=0, broker IP, port
def ESP8266_MQTT_ConnectToBroker(broker_ip, port):
	cmd = bytearray(128)
	#Link ID, port, reconnect
	cmd = f'AT+MQTTCONN=0,1,"{broker_ip}",{port},1\r\n'

	ESP8266_ATCommandSend(cmd)
	return ESP_CheckResponse("OK", 5000)



#mqtt publish : AT+MQTTPUB=0, MQTT topic, data payload
def ESP8266_MQTT_Publish(topic, payload):
	cmd = bytearray(256)
	#ID, topic, payload data, QOS, Retain
	cmd = f'AT+MQTTPUB=0,"{topic}","{payload:.1f}",0,0\r\n'

	ESP8266_ATCommandSend(cmd)
	return ESP_CheckResponse("OK", 3000)


#mqtt publish : AT+MQTTPUB=0, MQTT topic, string data payload
def ESP8266_MQTT_PublishString(topic, payload):
	cmd = bytearray(256)
	#ID, topic, payload data, QOS, Retain
	cmd = f'AT+MQTTPUB=0,"{topic}","{payload}",0,0\r\n'

	ESP8266_ATCommandSend(cmd)
	return ESP_CheckResponse("OK", 3000)

