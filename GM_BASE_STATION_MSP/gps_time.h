/***********************************************************************************
Author      :     Banderet Thibaud
Date        :     30.10.2024
Filename    :     gps_time.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     GPS time

Project     :     GEOMON

Copyright   :     MIS-DC
************************************************************************************/

#ifndef __GPS_TIME_H__
#define __GPS_TIME_H__


#include <stdint.h>


/**
 * Gets the time in seconds since epoch from GPS data
 * @param data the GPS data to get the time from
 * @return the time in seconds since epoch, 0 if error
 */
uint32_t gps_time_get(uint8_t* data);


#endif // __GPS_TIME_H__
