#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_err.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "nvs.h"

#include "esp_wifi.h"
#include "esp_wifi_types_generic.h"
#include "esp_wifi_netif.h"
#include "esp_http_client.h"
#include "esp_netif.h"
#include "esp_netif_types.h"

#include "esp_netif_sntp.h"
#include "time.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

#include "network_events.h"
#include "wifi_sta.h"




//TAG
static const char* TAG = "WIFI_STATION";
static const char* TAG_NTP = "SNTP_TIME";


//WIFI
static const char* WIFI_SSID        = "YOUR_SSID";
static const char* WIFI_PASSWORD    = "YOUR_PASSWORD";

//If do not connect to wifi
static const uint8_t MAX_TRY_CONNECTION = 5;



//UART0 set as defualt for ESP32 debug and error handlings
//Initialize wifi station -> phisical and data link layer -> WIFI SSID, PASSWORD
//Initialize TCP / IP before any connection to top layer - Appliction layer like http or mqtt -> Network interface - netif library



/************************* NVS CONFIGURATION *************************/

esp_err_t NVS_Flash_Init(void)
{
    esp_err_t err_resp;
    err_resp = nvs_flash_init();

    if((err_resp == ESP_ERR_NVS_NO_FREE_PAGES) || (err_resp == ESP_ERR_NVS_NEW_VERSION_FOUND))
    {
        //erase all partition of nvs - first deinitialize nvs
        ESP_ERROR_CHECK(nvs_flash_erase());
        //Initialize again
        err_resp = nvs_flash_init();
    }

    ESP_ERROR_CHECK(err_resp);
    return err_resp;
}

esp_err_t NVS_Flash_WriteKeyValue(const char* key, const char* value)
{
    nvs_handle_t nvs_handle;
    esp_err_t err_resp;

    //max 16 characters
    err_resp = nvs_open("wifi_strg" , NVS_READWRITE, &nvs_handle);
    if(err_resp != ESP_OK)
    {
        return err_resp;
    }

    //write string
    err_resp = nvs_set_str(nvs_handle, key, value);
    if(err_resp == ESP_OK)
    {
        err_resp = nvs_commit(nvs_handle);
    }

    //close and free
    nvs_close(nvs_handle);

    return err_resp;
}


esp_err_t NVS_Flash_ReadKeyValue(char* key, char* value, size_t* size)
{
    nvs_handle_t nvs_handle;
    esp_err_t err_resp;

    //open nvs partition
    //max 16 characters
    err_resp = nvs_open("wifi_strg" , NVS_READONLY, &nvs_handle);
    if(err_resp != ESP_OK)
    {
        return err_resp;
    }

    //get string
    err_resp = nvs_get_str(nvs_handle, key, value, size);

    //close and free nvs partition
    nvs_close(nvs_handle);

    return err_resp;
}


/******************************************* WIFI INIT **********************************/
//wifi and ip event handler
static void wifi_ip_eventHandler(void* event_handler_arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    //try connect
    uint8_t try_count = 0;

    //esp_event_base_t = WIFI_EVENT -> switch to event id
    //wifi station start -> esp_wifi_connect, disconnect -> retry counting to max -> esp_wifi_connect
    if(event_base == WIFI_EVENT)
    {
        switch(event_id)
        {
            case WIFI_EVENT_STA_START:
                esp_wifi_connect();
                ESP_LOGI(TAG, "Start connecting to wifi AP...");
                break;
            case WIFI_EVENT_STA_CONNECTED:
                ESP_LOGI(TAG, "Connect to wifi Access Point!");
                //set event connected bit
                //clear disconnected bit
                xEventGroupClearBits(network_event_group, WIFI_STATION_DISCONNECTED_BIT);
                break;
            case WIFI_EVENT_STA_STOP:
                if(try_count < MAX_TRY_CONNECTION)
                {
                    esp_wifi_connect();
                    try_count++;
                    ESP_LOGI(TAG, "%s times connection try!\n\r", try_count);
                }
                else
                {
                    ESP_LOGE(TAG, "Fail to connect to AP!");
                    //clear connected bit and got ip address
                    xEventGroupClearBits(network_event_group, WIFI_STATION_GOT_IP_BIT | MQTT_ADIO_CONNECTED_BIT);
                    //set disconnected bit
                    xEventGroupSetBits(network_event_group, WIFI_STATION_DISCONNECTED_BIT);
                }
                break;
            case WIFI_EVENT_STA_DISCONNECTED:
                //clear connected bit and got ip address
                xEventGroupClearBits(network_event_group, WIFI_STATION_GOT_IP_BIT | MQTT_ADIO_CONNECTED_BIT);
                //set disconnected bit
                xEventGroupSetBits(network_event_group, WIFI_STATION_DISCONNECTED_BIT);
                break;
            default:
                break;
        }
    }
    
    //esp_event_base_t = IP_EVENT
    //switch to event id -> IP_EVENT_STA_GOT_IP -> ip_event_got_ip_t
    if(event_base == IP_EVENT)
    {
        char ip_buf[32];

        switch(event_id)
        {
            case IP_EVENT_STA_GOT_IP:
                //IP Event
                ip_event_got_ip_t *event_ip = (ip_event_got_ip_t *)event_data;
                //convert numeric ip to ASCII string
                esp_ip4addr_ntoa(&event_ip->ip_info.ip, ip_buf, sizeof(ip_buf));
                //send IP to log
                ESP_LOGI(TAG, "IP Address = %s", ip_buf);
                //reset retry times of connection
                try_count = 0;
                //To use in aware http client and mqtt publisher that wifi station in connected to internet
                xEventGroupSetBits(network_event_group, WIFI_STATION_GOT_IP_BIT);
                //clear disconnected bit
                xEventGroupClearBits(network_event_group, WIFI_STATION_DISCONNECTED_BIT);
                break;
            default:
                break;
        }
    }
}


