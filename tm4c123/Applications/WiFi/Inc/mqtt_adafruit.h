/*
 * mqtt_logger.h
 *
 *  Created on: Jul 16, 2026
 *      Author: hadie
 */

#ifndef WIFI_INC_MQTT_ADAFRUIT_H_
#define WIFI_INC_MQTT_ADAFRUIT_H_


#include "esp8266.h"


//do not be accessed WIFI parameters and google sheet secured link in main file
ESP_Status Adafruit_InitializeWiFi(void);

//send data to adafruit broker
ESP_Status Adafruit_SendData(char * timeStamp, float temprature, float humidity);


#endif /* WIFI_INC_MQTT_ADAFRUIT_H_ */
