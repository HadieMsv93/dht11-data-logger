#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_err.h"
#include "esp_event.h"
#include "mqtt_client.h"

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#include "adafruitBroker.h"
#include "network_events.h"




static const char* TAG = "MQTT_Adafruit";


//MQTT BROKER Configurations
//adafruit feed = mqtt topic
static const char * MQTT_BROKER				= "io.adafruit.com";
static const int	MQTT_PORT				= 1883;
static const char * MQTT_Adafruit_UserName	= "YOUR_USER";
static const char * MQTT_Adafruit_Key		= "YOUR_KEY";
static const char * MQTT_Adafruit_ClientID	= "ESP_DHT";
static const char * MQTT_TOPIC_Temprature	= "YOUR_LINK/temprature";
static const char * MQTT_TOPIC_Humidity		= "YOUR_LINK/humidity";
static const char * MQTT_TOPIC_TimeStamp	= "YOUR_LINK/timestamp";


//mqtt client handle configuration
esp_mqtt_client_handle_t mqtt_client = NULL;


//mqtt event handler
static void MQTT_EventHandler(void* event_handler_arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    //event handler for getting event configuration
    esp_mqtt_event_handle_t event_handle = event_data;

    //event id
    switch((esp_mqtt_event_id_t)event_id)
    {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
            xEventGroupSetBits(network_event_group, MQTT_ADIO_CONNECTED_BIT);
            break;
        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
            xEventGroupClearBits(network_event_group, MQTT_ADIO_CONNECTED_BIT);
            break;
        case MQTT_EVENT_PUBLISHED:
            ESP_LOGI(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event_handle->msg_id);
            break;
        case MQTT_EVENT_DATA:
            ESP_LOGI(TAG, "Recieved MQTT Data! topic is %s and it's data is %s", event_handle->topic, event_handle->data);
            break;
        case MQTT_EVENT_ERROR:
            ESP_LOGE(TAG, "MQTT_EVENT_ERROR");
            break;
        default:
            break;
    }

}
//Initialize and start mqtt adafruit broker
void MQTT_AdafruitIO_Init(void)
{
    //configure client
    const esp_mqtt_client_config_t broker_cfg = {

        .broker.address.uri                     = MQTT_BROKER,
        .broker.address.port                    = MQTT_PORT,
        .broker.address.transport               = MQTT_TRANSPORT_OVER_TCP,
        .credentials.username                   = MQTT_Adafruit_UserName,
        .credentials.client_id                  = MQTT_Adafruit_ClientID,
        .credentials.authentication.password    = MQTT_Adafruit_Key,
    };

    //initialize the mqtt client
    mqtt_client = esp_mqtt_client_init(&broker_cfg);
    //register event
    ESP_ERROR_CHECK(esp_mqtt_client_register_event(mqtt_client, MQTT_EVENT_ANY, MQTT_EventHandler, NULL));
    //start mqtt client
    ESP_ERROR_CHECK(esp_mqtt_client_start(mqtt_client));

    //wait for event bits is happen
    EventBits_t bits;
    bits = xEventGroupWaitBits(network_event_group, WIFI_STATION_DISCONNECTED_BIT | MQTT_ADIO_CONNECTED_BIT,
                                pdFALSE, pdFALSE, portMAX_DELAY);
    //check which bit is unblocked 
    if(bits & WIFI_STATION_DISCONNECTED_BIT)
    {
        ESP_LOGI(TAG, "WIFI Station is Failed to Connect to AP!");
    }
    else if(bits & MQTT_ADIO_CONNECTED_BIT)
    {
        ESP_LOGI(TAG, "MQTT is started!");
    }

}

//send / publish data to the broker
void MQTT_Adafruit_SendData(char * timeStamp, float temprature, float humidity)
{
    char topic_timestamp[128];
    char topic_temprature[128];
    char topic_humidity[128];
    char topic_payload[16];

    //topic link
    snprintf(topic_timestamp, sizeof(topic_timestamp), MQTT_TOPIC_TimeStamp);
    snprintf(topic_temprature, sizeof(topic_temprature), MQTT_TOPIC_Temprature);
    snprintf(topic_humidity, sizeof(topic_humidity), MQTT_TOPIC_Humidity);
    //topic data
    //handle, topic, data, data length, qos, retain
    //Timestamp
    snprintf(topic_payload, sizeof(topic_payload), "%s", timeStamp);
    esp_mqtt_client_publish(mqtt_client, topic_timestamp, topic_payload, 0, 1, 0);
    //temprature
    snprintf(topic_payload, sizeof(topic_payload), "%.1f", temprature);
    esp_mqtt_client_publish(mqtt_client, topic_temprature, topic_payload, 0, 1, 0);
    //humidity
    snprintf(topic_payload, sizeof(topic_payload), "%.1f", humidity);
    esp_mqtt_client_publish(mqtt_client, topic_humidity, topic_payload, 0, 1, 0);
}