void wifi_station_init(void)
{
    //Network Interface of LWIP
    //Initialize underlayer TCP/IP of LWIP
    ESP_ERROR_CHECK(esp_netif_init());
    //Event loop configuration : queue, task name, task size, task core
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    //initialize wifi
    wifi_init_config_t cfg_wifi_init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg_wifi_init));

    //register wifi and ip event handler
    esp_event_handler_instance_t instance_wifi_any;
    esp_event_handler_instance_t instance_ip_got;

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_ip_eventHandler, 
                                                        NULL, &instance_wifi_any));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_ip_eventHandler, 
                                                        NULL, &instance_ip_got));
    //configure wifi parameters
    wifi_config_t cfg_wifi = {0};
  
    strncpy((char *)cfg_wifi.sta.ssid, WIFI_SSID, sizeof(cfg_wifi.sta.ssid));
    strncpy((char *)cfg_wifi.sta.password, WIFI_PASSWORD, sizeof(cfg_wifi.sta.ssid));
     
    

    //wifi station mode
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    //configure wifi parameters 
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &cfg_wifi));
    //start wifi module
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(TAG, "Start WiFi station module!");

    //wait for event bits is happen
    EventBits_t bits;
    bits = xEventGroupWaitBits(network_event_group, WIFI_STATION_DISCONNECTED_BIT | WIFI_STATION_GOT_IP_BIT,
                                pdFALSE, pdFALSE, portMAX_DELAY);
    //check which bit is unblocked 
    if(bits & WIFI_STATION_DISCONNECTED_BIT)
    {
        ESP_LOGI(TAG, "WIFI Station is Failed to Connect to AP!");
    }
    else if(bits & WIFI_STATION_GOT_IP_BIT)
    {
        ESP_LOGI(TAG, "WIFI Station is connected to AP and Get IP Address!");
    }
}





/************************** SNTP - Time Synchronization ***********************************/

//send a 32 charaters string of time format : 2026-07-18T19:30:00Z
//connect to wifi -> start SNTP -> wait for synchronizing system clock -> local time
void SNTP_Init(void)
{
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");

    esp_netif_sntp_init(&config);
    ESP_LOGI(TAG_NTP, "SNTP Starting ...");
    ESP_ERROR_CHECK(esp_netif_sntp_start());
}


//Get time of Tehran zone
void SNTP_GetTimeOfTehran(char* timestamp)
{
    time_t now;
    struct tm time_date;

    //wait for SNT synchronization - 10 seconds
    if(esp_netif_sntp_sync_wait(pdMS_TO_TICKS(10000)) == ESP_OK)
    {
        ESP_LOGI(TAG_NTP, "SNTP Synchronized!...");

        //convert Universal Time Coordinated to Tehran : IRan Standard Time
        //Set NAME to VALUE in the environment in stdlib.h library
        setenv("TZ", "IRST-3:30", 1);
        //Set time conversion information from the TZ environment variable in time.h library
        tzset();
        //get time
        time(&now);
        localtime_r(&now, &time_date);
        //2026-07-18T19:30:00Z
        sprintf(timestamp, "%04d-%02d-%02dT%02d:%02d:%02dZ",
                            time_date.tm_year,
                            time_date.tm_mon,
                            time_date.tm_mday,
                            time_date.tm_hour,
                            time_date.tm_min,
                            time_date.tm_sec);
                            
        ESP_LOGI(TAG_NTP, "Tehran Time Zone is : %s", timestamp);
    }
    else
    {
        ESP_LOGE(TAG_NTP, "SNTP Synchronization is failed!");
    }
    
}
