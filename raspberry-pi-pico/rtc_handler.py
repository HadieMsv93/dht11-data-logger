from machine import RTC


rtc = RTC()


#check the flag
timer_flag = 0

#RTC ISR
def RTC_IRQHandler():
		
    timer_flag = 1

    #clear status flag

    #wait for finish the write operation


#set time and calender
#DateTime Tuple : (year, month, day, hour, minute, second)
def RTC_Init(timeDate):

    #set tima and calender
    rtc.init(timeDate)
    #Enable RTC Alarm Interrupt
    rtc.irq(rtc.ALARM0, handler=RTC_IRQHandler)


def RTC_DateTimeGet():

    #get a DateTime Tuple : (year, month, day, hour, minute, second)
    timeDate = rtc.now()

    return timeDate


#Alarm
def RTC_AlarmCountSet(DtaeTime):
    rtc.alarm(DtaeTime, repeat=False)
    

#true or false
def RTC_AlarmCountIsMatch():
    return timer_flag


def RTC_AlarmClearFlag():
    timer_flag = 0