/*******************************************************************************
Author      :     Folladore Laurent
Date        :     16.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     util.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Utilities

Project     :     GEOMON

Copyright   :     MIS-DC
*******************************************************************************/

#ifndef __UTIL_H__
#define __UTIL_H__


#include "bbb.h"
#include "project.h"
#include "serial_dbg.h"


#define RESET() {bbb_send_shutdown(); WDTCTL = 0xDEAD;}

//#define TRAP(x, y, z) {WDTCTL = WDTPW + WDTHOLD; __disable_interrupt(); serial_dbg_init(); while(1) {serial_dbg_send((x)); WAIT_MS(2000); serial_dbg_send((y)); WAIT_MS(2000); serial_dbg_send((z)); WAIT_MS(2000);};}
#define TRAP(x, y, z) RESET()

#define ASSERT(x, y) {if (!(x)) {TRAP(y, 0, 0);}}

#define MIN(x, y) ((x) < (y) ? (x) : (y))
#define MAX(x, y) ((x) > (y) ? (x) : (y))


#endif // __UTIL_H__
