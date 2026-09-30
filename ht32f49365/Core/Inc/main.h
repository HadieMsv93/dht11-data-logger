
#include "ht32f493x5.h"
#include "ht32f493x5_clock.h"
#include "ht32f493x5_int.h"

#include <stdio.h>



//dht11 gpio pin : PB12
#define DHT_GPIO_Port           GPIOB
#define DHT_Pin                 GPIO_PINS_12

//SPI1
//chip select of sd car gpio pin : PA4
#define CS_GPIO_Port            GPIOA
#define CS_Pin                  GPIO_PINS_4
//SCK : PA5
//MISO : PA6
//MOSI : PA7


//UART1
//UART1_TX : PA9
//UART1_RX : PA10

