/***********************************************************************************
Author      :     Laurent Folladore
Date        :     17.12.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     serial_dbg.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Output serial debug information on LEDs

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#ifndef __SERIAL_DBG_H__
#define __SERIAL_DBG_H__

#include <stdint.h>


#define SERIAL_DBG_BIT_DURATION_US 1000000  // 104us => 9600bps


/**
 * Initializes the serial debugging output, currently this corresponds to the red LED
 */
void serial_dbg_init(void);


/**
 * Sends a value to the serial debugging output
 * @param value the value to send
 */
void serial_dbg_send(uint8_t value);


#endif // __SERIAL_DBG_H__
