/*
 * http_logger.h
 *
 *  Created on: Jul 16, 2026
 *      Author: hadie
 */

#ifndef WIFI_INC_HTTP_GOOGLESHEET_H_
#define WIFI_INC_HTTP_GOOGLESHEET_H_


#include "esp8266.h"


//do not be accessed WIFI parameters and google sheet secured link in main file
ESP_Status GoogleSheet_InitializeWiFi(void);

//send data to google sheet
ESP_Status GoogleSheet_SendData(char * timeStamp, float temprature, float humidity);


#endif /* WIFI_INC_HTTP_GOOGLESHEET_H_ */
