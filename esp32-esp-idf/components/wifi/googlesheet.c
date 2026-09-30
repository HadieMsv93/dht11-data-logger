#include <stdio.h>
#include <string.h>

#include "googlesheet.h"

#include "esp_err.h"
#include "esp_log.h"
#include "esp_http_client.h"


static const char* TAG = "GOOGLE_SHEETS";

//HTTP Connections and google sheet configurations
static const char * HTTP_GoogleSheet_SCRIPT	= "https://script.google.com/macros/YOUR_LINK";





//first initialize wifi and start it
//send data to google sheet
void HTTP_GoogleSheet_SendData(char * timeStamp, float temprature, float humidity)
{
    char url_get[256];
    snprintf(url_get, sizeof(url_get), "%s?time=%s&temp=%.1f&hum=%.1f",
                HTTP_GoogleSheet_SCRIPT, timeStamp, temprature, humidity);

    //configure http client : url, method, security
    esp_http_client_config_t http_config = {
        .url                = url_get,
        .method             = HTTP_METHOD_GET,
    };
    //http client handle
    esp_http_client_handle_t http_client = esp_http_client_init(&http_config);
    //if use GET method, do not need http head content
    //perform all request
    esp_err_t err_resp = esp_http_client_perform(http_client);
    if(err_resp == ESP_OK)
    {
        ESP_LOGI(TAG, "Data send successfully! Status = %s", esp_http_client_get_status_code(http_client));
    }
    else
    {
        ESP_LOGE(TAG, "Failed to send Data! Status = %s", esp_err_to_name(err_resp));
    }

    //close all connections of this handle
    esp_http_client_cleanup(http_client);
}
