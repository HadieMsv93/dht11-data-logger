
#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>
#include <SPI.h>
#include <SD.h>


#define DHTPIN    4
#define DHTTYPE   DHT11


#define SD_CS     5


const char* ssid        = "YOUR_SSID";
const char* password    = "YOUR_PASSWORD";


String scriptURL = "https://script.google.com/macros/YOUR_LINK";


DHT dht(DHTPIN, DHTTYPE);




void setup()
{
    Serial.begin(115200);

    dht.begin();

    //check SPI enable pin 
    if (!SD.begin(SD_CS))
    {
        Serial.println("SD Card failed");
    }

    //connect to WIFI
    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println("\nWiFi Connected");

    //create the writable data file on SD card
    if (!SD.exists("/data.csv"))
    {
        File file = SD.open("/data.csv", FILE_WRITE);
        file.println("Temperature,Humidity");
        file.close();
    }
}

void loop()
{
    //read DHT11 sensor
    float temp = dht.readTemperature();
    float hum = dht.readHumidity();

    if (isnan(temp) || isnan(hum))
    {
        Serial.println("Sensor Error");
        delay(5000);
        return;
    }

    // add new temprature and humidity data to the SD card
    File file = SD.open("/data.csv", FILE_APPEND);

    if (file)
    {
        String line =
            String(temp) + "," +
            String(hum);

        //\r\n at the end
        file.println(line);
        file.close();

        Serial.println(line);
    }

    // Upload to cloud
    if (WiFi.status() == WL_CONNECTED)
    {
        HTTPClient http;

        //URL query
        String url = scriptURL + 
                        "?temp=" + String(temp) +
                        "&hum=" + String(hum);

        Serial.println(url);

        http.begin(url);

        int http_code = http.GET();

        Serial.printf("HTTP=%d\n", http_code);
/*
    //JSON FORMAT
        http.begin(serverURL);
        http.addHeader("Content-Type",
                       "application/json");

        String payload =
            "{\"temperature\":" +
            String(temp) +
            ",\"humidity\":" +
            String(hum) + "}";

        int code = http.POST(payload);

        Serial.println("HTTP=%d\n", code);
*/

        http.end();
    }

    delay(60000); // every minute
}
