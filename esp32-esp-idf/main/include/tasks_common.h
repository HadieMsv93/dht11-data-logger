#pragma once

//DHT11
#define DHT11_TASK_STACK_SIZE           4096
#define DHT11_TASK_PRIORITY             5
#define DHT11_TASK_CORE_ID              1


//WIFI
#define WIFI_APP_TASK_STACK_SIZE        4096
#define WIFI_APP_TASK_PRIORITY          5
#define WIFI_APP_TASK_CORE_ID           0


//SD CARD
#define SDCARD_APP_TASK_STACK_SIZE      4096
#define SDCARD_APP_TASK_PRIORITY        5
#define SDCARD_APP_TASK_CORE_ID         1


//HTTP - GOOGLE SHEET
#define HTTP_APP_TASK_STACK_SIZE        6144
#define HTTP_APP_TASK_PRIORITY          5
#define HTTP_APP_TASK_CORE_ID           0


//MQTT - ADAFRUIT BROKER
#define MQTT_APP_TASK_STACK_SIZE        6144
#define MQTT_APP_TASK_PRIORITY          5
#define MQTT_APP_TASK_CORE_ID           0