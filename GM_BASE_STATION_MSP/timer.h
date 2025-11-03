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


#include <stdbool.h>
#include <stdint.h>


typedef void (*timer_callback_t)(void);


/**
 * Starts the T1 timer
 * @param timeoutMsNew how many ms before the timer calls callback
 * @param callbackNew the function to be called once the timer finishes
 */
void timer_start_t1(uint16_t timeoutMsNew, timer_callback_t callbackNew);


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
 * Starts the T2 timer with a 1 second timeout
 * @param secondCallbackNew the function to be called
 */
void timer_start_t2(timer_callback_t secondCallbackNew);


/**
 * Starts the T2 timer
 * @param timeoutSNew how many s before the timer calls callback
 * @param callbackNew the function to be called once the timer finishes
 */
void timer_start_timeout_t2(uint16_t timeoutSNew, timer_callback_t callbackNew);


/**
 * Removes the T2 timer callback
 * This effectively stops the timer
 */
void timer_stop_timeout_t2(void);


#endif // __TIMER_H__
