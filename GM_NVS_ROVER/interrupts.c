/*******************************************************************************
Author      :     Folladore Laurent
Date        :     19.09.2014
Filename    :     interrupts.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Interrupts centralization

Project     :     GEOMON

Copyright   :     MIS-DC
*******************************************************************************/

#include "interrupts.h"

#include <io430.h>


#pragma vector=USCIAB0RX_VECTOR
__interrupt void USCIAB0RX_isr(void) {
  if (IE2_bit.UCA0RXIE && IFG2_bit.UCA0RXIFG) {
    UCA0RX_isr();
  }
  if (IE2_bit.UCB0RXIE && IFG2_bit.UCB0RXIFG) {
    UCB0RX_isr();
  }
  
  __low_power_mode_off_on_exit();
}


#pragma vector=USCIAB0TX_VECTOR
__interrupt void USCIAB0TX_isr(void) {
  if (IE2_bit.UCA0TXIE && IFG2_bit.UCA0TXIFG) {
    UCA0TX_isr();
  }
  if (IE2_bit.UCB0TXIE && IFG2_bit.UCB0TXIFG) {
    UCB0TX_isr();
  }
  
  __low_power_mode_off_on_exit();  
}


#pragma vector=USCIAB1RX_VECTOR
__interrupt void USCIAB1RX_isr(void) {
  if (UC1IE_bit.UCA1RXIE && UC1IFG_bit.UCA1RXIFG) {
    UCA1RX_isr();
  }
  if (UC1IE_bit.UCB1RXIE && UC1IFG_bit.UCB1RXIFG) {
    UCB1RX_isr();
  }
  
  __low_power_mode_off_on_exit();
}


#pragma vector=USCIAB1TX_VECTOR
__interrupt void USCIAB1TX_isr(void) {
  if (UC1IE_bit.UCA1TXIE && UC1IFG_bit.UCA1TXIFG) {
    UCA1TX_isr();
  }
  if (UC1IE_bit.UCB1TXIE && UC1IFG_bit.UCB1TXIFG) {
    UCB1TX_isr();
  }
  
  __low_power_mode_off_on_exit();  
}


// P1 
#pragma vector=PORT1_VECTOR
__interrupt void PORT1_isr(void) {
  if (P1IE_bit.P0 && P1IFG_bit.P0) {
    P1IFG_bit.P0 = 0;
    P1_0_isr();
  }

  if (P1IE_bit.P1 && P1IFG_bit.P1) {
    P1IFG_bit.P1 = 0;
    P1_1_isr();
  }
  
  if (P1IE_bit.P2 && P1IFG_bit.P2) {
    P1IFG_bit.P2 = 0;
    P1_2_isr();
  }

  if (P1IE_bit.P3 && P1IFG_bit.P3) {
    P1IFG_bit.P3 = 0;
    P1_3_isr();
  }

  if (P1IE_bit.P4 && P1IFG_bit.P4) {
    P1IFG_bit.P4 = 0;
    P1_4_isr();
  }
  
  if (P1IE_bit.P5 && P1IFG_bit.P5) {
    P1IFG_bit.P5 = 0;
    P1_5_isr();
  }  
  
  if (P1IE_bit.P6 && P1IFG_bit.P6) {
    P1IFG_bit.P6 = 0;
    P1_6_isr();
  }

  if (P1IE_bit.P7 && P1IFG_bit.P7) {
    P1IFG_bit.P7 = 0;
    P1_7_isr();
  }
  __low_power_mode_off_on_exit();  
}


// P2 
#pragma vector=PORT2_VECTOR
__interrupt void PORT2_isr(void) {
  if (P2IE_bit.P0 && P2IFG_bit.P0) {
    P2IFG_bit.P0 = 0;
    P2_0_isr();
  }

  if (P2IE_bit.P1 && P2IFG_bit.P1) {
    P2IFG_bit.P1 = 0;
    P2_1_isr();
  }
  
  if (P2IE_bit.P2 && P2IFG_bit.P2) {
    P2IFG_bit.P2 = 0;
    P2_2_isr();
  }

  if (P2IE_bit.P3 && P2IFG_bit.P3) {
    P2IFG_bit.P3 = 0;
    P2_3_isr();
  }

  if (P2IE_bit.P4 && P2IFG_bit.P4) {
    P2IFG_bit.P4 = 0;
    P2_4_isr();
  }
  
  if (P2IE_bit.P5 && P2IFG_bit.P5) {
    P2IFG_bit.P5 = 0;
    P2_5_isr();
  }  
  
  if (P2IE_bit.P6 && P2IFG_bit.P6) {
    P2IFG_bit.P6 = 0;
    P2_6_isr();
  }

  if (P2IE_bit.P7 && P2IFG_bit.P7) {
    P2IFG_bit.P7 = 0;
    P2_7_isr();
  }
  __low_power_mode_off_on_exit();  
}