/*******************************************************************************
Author      :     Folladore Laurent
Date        :     16.09.2014
Filename    :     util.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Utilities

Project     :     GEOMON

Copyright   :     MIS-DC
*******************************************************************************/

#ifndef __UTIL_H__
#define __UTIL_H__

#include "project.h"
#include "serial_dbg.h"


#define RESET() {WDTCTL = 0xDEAD;}

//#define TRAP(x) {WDTCTL = WDTPW + WDTHOLD; __disable_interrupt(); system_low_power(); serial_dbg_init(); while(1) {serial_dbg_send((x)); WAIT_MS(2);};}
#define TRAP(x) RESET()

#define ASSERT(x, y) {if (!(x)) {TRAP((y));}}

#define MIN(x, y) ((x) < (y) ? (x) : (y))
#define MAX(x, y) ((x) > (y) ? (x) : (y))


#endif // __UTIL_H__
