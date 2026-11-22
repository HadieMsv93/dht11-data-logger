
import esp8266_handler




#declear WIFI, HTTP configurations

#wifi configurations
WIFI_SSID				= "RIMUS_TED"
WIFI_PASSWORD			= "ZZZ09377976176ZZZ"

#HTTP Connections and google sheet configurations
HTTP_GoogleSheet_SCRIPT	= "https://script.google.com/macros/s/AKfycbwwXYU59gNC9HOZUUz4SDvXKVFOPjFPYQTAeiIzW2h57pWuKejUT4xRLnl5tU3zOjTgPw/exec"



class googlesheet:

    def __init__(self):

        self.esp = esp8266_handler.esp8266()

        self.status_wifi = self.esp.ESP8266_WiFiConnection(WIFI_SSID, WIFI_PASSWORD)

        self.status_module = self.esp.ESP8266_Check()


    #send data to google sheet
    def GoogleSheet_SendData(self, timeStamp, temprature, humidity):
        cmd = bytearray(256)

        #google sheet use https -> just need to url + data
        cmd = f'AT+HTTPCLIENT=2,0,"{HTTP_GoogleSheet_SCRIPT}"?time={timeStamp}&temp={temprature: .1f}&hum={humidity: .1f}\r\n'

        self.esp.ESP8266_ATCommandSend(cmd)

        state_response = self.esp.ESP_CheckResponse("ERROR", 5000)
        #if response match to ERROR
        if state_response == esp8266_handler.ESP_Status.get("ESP_OK"):
            return esp8266_handler.ESP_Status.get("ESP_ERROR")
        
        #timeout or ok
        return state_response




