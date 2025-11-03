/*******************************************************************************
Author      :     Folladore Laurent
Date        :     19.09.2014
Filename    :     interrupts.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Interrupts centralization

Project     :     GEOMON

Copyright   :     MIS-DC
*******************************************************************************/

#ifndef __INTERRUPTS_H__
#define __INTERRUPTS_H__


#include "bbb_uart.h"
#include "rm1.h"
#include "rm1_uart.h"
#include "rv_3049_c2.h"


// UCA0 -> BBB
#define UCA0RX_isr() bbb_uart_rx_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define UCA0TX_isr() bbb_uart_tx_isr() // Left blank if not used (IE shouldn't be enabled !!!)

// UCB0 -> 
#define UCB0RX_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define UCB0TX_isr() // Left blank if not used (IE shouldn't be enabled !!!)

// UCA1 -> ISM
#define UCA1RX_isr() rm1_uart_rx_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define UCA1TX_isr() rm1_uart_tx_isr() // Left blank if not used (IE shouldn't be enabled !!!)

// UCB1 -> Flash
#define UCB1RX_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define UCB1TX_isr() // Left blank if not used (IE shouldn't be enabled !!!)

// P1
#define P1_0_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P1_1_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P1_2_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P1_3_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P1_4_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P1_5_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P1_6_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P1_7_isr() // Left blank if not used (IE shouldn't be enabled !!!)

// P2
#define P2_0_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P2_1_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P2_2_isr() rm1_gpio0_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P2_3_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P2_4_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P2_5_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P2_6_isr() rtc_nint_isr() // Left blank if not used (IE shouldn't be enabled !!!)
#define P2_7_isr() // Left blank if not used (IE shouldn't be enabled !!!)


#endif // __INTERRUPTS_H__
