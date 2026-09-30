/*
 * dht.h
 *
 *  Created on: Jul 2, 2026
 *      Author: hadie
 */

#ifndef DHT11_INC_DHT_H_
#define DHT11_INC_DHT_H_


#include <stdint.h>




#define DHT11_OK                    0
#define DHT11_CHECKSUM_ERROR        -1
#define DHT11_TIMEOUT_ERROR         -2




//initialize DHT11 pin
void DHT11_Init(void);


//Call every need to read data
//DHT11 BEGIN
int DHT11_begin(void);

//humidity
float DHT11_getHumidity(void);

//temprature
float DHT11_getTemperature(void);

//checksum
//char DHT11_chaecksum(void);




#endif /* DHT11_INC_DHT_H_ */
