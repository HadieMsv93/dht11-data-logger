
/*
*   single wire temprature / humidity sensor
*   humidity : 20-90 percentage, temprature : 0-50 degree celsius
*   VCC, DATA, NC, GND pins - response time : 1 sec - sampling rate : 1 Hz
*   request : start pulse : 18 mili second : GND -> pull up and wait for response
*   response signal : 54 usec : GND - 80 usec : VCC
*   data : 0 :: 54 us : GND , 24 us : VCC - 1 :: 54 us : GND , 70 us : VCC
*   end of frame : 54 us : GND
*   data frame : 40 bits - 5 segment/byte :: hmdt decimal - hmdt fractional - tmp decimal - tmp fractional - checksum
*/

/*
*   to resolve compiler optimizations of delay.h warning  -> add -O1 in avr-gcc compiling command
*/



#ifndef _DHT11_H_
#define _DHT11_H_



#include <stdint.h>



#define DHT11_OK                    0
#define DHT11_CHECKSUM_ERROR        -1
#define DHT11_TIMEOUT_ERROR         -2


/*
//DHT11 Task
void DHT11_Task_start(void);
*/



//DHT11 BEGIN
int DHT11_begin(void);

//humidity
float DHT11_getHumidity(void);

//temprature
float DHT11_getTemperature(void);

//checksum
//char DHT11_chaecksum(void);

//Error Handling
void ErrorHandler(int response);



#endif
