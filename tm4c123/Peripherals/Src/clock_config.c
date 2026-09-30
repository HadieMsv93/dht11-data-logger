#include "main.h"
#include "clock_config.h"

#include "driverlib/sysctl.h"
#include "driverlib/systick.h"
#include "driverlib/timer.h"




extern uint16_t Timer1, Timer2; 		/* 1ms Timer Counters */



//External crystal : 16 MHZ
//PLL
//system devider
void SystemClockConfig(void)
{
    //fixed PLL : 400 MHz, MAX System clock : 80 MHz, internal divided : 2 -> 2.5
    SysCtlClockSet(SYSCTL_OSC_MAIN | SYSCTL_USE_PLL |SYSCTL_XTAL_16MHZ | SYSCTL_SYSDIV_2_5);
}



/************************* system tick timer ************************************/

//increment value
volatile static uint32_t mili_tick = 0;

//systick ISR
//when define it instartup.c file, save 1 KBytes of RAM and increase speed of run
void SysTick_Handler(void)
{
    mili_tick++;


    //SD Card timeout calculating
	if(Timer1 > 0)
	{
		Timer1--;
	}
	if(Timer2 > 0)
	{
		Timer2--;
	}

}


void SysTick_Init(void)
{
    //disable system tick during the configuration
    SysTickDisable();
    //system clock = 80 MHz, 1 mSec = 1 KHz -> period = 79999 + 1
    SysTickPeriodSet((SysCtlClockGet() / 1000) - 1);
    
    //when define it instartup.c file, save 1 KBytes of RAM and increase speed of run
    //system tick interrupt service routine
    //SysTickIntRegister(SysTick_Handler);

    //enable system tick interrupt every 1 mili second 
    SysTickIntEnable();
    //enable system tick timer
    SysTickEnable();
}


uint32_t SysTick_GetTick(void)
{
    return mili_tick;
}


/**************************** Delay *******************************/

void Delay_ms(uint32_t dly_ms)
{
    uint32_t start_time;
    start_time = mili_tick;

    while((mili_tick - start_time) < dly_ms)
    {

    }
}



//delay micro second - timer 1 interrupt

static void Timer1_Init(void)
{
    //timer load value
    //system frequency = 80 MHz, 1 micro sencond -> load value - 1
    uint32_t load_value;
    load_value = 80 - 1;
    
    //enable timer 1 clock
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    //wait untill the clock is enable
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_TIMER0));

    //disable timer 0 before configuration
    TimerDisable(TIMER0_BASE, TIMER_A);
    //set timer mode as periodic
    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    //set clock source to system clock bus
    TimerClockSourceSet(TIMER0_BASE, TIMER_CLOCK_SYSTEM);
    // set prescaler to get 1 micro second counting steps
    TimerPrescaleSet(TIMER0_BASE, TIMER_A, load_value);
    //clear timer 0 overflow flag
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    //do not use timer interrupt
    //enable timer 0
    TimerEnable(TIMER0_BASE, TIMER_A);
}

//micro second delay

void Delay_us(uint32_t dly_us)
{
    //initialize and enable timer 0
    //up counting- 80 mhz , 79 prescaler
    Timer1_Init();

    while(TimerValueGet(TIMER0_BASE, TIMER_A) < dly_us)
    {

    }

    //disable timer 0
    TimerDisable(TIMER0_BASE, TIMER_A);
}