//2430 PAGE - esp_hw_support
#include "esp_sleep.h"
#include "esp_log.h"

#include "rtc_sleep.h"




static const char* TAG = "SEEP_SLEEP";

//RTC
//send data every 2 hours = 2*60*60 = 7200 -> usec : * 1000000
static const uint32_t SET_HOURS_EVERY_LOGING = (2ULL * 3600ULL * 1000000ULL);



//check for wake up reason
void  DEEP_SLEEP_CheckReason(void)
{
    //source of wakeup : external, timer, wifi, bluetooth, ...
    esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
    //wakeup reason
    switch(wakeup_reason)
    {
        case ESP_SLEEP_WAKEUP_TIMER :
            ESP_LOGI(TAG, "Wokeup from sleep is caused by internal timer!");
            break;
        default :
            ESP_LOGI(TAG, "wokeup from sleep is caused by power on or reset!");
    }

    //TODO : initializations and works
}


//set time to wakeup
void DEEP_SLEEP_SetTimerToWakeup(void)
{
    //TODO : initializations and works

    //set internal timer to wake up MCU for specific time duration
    ESP_LOGI(TAG, "DEEP SLEEP is occured for 2 hours!");
    esp_sleep_enable_timer_wakeup(SET_HOURS_EVERY_LOGING);
    //enter to deep sleep
    ESP_LOGI(TAG, "DEEP SLEPT!");
    esp_deep_sleep_start();
}
