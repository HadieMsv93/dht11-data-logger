
from esp8266_handler import esp8266
from esp8266_handler import ESP_Status


#declear WIFI, HTTP configurations

#wifi configurations
WIFI_SSID				= "RIMUS_TED"
WIFI_PASSWORD			= "ZZZ09377976176ZZZ"

#HTTP Connections and google sheet configurations
HTTP_GoogleSheet_SCRIPT	= "https://script.google.com/macros/s/AKfycbwwXYU59gNC9HOZUUz4SDvXKVFOPjFPYQTAeiIzW2h57pWuKejUT4xRLnl5tU3zOjTgPw/exec"



class GoogleSheet(esp8266):

    def __init__(self, uart_id=0, uart_tx=0, uart_rx=1, uart_baudrate=115200,
                 wifi_ssid=WIFI_SSID, wifi_password=WIFI_PASSWORD, googlesheet=HTTP_GoogleSheet_SCRIPT):

        super().__init__(uart_id, uart_tx, uart_rx, uart_baudrate)

        self.wifi_ssid = wifi_ssid
        self.wifi_password = wifi_password
        self.googlesheet = googlesheet

        self.status_wifi = self.ESP8266_WiFiConnection(self.wifi_ssid, self.wifi_password)

        self.status_module = self.ESP8266_Check()


    #send data to google sheet
    def GoogleSheet_SendData(self, timeStamp, temprature, humidity):
        cmd = bytearray(256)

        #google sheet use https -> just need to url + data
        cmd = f'AT+HTTPCLIENT=2,0,"{self.googlesheet}"?time={timeStamp}&temp={temprature: .1f}&hum={humidity: .1f}\r\n'

        self.ESP8266_ATCommandSend(cmd)

        state_response = self.ESP_CheckResponse("ERROR", 5000)
        #if response match to ERROR
        if state_response == ESP_Status.get("ESP_OK"):
            return ESP_Status.get("ESP_ERROR")
        
        #timeout or ok
        return state_response




