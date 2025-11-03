/***********************************************************************************
Author      :     Laurent Folladore
Date        :     17.12.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     serial_dbg.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Output serial debug information on LEDs

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#include "serial_dbg.h"

#include "io.h"
#include "project.h"

#include <io430.h>


void serial_dbg_init(void) {
  CLR_SERIAL_DBG_OUT_REN();
  CLR_SERIAL_DBG_OUT_SEL();
  SET_SERIAL_DBG_OUT_DIR();
  SET_SERIAL_DBG_OUT_OUT();
}


void serial_dbg_send(uint8_t value) {
  LED_GREEN_ON();
  CLR_SERIAL_DBG_OUT_OUT();
  WAIT_US(SERIAL_DBG_BIT_DURATION_US);
  WAIT_US(SERIAL_DBG_BIT_DURATION_US);
  WAIT_US(SERIAL_DBG_BIT_DURATION_US);
  
  for (uint8_t i = 0; i < 8; i++) {      
    if (value & 0x80) {  
      LED_YELLOW_ON();       
      SET_SERIAL_DBG_OUT_OUT();
    } else {
      LED_YELLOW_ON();
      CLR_SERIAL_DBG_OUT_OUT();
    }
    WAIT_US(SERIAL_DBG_BIT_DURATION_US);
    LED_YELLOW_OFF();
    CLR_SERIAL_DBG_OUT_OUT();
    WAIT_MS(100);
    value <<= 1;        
  }
  
  LED_GREEN_OFF();
  SET_SERIAL_DBG_OUT_OUT();
  WAIT_US(SERIAL_DBG_BIT_DURATION_US);
}
