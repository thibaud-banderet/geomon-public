/*******************************************************************************
Author      :     Brunner Nicolas
Date        :     22.10.2012
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     uart.h

Modified by :     Folladore Laurent
Date        :     11.09.2014
Mod.cations :     Adaptation to msp430

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     interface for driving UART

Project     :     CTI_YLX

Copyright   :     MIS-DC
*******************************************************************************/

#ifndef __UART_H__
#define __UART_H__


typedef enum {
  UART_9600   = 0,
  UART_19200  = 1,
  UART_38400  = 2,
  UART_57600  = 3,
  UART_115200 = 4
} baudrate_t;


typedef enum {PARITY_NONE, PARITY_EVEN, PARITY_ODD} parity_t;

typedef enum {STOP_BITS_1, STOP_BITS_2} stop_bits_t;

typedef void (*uart_callback_t)(void);


#endif // __UART_H__
