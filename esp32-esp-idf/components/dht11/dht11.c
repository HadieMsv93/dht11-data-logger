
#include <stdio.h>

#include "esp_log.h"
#include "esp_system.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "dht11.h"
#include "tasks_common.h"



//TAG - LOG
static const char* TAG = "DHT";

//DHT pin - values
int DHT_pin = 4;
float humidity = 0;
float temprature = 0;




//request - GND : 18 msec, then pull up
static void DHT11_sendRequest(void)
{
    //set dht11 pin as output, pull up
    gpio_set_direction(DHT_pin, GPIO_MODE_OUTPUT);

    //send start signal
	//reset signal
    gpio_set_level(DHT_pin, 0);
    //delay 18 mili seconds
    vTaskDelay(18 / portTICK_PERIOD_MS);
    //set signal
    gpio_set_level(DHT_pin, 1);

}

//response - GND : 54 usec, then VCC : 80 usec
static int DHT11_getResponseIsReady(void)
{
    uint8_t u_sec = 0;

    //INPUT
    gpio_set_direction(DHT_pin, GPIO_MODE_INPUT);

    //wait until dht11 reset
    while(gpio_get_level(DHT_pin));
    //wait 80 usec of GND level duration
    while(!gpio_get_level(DHT_pin))
    {
        u_sec++;
    }
    //wait 80 usec of vcc level duration
    while(gpio_get_level(DHT_pin))
    {
        u_sec++;
    }

    //check timeout of DHT11 ready to Response
    if(u_sec > 175)
    {
        return DHT11_TIMEOUT_ERROR;
    }

    return DHT11_OK;
}

//receive single byte of data
static uint8_t DHT11_getSingleByte(void)
{
    uint8_t i;
    uint8_t dt = 0;

    //140 usec wait for each bit
    for( i = 0; i < 8; i++)
    {
        //50 usec : low -> start of transmit ine bit
        //check receive bit 0 or 1 -> the duration of VCC level in bit 0  is less than 30 usec
        while(!gpio_get_level(DHT_pin));
        //wait 30 micro seconds
        esp_rom_delay_us(30);
        if(gpio_get_level(DHT_pin))
        {
            dt = (dt << 1) | (0x01);
        }
        else
        {
            dt = (dt << 1);
        }

        //wait to end of  VCC level of bit 1 - 70 usec for realse of bit 1 level
        while(gpio_get_level(DHT_pin));
    }

    return dt;
}


static uint8_t dht_data[5];

//data - 5 bytes
//data array buffer -> 40 bits - 5 bytes
//H_decimal | H_fractional | T_decimal | T_fractional | checkSum
static int DHT11_getData(uint8_t data[5])
{
    uint8_t i;
    uint16_t u_sec = 0;

    data[0] = data[1] = data[2] = data[3] = data[4] = 0;

    for( i = 0; i < 5; i++)
    {
        data[i] = DHT11_getSingleByte();

        //each bit 140 usec wait
        u_sec += 140;
    }

    // 5 bytes of data
    if( u_sec > (5*140) )
    {
        return DHT11_TIMEOUT_ERROR;
    }

    return DHT11_OK;
}


//checksum
static int DHT11_chaecksum(void)
{
    if((dht_data[0] + dht_data[1] + dht_data[2] + dht_data[3]) == dht_data[4])
    {
        return DHT11_OK;
    }
    else
    {
        return DHT11_CHECKSUM_ERROR;
    }
        
}




//DHT11 BEGIN
int DHT11_begin(void)
{
    int response;

    //start pulse - 20 mili seconds
    DHT11_sendRequest();
    //receive response
    response = DHT11_getResponseIsReady();
    if(response != DHT11_OK)
    {
        return response;
    }

    //get data
    response = DHT11_getData(dht_data);
    if(response != DHT11_OK)
    {
        return response;
    }

    //checksum
    response = DHT11_chaecksum();
    if(response != DHT11_OK)
    {
        return response;
    }

    return DHT11_OK;;
}

//humidity
float DHT11_getHumidity(void)
{
    float r;

    r = (float) dht_data[1] * 0.1;
    r += dht_data[0];

    return r;
}

//temprature
float DHT11_getTemperature(void)
{
    float r;

    r = (float) dht_data[3] * 0.1;
    r += dht_data[2];

    return r;
}


//Error Handling
void ErrorHandler(int response)
{
    switch(response)
    {
        case DHT11_TIMEOUT_ERROR:
            ESP_LOGE(TAG, "Sensor Timeout\n");
            break;
        case DHT11_CHECKSUM_ERROR:
            ESP_LOGE(TAG, "CheckSum error\n");
            break;
        case DHT11_OK:
            break;
        default:
            ESP_LOGE(TAG, "Unknown error\n");
    }
}



/******************* DHT TASK ***************************/

/*
static void DHT11_Task(void *pvParameter)
{
    ESP_LOGI(TAG, "Starting DHT11 Task...\n");

    while(1)
    {
        ESP_LOGI(TAG, "------DHT11 reading process-----\n");

        int response = DHT11_begin();
        ErrorHandler(response);

        ESP_LOGI(TAG, "Hum %.1f\n", DHT11_getHumidity());
        ESP_LOGI(TAG, "Temp %.1f\n", DHT11_getTemperature());

        //TODO: send data from the task to a google sheet or a broker

        //wait for more than 2 seconds after another reading
        vTaskDelay(4000 / portTICK_PERIOD_MS);
    }
}

//DHT11 Task
void DHT11_Task_start(void)
{
    xTaskCreatePinnedToCore(&DHT11_Task, "DHT11_TASK", DHT11_TASK_STACK_SIZE, NULL, DHT11_TASK_PRIORITY, NULL, DHT11_TASK_CORE_ID);
}
*/