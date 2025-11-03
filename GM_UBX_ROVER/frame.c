/***********************************************************************************
Author      :     Folladore Laurent
Date        :     25.09.2014
Filename    :     frame.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Frame

Project     :     GEOMON

Copyright   :     MIS-DC
************************************************************************************/

#include "frame.h"

#include <string.h>

frame_t frame;


void frame_init(uint8_t gpsId) {
  frame.state = FS_FREE;
  frame.action.byte = 0;
  memset(frame.data, 0, sizeof(frame.data));
  frame.data[FRAME_GPS_ID_INDEX] = gpsId;
}
