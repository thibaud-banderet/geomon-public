/***********************************************************************************
Author      :     Folladore Laurent
Date        :     25.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     timer.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Timer

Project     :     GEOMON

Copyright   :     MIS-DC
************************************************************************************/

#ifndef __TIMER_H__
#define __TIMER_H__


#include <stdint.h>
#include <stdbool.h>


typedef void (*timerCallback_t)(void);


/**
 * Starts the T1 timer
 * @param timeoutMs how many ms before the timer calls callback
 * @param callback the function to be called once the timer finishes
 */
void timer_start_t1(uint16_t timeoutMs, timerCallback_t callback);


/**
 * Stops the T1 timer
 */
void timer_stop_t1(void);


/**
 * Checks whether the T1 timer has occured yet
 * @return true if the T1 timer has occured, false otherwise
 */
bool timer_has_t1_timeout_occured(void);


/**
 * Clears the timer T1 occured variable
 * This should be called once the T1 timer finished
 */
void timer_clear_t1_timeout_occured(void);


/** 
 * Starts the T2 timer
 * @param timeoutMinute how many min before the timer calls callback
 * @param callbackNew the function to be called
 * @param freqDividedBy8 whether the frequency is divided by 8 (sleep mode)
 */
void timer_start_t2(uint16_t timeoutMinute, timerCallback_t callbackNew, bool freqDividedBy8);


/**
 * Checks whether the T2 timer has occured yet
 * @return true if the T2 timer has occured, false otherwise
 */
bool timer_has_t2_timeout_occured(void);


/**
 * Starts a timer that triggers every timeoutCount seconds
 * @param timeoutCount how many seconds the interval is
 * @param callback the function to be called every timeoutCount seconds
 */
void timer_start_interval_wdt(uint16_t timeoutCount, timerCallback_t callback);


/**
 * Stops the interval timer
 */
void timer_stop_interval_wdt(void);


#endif // __TIMER_H__
