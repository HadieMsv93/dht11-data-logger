#ifndef _MAIN_H_
#define _MAIN_H_


#include <stdint.h>
#include <stdbool.h>

#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/pin_map.h"
#include "driverlib/debug.h"
#include "driverlib/rom.h"
#include "driverlib/sysctl.h"

//if include hw_ints, do not include the hardware file
//#include "inc/tm4c123gh6pm.h"

#include "clock_config.h"


//DHT11
#define DHT_GPIO_Port           GPIO_PORTA_BASE
#define DHT_Pin                 GPIO_PIN_6





#endif