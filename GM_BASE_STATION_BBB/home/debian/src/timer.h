/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     11.08.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     timer.h

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Timer functions

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#ifndef __TIMER_H__
#define __TIMER_H__

#include <stdint.h>


typedef enum {
  TIMER0 = 0,
  TIMER1 = 1,
  TIMER_MAX = TIMER1,
} timer_id_t;


typedef void (*timer_callback_t)(timer_id_t);


/**
 * Initializes a timer with a specific callback function
 * @param timerId the ID of the timer to initialize
 * @param callbackNew function called when the timer finishes without timer_stop, should only use async-signal-safe functions
 */
void timer_init(timer_id_t timerId, timer_callback_t callbackNew);


/**
 * Starts a timer for a given duration
 * @param timerId the ID of the timer to start
 * @param durationUs the duration for which the timer will run
 */
void timer_start(timer_id_t timerId, uint32_t durationUs);


#endif // __TIMER_H__ 
