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

// NAME              PORT  MSP_DIR  FUNC
//--------------------------------------
// SERIAL_DBG_OUT    P6.2  out             // RED LED

#define SERIAL_DBG_OUT_BIT 2
#define SERIAL_DBG_OUT_DIR P6DIR
#define SERIAL_DBG_OUT_OUT P6OUT
#define SERIAL_DBG_OUT_IN  P6IN 
#define SERIAL_DBG_OUT_SEL P6SEL
#define SERIAL_DBG_OUT_REN P6REN
#define SET_SERIAL_DBG_OUT_DIR() {SERIAL_DBG_OUT_DIR |= (1 << SERIAL_DBG_OUT_BIT);} 
#define CLR_SERIAL_DBG_OUT_DIR() {SERIAL_DBG_OUT_DIR &= ~(1 << SERIAL_DBG_OUT_BIT);}
#define SET_SERIAL_DBG_OUT_OUT() {SERIAL_DBG_OUT_OUT |= (1 << SERIAL_DBG_OUT_BIT);} 
#define CLR_SERIAL_DBG_OUT_OUT() {SERIAL_DBG_OUT_OUT &= ~(1 << SERIAL_DBG_OUT_BIT);}
#define GET_SERIAL_DBG_OUT_IN()  (SERIAL_DBG_OUT_IN & (1 << SERIAL_DBG_OUT_BIT))    
#define SET_SERIAL_DBG_OUT_SEL() {SERIAL_DBG_OUT_SEL |= (1 << SERIAL_DBG_OUT_BIT);} 
#define CLR_SERIAL_DBG_OUT_SEL() {SERIAL_DBG_OUT_SEL &= ~(1 << SERIAL_DBG_OUT_BIT);}
#define SET_SERIAL_DBG_OUT_REN() {SERIAL_DBG_OUT_REN |= (1 << SERIAL_DBG_OUT_BIT);} 
#define CLR_SERIAL_DBG_OUT_REN() {SERIAL_DBG_OUT_REN &= ~(1 << SERIAL_DBG_OUT_BIT);}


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
