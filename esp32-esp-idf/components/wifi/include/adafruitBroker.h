#ifndef _MQTT_ADAFRUIT_H_
#define _MQTT_ADAFRUIT_H_


//Initialize and start mqtt adafruit broker
void MQTT_AdafruitIO_Init(void);

//send / publish data to the broker
void MQTT_Adafruit_SendData(char * timeStamp, float temprature, float humidity);


#endif