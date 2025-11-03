/***********************************************************************************
Author      :     Michel Demierre
Date        :     22.02.2013
Modified    :     Laurent Folladore
Date        :     29.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     rv_3049_c2.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     RTC RV-3049-C2

Project     :     GEOMON

Copyright   :     Motilis Medica SA
************************************************************************************/

#ifndef __RV_3049_C2_H__
#define __RV_3049_C2_H__


#include <stdint.h>


struct time_t {
  uint8_t seconds;
  uint8_t minutes;
  uint8_t hours; 
  uint8_t days;
  uint8_t weekdays;
  uint8_t months;
  uint8_t years;
};

typedef void (*rtc_callback_t)(void);


/**
 * Initializes the RTC port
 */
void rtc_port_init(void);


/**
 * Initializes the RTC
 */
uint8_t rtc_init(void);


/**
 * Sets a timer with ID 1 which will call a function when it finishes
 * @param timeoutMinute how many minutes before callback gets called
 * @param callback the function to call when the timer finishes
 */
void rtc_set_soft_timer1(uint16_t timeoutMinute, rtc_callback_t callback);


/**
 * Sets a timer with ID 2 which will call a function when it finishes
 * @param timeoutMinute how many minutes before callback gets called
 * @param callback the function to call when the timer finishes
 */
void rtc_set_soft_timer2(uint16_t timeoutMinute, rtc_callback_t callback);


/**
 * Clears the timer with ID 2, effectively acting as if the timer was never started
 */
void rtc_clr_soft_timer2(void);


/**
 * Clears RTC interrupt flags, this has to be called after the timer finishes to cleanup
 */
void rtc_clear_int_flags(void); 


/**
 * Handles callback calling when an interrupt triggers this function
 * due to a timer finishing
 */
void rtc_nint_isr(void);


#endif // __RV_3049_C2_H__