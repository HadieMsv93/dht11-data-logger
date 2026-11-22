from machine import RTC


class real_time:

    #DateTime Tuple : (year, month, day, hour, minute, second)
    def __init__(self, timeDate):

        self.rtc = RTC()

        #check the flag
        self.timer_flag = 0

        #set tima and calender
        self.rtc.init(timeDate)
        #Enable RTC Alarm Interrupt
        self.rtc.irq(self.rtc.ALARM0, handler=self.RTC_IRQHandler)


    #RTC ISR
    def RTC_IRQHandler(self):
            
        self.timer_flag = 1

        #clear status flag
        #wait for finish the write operation


    def RTC_DateTimeGet(self):

        #get a DateTime Tuple : (year, month, day, hour, minute, second)
        timeDate = self.rtc.now()

        return timeDate


    #Alarm
    def RTC_AlarmCountSet(self, DtaeTime):
        self.rtc.alarm(DtaeTime, repeat=False)
        

    #true or false
    def RTC_AlarmCountIsMatch(self):
        return self.timer_flag


    def RTC_AlarmClearFlag(self):
        self.timer_flag = 0