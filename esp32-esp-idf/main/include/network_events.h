#ifndef _NETWORK_EVENTS_H_
#define _NETWORK_EVENTS_H_


#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"



//Event group
#define WIFI_STATION_DISCONNECTED_BIT           (1 << 0)
#define WIFI_STATION_GOT_IP_BIT                 (1 << 1)

#define MQTT_ADIO_CONNECTED_BIT                 (1 << 2)



extern EventGroupHandle_t network_event_group;


#endif