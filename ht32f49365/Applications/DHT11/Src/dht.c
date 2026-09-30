/*
 * dht.c
 *
 *  Created on: Jul 2, 2026
 *      Author: hadie
 */





#include <stdio.h>
#include "main.h"

#include "dht.h"



gpio_init_type gpio_struct;


float humidity = 0;
float temprature = 0;


//initialize DHT11 pin
void DHT11_Init(void)
{
    //init delay
    delay_init();

    //enable clock of DHT11 GPIO -> GPIOB
    crm_periph_clock_enable(CRM_GPIOB_PERIPH_CLOCK, TRUE);

    //set as output pin
    gpio_struct.gpio_pins = DHT_Pin;
    gpio_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
    gpio_struct.gpio_pull = GPIO_PULL_NONE;
    gpio_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
    gpio_struct.gpio_mode = GPIO_MODE_OUTPUT;
    gpio_init(DHT_GPIO_Port, &gpio_struct);
}



//request - GND : 18 msec, then pull up
static void DHT11_sendRequest(void)
{
    //set dht11 pin as output, pull up : 1
    gpio_struct.gpio_mode = GPIO_MODE_OUTPUT;
    gpio_init(DHT_GPIO_Port, &gpio_struct);
	
    //send start signal
	//reset signal
    gpio_bits_reset(DHT_GPIO_Port, DHT_Pin);
    //delay 18 mili seconds
    delay_ms(18);
    //set signal
    gpio_bits_set(DHT_GPIO_Port, DHT_Pin);

}

//response - GND : 54 usec, then VCC : 80 usec
static int DHT11_getResponseIsReady(void)
{
    uint8_t u_sec = 0;

    //INPUT
    gpio_struct.gpio_mode = GPIO_MODE_INPUT;
    gpio_init(DHT_GPIO_Port, &gpio_struct);

    //wait until dht11 reset
    while(gpio_input_data_bit_read(DHT_GPIO_Port, DHT_Pin));
    //wait 80 usec of GND level duration
    while(!gpio_input_data_bit_read(DHT_GPIO_Port, DHT_Pin))
    {
        u_sec++;
    }
    //wait 80 usec of vcc level duration
    while(gpio_input_data_bit_read(DHT_GPIO_Port, DHT_Pin))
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
        while(!gpio_input_data_bit_read(DHT_GPIO_Port, DHT_Pin));
        //wait 30 micro seconds
        delay_us(30);
        if(gpio_input_data_bit_read(DHT_GPIO_Port, DHT_Pin))
        {
            dt = (dt << 1) | (0x01);
        }
        else
        {
            dt = (dt << 1);
        }

        //wait to end of  VCC level of bit 1 - 70 usec for realse of bit 1 level
        while(gpio_input_data_bit_read(DHT_GPIO_Port, DHT_Pin));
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






