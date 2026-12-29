from machine import UART
from rp2 import DMA
import time


#5 SEC
ESP_TIMEOUT_DURATION = 5000
#Rx buffer size
ESP_RX_FULL_LENGTH = 512
#USART0 Data Register
USART0_DR_ADDRS = 0x40034000
#ESP STATUS
ESP_Status = {
                "ESP_OK": 0, 
                "ESP_ERROR": 1,
                "ESP_TIMEOUT": 3
                    }


class esp8266:

    def __init__(self, uart_id=0, uart_tx=0, uart_rx=1, uart_baudrate=115200):

        self.uart_id = uart_id
        self.uart_tx = uart_tx
        self.uart_rx = uart_rx
        self.uart_baudrate = uart_baudrate
        
        #DMA UART parameters
        self.rx_buffer 		= bytearray(ESP_RX_FULL_LENGTH)
        self.rx_main_buffer	= bytearray(ESP_RX_FULL_LENGTH)
        self.rx_data_length = 0
        self.rx_get_flag 	= 0

        #UART0
        #115200 baudrate, 1 bit stop, no parity, 8 bit data length 
        self.uart = UART(self.uart_id, 
                         baudrate=self.uart_baudrate, 
                         bits=8, 
                         parity=None, 
                         stop=1, 
                         tx=Pin(self.uart_tx), 
                         rx=Pin(self.uart_rx), 
                         rxbuf=256
                        )
        #Set a DMA channel
        self.dma = DMA()

        #enable interrupt on RX UART IDLE
        self.uart.irq(handler=self.USART0_IRQHandler,trigger=self.uart.IRQ_RXIDLE,hard=True)

        #Initialize DMA
        #DMA data packet control
        self.ctrl = self.dma.pack_ctrl(
                                enable=True,high_pri=False,size=0,
                                inc_read=False,inc_write=True,
                                treq_sel=DREQ_UART0_RX
                            )
        self.dma.config(
                    read=USART0_DR_ADDRS,
                    write=self.rx_buffer,
                    count=ESP_RX_FULL_LENGTH,
                    ctrl=self.ctrl,
                    trigger=True
                )



    #USE UART 0 RX DMA -> DMA1 CHANNEL
    #get an interrupt of UART RX IDLE LINE
    def USART0_IRQHandler(self):

        #received data length
        #up counting data bytes register of DMA channel
        self.rx_data_length = ESP_RX_FULL_LENGTH - self.dma.count()

        #if any buytes is received :
        if self.rx_data_length > 0:
            #copy data to main buffer with calculated data length
            ctypes.memmove(self.rx_main_buffer, self.rx_buffer, self.rx_data_length)

            self.rx_main_buffer[self.rx_data_length] = '\0'

            #set getting data flag
            self.rx_get_flag = 1

            #Restart DMA for another order
            #clear rx_buffer
            self.rx_buffer[:] = [0] * len(self.rx_buffer)

            #one shot used


    #UART0 TX Polling
    def UART0_SendString(self, sdata, size, timeout_ms):
        time_start = time.ticks_ms()

        for i in range(size):
            #check timeout
            if(time.ticks_ms() - time_start) > timeout_ms:
                return ESP_Status.get("ESP_TIMEOUT")
            
            #send data to UART DATA Register
            self.uart.write(sdata[i])

            #check UART Data has been send
            self.uart.txdone() 

        return ESP_Status.get("ESP_OK")


    #**************************************** ESP8266 AT COMMAND MODE *****************************/
    #esp8266 send AT command
    def ESP8266_ATCommandSend(self, cmd):
        #enable USART DMA RX to get reponse
        #re configure UART RX DMA channel
        ctrl = self.dma.pack_ctrl(
                                enable=True,high_pri=False,size=0,
                                inc_read=False,inc_write=True,
                                treq_sel=DREQ_UART0_RX
                            )
        self.dma.config(
                    read=USART0_DR_ADDRS,
                    write=self.rx_buffer,
                    count=ESP_RX_FULL_LENGTH,
                    ctrl=ctrl,
                    trigger=True
                )
        #send AT command to ESP8266 module
        result = self.UART0_SendString(cmd, len(cmd), 200)

        return result


    #check prefered response with received response
    def ESP_CheckResponse(self, response, timeout):

        time_start = time.ticks_ms()

        while self.rx_get_flag == 0:
            #check timeout
            if (time.ticks_ms() - time_start) > timeout:
                return ESP_Status.get("ESP_TIMEOUT")

        #clear line free flag in UART1 DMA
        self.rx_get_flag = 0

        #ESP8266 response
        if self.rx_main_buffer.find(response) != (-1):
            self.rx_main_buffer[:] = [0] * len(self.rx_main_buffer)
            return ESP_Status.get("ESP_OK")
        
        self.rx_main_buffer[:] = [0] * len(self.rx_main_buffer)

        return ESP_Status.get("ESP_ERROR")


    #ATE ESP8266 Test module
    def ESP8266_TestModule(self):
        self.ESP8266_ATCommandSend("AT\r\n")
        return self.ESP_CheckResponse("OK", 1000)


    #Initialize UART to ESP8266 module
    def ESP8266_Check(self):
        #enable Rx timeout interrupt in UART0
        #start UART RX DMA receiption

        #check module
        self.ESP8266_TestModule()
        #reset module
        self.ESP8266_ATCommandSend("AT+RST\r\n")
        self.ESP_CheckResponse("ready", 1000)
        time.sleep_ms(1000)
        #set station mode
        self.ESP8266_ATCommandSend("AT+CHMODE=1\r\n")
        return self.ESP_CheckResponse("OK", 1000)


    #get wifi information : SSID, Password
    def ESP8266_WiFiConnection(self, ssid, password):
        cmd = bytearray(128)

        cmd = f'AT+CWJAP="{ssid}","{password}"\r\n'

        self.ESP8266_ATCommandSend(cmd)

        return self.ESP_CheckResponse("WIFI CONNECTED", 20000)


    #********************************* TCP *******************************/
    #open TCP socket for TCP/IP connection
    def ESP8266_TCPOpenConnection(self, host_name, port):
        cmd = bytearray(128)

        cmd = f'CIPSTART="TCP","{host_name}",{port}\r\n'

        self.ESP8266_ATCommandSend(cmd)
        return self.ESP_CheckResponse("CONNECT", 10000)


    #close tcp socket connection
    def ESP8266_TCPCloseConnection(self):
        self.ESP8266_ATCommandSend("AT+CIPCLOSE\r\n")
        return self.ESP_CheckResponse("OK", 3000)



    def ESP8266_TCPWrite(self, data):
        cmd = bytearray(32)

        cmd = f"AT+CIPSEND=%d\r\n", len(data)

        self.ESP8266_ATCommandSend(cmd)

        return self.ESP_CheckResponse("SEND OK", 5000)


    #******************************** HTTP ********************************/
    #declear HTTP url
    #domain name, port, ? , parameter as to send data
    #HTTP GET METHOD
    #method + url
    def ESP8266_HTTPMethod_GET(self, host_name, url, path, data):
        request = bytearray(512)

        #2: GET method, 0 : content type : url, 1 : TCP
        request = f'AT+HTTPCLIENT=2,0,"{url}","{host_name}","{path}" 1,"{data}"\r\n'

        self.ESP8266_ATCommandSend(request)

        state_response = self.ESP_CheckResponse("ERROR", 5000)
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
    def ESP8266_MQTT_ConfigureUser(self, client_id, userName, password):
        cmd = bytearray(256)

        #LINK ID : 0, scheme : tcp : 1, client_id, userName, password, AUTHENTICATION : NOT USED : ""
        cmd = f'AT+MQTTUSERCFG=0,1,"{client_id}","{userName}","{password}",0,0,""\r\n'

        self.ESP8266_ATCommandSend(cmd)
        return self.ESP_CheckResponse("OK", 2000)


    #connect to a MQTT broker: AT+MQTTCONN=0, broker IP, port
    def ESP8266_MQTT_ConnectToBroker(self, broker_ip, port):
        cmd = bytearray(128)
        #Link ID, port, reconnect
        cmd = f'AT+MQTTCONN=0,1,"{broker_ip}",{port},1\r\n'

        self.ESP8266_ATCommandSend(cmd)
        return self.ESP_CheckResponse("OK", 5000)


    #mqtt publish : AT+MQTTPUB=0, MQTT topic, data payload
    def ESP8266_MQTT_Publish(self, topic, payload):
        cmd = bytearray(256)
        #ID, topic, payload data, QOS, Retain
        cmd = f'AT+MQTTPUB=0,"{topic}","{payload:.1f}",0,0\r\n'

        self.ESP8266_ATCommandSend(cmd)
        return self.ESP_CheckResponse("OK", 3000)


    #mqtt publish : AT+MQTTPUB=0, MQTT topic, string data payload
    def ESP8266_MQTT_PublishString(self, topic, payload):
        cmd = bytearray(256)
        #ID, topic, payload data, QOS, Retain
        cmd = f'AT+MQTTPUB=0,"{topic}","{payload}",0,0\r\n'

        self.ESP8266_ATCommandSend(cmd)
        return self.ESP_CheckResponse("OK", 3000)

