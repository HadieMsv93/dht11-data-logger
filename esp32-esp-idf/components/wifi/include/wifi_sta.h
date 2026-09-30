
#ifndef _WIFI_HTTP_STATION_H_
#define _WIFI_HTTP_STATION_H_


#include "esp_err.h"



/************************* NVS CONFIGURATION *************************/
esp_err_t NVS_Flash_Init(void);
esp_err_t NVS_Flash_WriteKeyValue(const char* key, const char* value);
esp_err_t NVS_Flash_ReadKeyValue(char* key, char* value, size_t* size);



/************************* WIFI CONFIGURATION *************************/

void wifi_station_init(void);


/************************** SNTP - Time Synchronization ***********************************/

//send a 32 charaters string of time format : 2026-07-18T19:30:00Z
//connect to wifi -> start SNTP -> wait for synchronizing system clock -> local time
void SNTP_Init(void);

//Get time of Tehran zone
void SNTP_GetTimeOfTehran(char* timestamp);





#endif