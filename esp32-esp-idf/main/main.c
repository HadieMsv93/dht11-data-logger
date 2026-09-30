
#include <stdio.h>
#include <string.h>

#include "esp_err.h"
#include "esp_log.h"
#include "esp_event.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"

#include "network_events.h"
#include "tasks_common.h"
#include "dht11.h"
#include "sdCard.h"
#include "wifi_sta.h"
#include "googlesheet.h"
#include "adafruitBroker.h"
#include "rtc_sleep.h"


//queue length - numbers of size of log_data_t 
#define QUEUE_LENGTH_SDCARD         5
#define QUEUE_LENGTH_GOOGLESHEET    10
#define QUEUE_LENGTH_ADAFRUIT       10




typedef struct {

    float temperature;
    float humidity;
    char timestamp[35];

} log_data_t;


//RTOS
//Event group
EventGroupHandle_t network_event_group;
//queue to send time and dht11 data
QueueHandle_t dht_queue_sdcard = NULL;
QueueHandle_t dht_queue_http = NULL;
QueueHandle_t dht_queue_mqtt = NULL;

//mutex for reading SNTP time : global variable
SemaphoreHandle_t mutex_sntp = NULL;


static const char* TAG = "DHT_LOGGER_MAIN";



//dht data logger tasks
void DHT_Task_GetData(void* pvParameters)
{
    log_data_t dht_data;

    while(1)
    {
        //get dht data
        DHT11_begin();
        dht_data.humidity = DHT11_getHumidity();
        dht_data.temperature = DHT11_getTemperature();

        //get SNTP time
        //use a mutex to protect reading global time variable
        if(xSemaphoreTake(mutex_sntp, portMAX_DELAY) == pdTRUE)
        {
            SNTP_GetTimeOfTehran(dht_data.timestamp);

            xSemaphoreGive(mutex_sntp);
        }
        
        //send data to queues - wait 100 ms to sure the queue is not be full
        //sd card
        if(xQueueSend(dht_queue_sdcard, &dht_data, pdMS_TO_TICKS(100)) != pdPASS)
        {
            ESP_LOGW(TAG, "SD Card Queue is Full!, drapped a dht frame");
        }
        //http - google sheet
        if(xQueueSend(dht_queue_http, &dht_data, pdMS_TO_TICKS(100)) != pdPASS)
        {
            ESP_LOGW(TAG, "Google sheet Queue is Full!, drapped a dht frame");
        }
        //mqtt - adafruit broker
        if(xQueueSend(dht_queue_mqtt, &dht_data, pdMS_TO_TICKS(100)) != pdPASS)
        {
            ESP_LOGW(TAG, "Adafruit Broker Queue is Full!, drapped a dht frame");
        }

        //wait to another DHT11 reading
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}


//send data to sd card
void DHT_Task_SaveDataToSDcard(void* pvParameters)
{
    log_data_t log_data;

    //receive data from dht
    if(xQueueReceive(dht_queue_sdcard, &log_data, portMAX_DELAY) == pdPASS)
    {    
        //save data on SD CARD
        CSVFile_WriteData(log_data.timestamp, log_data.temperature, log_data.humidity);
    }
}

//send data to google sheet
void DHT_Task_SendDataToGoogleSheet(void* pvParameters)
{
    log_data_t log_data;

    while(1)
    {
        //wait for wifi connection event
        EventBits_t bits;
        bits = xEventGroupWaitBits(network_event_group, WIFI_STATION_GOT_IP_BIT | WIFI_STATION_DISCONNECTED_BIT
                                    ,pdFALSE, pdFALSE, portMAX_DELAY);

        //check which bit is unblocked 
        if(bits & WIFI_STATION_DISCONNECTED_BIT)
        {
            ESP_LOGI(TAG, "WIFI Station is Failed to Connect to AP!");
        }
        else if(bits & WIFI_STATION_GOT_IP_BIT)
        {
            //receive data from dht
            if(xQueueReceive(dht_queue_http, &log_data, portMAX_DELAY) == pdPASS)
            {    
                //send data to google sheet
                HTTP_GoogleSheet_SendData(log_data.timestamp, log_data.temperature, log_data.humidity);
            }
        }
    }
}

//send data to adafruit broker
void DHT_Task_SendDataToAdafruit(void* pvParameters)
{
    log_data_t log_data;

    while(1)
    {
        //wait for wifi connection and mqtt connection events
        EventBits_t bits;
        bits = xEventGroupWaitBits(network_event_group, MQTT_ADIO_CONNECTED_BIT | WIFI_STATION_DISCONNECTED_BIT
                                    ,pdFALSE, pdFALSE, portMAX_DELAY);

        //check which bit is unblocked 
        if(bits & WIFI_STATION_DISCONNECTED_BIT)
        {
            ESP_LOGI(TAG, "WIFI Station is Failed to Connect to AP!");
        }
        else if(bits & MQTT_ADIO_CONNECTED_BIT)
        {
            //receive data from dht
            if(xQueueReceive(dht_queue_mqtt, &log_data, portMAX_DELAY) == pdPASS)
            {    
                //send data to ADAFRUIT BROKER
                MQTT_Adafruit_SendData(log_data.timestamp, log_data.temperature, log_data.humidity);
            }
        }
    }

    
}



void app_main(void)
{
    //event group in freertos to get Interrpt flag of wifi connect successfully and get IP
    network_event_group = xEventGroupCreate();

    //initializing
    //initialize wifi as a station
    wifi_station_init();
    //initialize nvs flash
    NVS_Flash_Init();
    //mount SD card in SPI Bus
    CSVFile_MountCreate();
    //NTP time synchronize
    SNTP_Init();
    //Initialize and start mqtt adafruit broker
    MQTT_AdafruitIO_Init();
    
    //rtos 
    //create queues
    dht_queue_sdcard    = xQueueCreate(QUEUE_LENGTH_SDCARD, sizeof(log_data_t));
    dht_queue_http      = xQueueCreate(QUEUE_LENGTH_GOOGLESHEET, sizeof(log_data_t));
    dht_queue_mqtt      = xQueueCreate(QUEUE_LENGTH_ADAFRUIT, sizeof(log_data_t));
    //create mutex for global variable = time_t
    mutex_sntp          = xSemaphoreCreateMutex();

    //create tasks
    //dht sensor and sd card in core 1 - http and mqtt publisher core 0
    //check for creating queues and mutex
    if(mutex_sntp != NULL)
    {
        //DHT
        xTaskCreatePinnedToCore(DHT_Task_GetData, "dht_read", DHT11_TASK_STACK_SIZE, NULL, DHT11_TASK_PRIORITY, NULL, DHT11_TASK_CORE_ID);
        //SD CARD
        if(dht_queue_sdcard != NULL)
        {
            xTaskCreatePinnedToCore(DHT_Task_SaveDataToSDcard, "dht_sdcard", SDCARD_APP_TASK_STACK_SIZE, NULL, SDCARD_APP_TASK_PRIORITY, NULL, SDCARD_APP_TASK_CORE_ID);
        }
        else
        {
            ESP_LOGE(TAG, "FreeRTOS's SD CARD Queue is not create correctly!");
        }
        //HTTP
        if(dht_queue_http != NULL)
        {
            xTaskCreatePinnedToCore(DHT_Task_SendDataToGoogleSheet, "dht_http", HTTP_APP_TASK_STACK_SIZE, NULL, HTTP_APP_TASK_PRIORITY, NULL, HTTP_APP_TASK_CORE_ID);
        }
        else
        {
            ESP_LOGE(TAG, "FreeRTOS's HTTP Queue is not create correctly!");
        }
        //MQTT
        if(dht_queue_mqtt != NULL)
        {
            xTaskCreatePinnedToCore(DHT_Task_SendDataToAdafruit, "dht_mqtt", MQTT_APP_TASK_STACK_SIZE, NULL, MQTT_APP_TASK_PRIORITY, NULL, MQTT_APP_TASK_CORE_ID);
        }
        else
        {
            ESP_LOGE(TAG, "FreeRTOS's MQTT Queue is not create correctly!");
        }
    }
    //DHT
    else
    {
        ESP_LOGE(TAG, "FreeRTOS's Mutex is not create correctly!");
    }

    //collect and send data


    //check for wake up reason
    DEEP_SLEEP_CheckReason();

    //TODO TASKS

    //set time to wakeup
    DEEP_SLEEP_SetTimerToWakeup();
}

