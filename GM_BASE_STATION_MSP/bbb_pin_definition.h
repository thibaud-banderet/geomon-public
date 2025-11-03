/***********************************************************************************
Author      :     Laurent Folladore
Date        :     09.10.2014
Filename    :     bbb_pin_definition.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     BBB

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#ifndef __BBB_PIN_DEFINITION_H__
#define __BBB_PIN_DEFINITION_H__

// NAME           PORT  MSP_DIR  FUNC
//-----------------------------------
// BBB_IO0        P1.1  in
// BBB_IO1        P1.2  in
// BBB_nSYS_RESET P1.3  out
// BBB_nRTS       P1.4  ???
// BBB_nCTS       P1.5  ???
// BBB_TX         P3.4  out      UART
// BBB_RX         P3.5  in       UART

#define BBB_IO0_BIT 1
#define BBB_IO0_DIR P1DIR
#define BBB_IO0_OUT P1OUT
#define BBB_IO0_IN  P1IN
#define BBB_IO0_SEL P1SEL
#define BBB_IO0_REN P1REN
#define SET_BBB_IO0_DIR() {BBB_IO0_DIR |= (1 << BBB_IO0_BIT);} 
#define CLR_BBB_IO0_DIR() {BBB_IO0_DIR &= ~(1 << BBB_IO0_BIT);}
#define SET_BBB_IO0_OUT() {BBB_IO0_OUT |= (1 << BBB_IO0_BIT);} 
#define CLR_BBB_IO0_OUT() {BBB_IO0_OUT &= ~(1 << BBB_IO0_BIT);}
#define GET_BBB_IO0_IN()  (BBB_IO0_IN & (1 << BBB_IO0_BIT))    
#define SET_BBB_IO0_REN() {BBB_IO0_REN |= (1 << BBB_IO0_BIT);} 
#define CLR_BBB_IO0_REN() {BBB_IO0_REN &= ~(1 << BBB_IO0_BIT);}

#define BBB_IO1_BIT 2
#define BBB_IO1_DIR P1DIR
#define BBB_IO1_OUT P1OUT
#define BBB_IO1_IN  P1IN
#define BBB_IO1_SEL P1SEL
#define BBB_IO1_REN P1REN
#define SET_BBB_IO1_DIR() {BBB_IO1_DIR |= (1 << BBB_IO1_BIT);} 
#define CLR_BBB_IO1_DIR() {BBB_IO1_DIR &= ~(1 << BBB_IO1_BIT);}
#define SET_BBB_IO1_OUT() {BBB_IO1_OUT |= (1 << BBB_IO1_BIT);} 
#define CLR_BBB_IO1_OUT() {BBB_IO1_OUT &= ~(1 << BBB_IO1_BIT);}
#define GET_BBB_IO1_IN()  (BBB_IO1_IN & (1 << BBB_IO1_BIT))    
#define SET_BBB_IO1_REN() {BBB_IO1_REN |= (1 << BBB_IO1_BIT);} 
#define CLR_BBB_IO1_REN() {BBB_IO1_REN &= ~(1 << BBB_IO1_BIT);}

#define BBB_nSYS_RESET_BIT 3
#define BBB_nSYS_RESET_DIR P1DIR
#define BBB_nSYS_RESET_OUT P1OUT
#define BBB_nSYS_RESET_IN  P1IN
#define BBB_nSYS_RESET_SEL P1SEL
#define BBB_nSYS_RESET_REN P1REN
#define SET_BBB_nSYS_RESET_DIR() {BBB_nSYS_RESET_DIR |= (1 << BBB_nSYS_RESET_BIT);} 
#define CLR_BBB_nSYS_RESET_DIR() {BBB_nSYS_RESET_DIR &= ~(1 << BBB_nSYS_RESET_BIT);}
#define SET_BBB_nSYS_RESET_OUT() {BBB_nSYS_RESET_OUT |= (1 << BBB_nSYS_RESET_BIT);} 
#define CLR_BBB_nSYS_RESET_OUT() {BBB_nSYS_RESET_OUT &= ~(1 << BBB_nSYS_RESET_BIT);}
#define GET_BBB_nSYS_RESET_IN()  (BBB_nSYS_RESET_IN & (1 << BBB_nSYS_RESET_BIT))    
#define SET_BBB_nSYS_RESET_REN() {BBB_nSYS_RESET_REN |= (1 << BBB_nSYS_RESET_BIT);} 
#define CLR_BBB_nSYS_RESET_REN() {BBB_nSYS_RESET_REN &= ~(1 << BBB_nSYS_RESET_BIT);}

#define BBB_nRTS_BIT 4
#define BBB_nRTS_DIR P1DIR
#define BBB_nRTS_OUT P1OUT
#define BBB_nRTS_IN  P1IN
#define BBB_nRTS_SEL P1SEL
#define BBB_nRTS_REN P1REN
#define SET_BBB_nRTS_DIR() {BBB_nRTS_DIR |= (1 << BBB_nRTS_BIT);} 
#define CLR_BBB_nRTS_DIR() {BBB_nRTS_DIR &= ~(1 << BBB_nRTS_BIT);}
#define SET_BBB_nRTS_OUT() {BBB_nRTS_OUT |= (1 << BBB_nRTS_BIT);} 
#define CLR_BBB_nRTS_OUT() {BBB_nRTS_OUT &= ~(1 << BBB_nRTS_BIT);}
#define GET_BBB_nRTS_IN()  (BBB_nRTS_IN & (1 << BBB_nRTS_BIT))    
#define SET_BBB_nRTS_REN() {BBB_nRTS_REN |= (1 << BBB_nRTS_BIT);} 
#define CLR_BBB_nRTS_REN() {BBB_nRTS_REN &= ~(1 << BBB_nRTS_BIT);}

#define BBB_nCTS_BIT 5
#define BBB_nCTS_DIR P1DIR
#define BBB_nCTS_OUT P1OUT
#define BBB_nCTS_IN  P1IN
#define BBB_nCTS_SEL P1SEL
#define BBB_nCTS_REN P1REN
#define SET_BBB_nCTS_DIR() {BBB_nCTS_DIR |= (1 << BBB_nCTS_BIT);} 
#define CLR_BBB_nCTS_DIR() {BBB_nCTS_DIR &= ~(1 << BBB_nCTS_BIT);}
#define SET_BBB_nCTS_OUT() {BBB_nCTS_OUT |= (1 << BBB_nCTS_BIT);} 
#define CLR_BBB_nCTS_OUT() {BBB_nCTS_OUT &= ~(1 << BBB_nCTS_BIT);}
#define GET_BBB_nCTS_IN()  (BBB_nCTS_IN & (1 << BBB_nCTS_BIT))    
#define SET_BBB_nCTS_REN() {BBB_nCTS_REN |= (1 << BBB_nCTS_BIT);} 
#define CLR_BBB_nCTS_REN() {BBB_nCTS_REN &= ~(1 << BBB_nCTS_BIT);}

#define BBB_TX_BIT 4
#define BBB_TX_DIR P3DIR
#define BBB_TX_OUT P3OUT
#define BBB_TX_IN  P3IN
#define BBB_TX_SEL P3SEL
#define BBB_TX_REN P3REN
#define SET_BBB_TX_DIR() {BBB_TX_DIR |= (1 << BBB_TX_BIT);} 
#define CLR_BBB_TX_DIR() {BBB_TX_DIR &= ~(1 << BBB_TX_BIT);}
#define SET_BBB_TX_OUT() {BBB_TX_OUT |= (1 << BBB_TX_BIT);} 
#define CLR_BBB_TX_OUT() {BBB_TX_OUT &= ~(1 << BBB_TX_BIT);}
#define GET_BBB_TX_IN()  (BBB_TX_IN & (1 << BBB_TX_BIT))    
#define SET_BBB_TX_REN() {BBB_TX_REN |= (1 << BBB_TX_BIT);} 
#define CLR_BBB_TX_REN() {BBB_TX_REN &= ~(1 << BBB_TX_BIT);}

#define BBB_RX_BIT 5    
#define BBB_RX_DIR P3DIR
#define BBB_RX_OUT P3OUT
#define BBB_RX_IN  P3IN 
#define BBB_RX_SEL P3SEL
#define BBB_RX_REN P3REN
#define SET_BBB_RX_DIR() {BBB_RX_DIR |= (1 << BBB_RX_BIT);}  
#define CLR_BBB_RX_DIR() {BBB_RX_DIR &= ~(1 << BBB_RX_BIT);} 
#define SET_BBB_RX_OUT() {BBB_RX_OUT |= (1 << BBB_RX_BIT);}  
#define CLR_BBB_RX_OUT() {BBB_RX_OUT &= ~(1 << BBB_RX_BIT);} 
#define GET_BBB_RX_IN()  (BBB_RX_IN & (1 << BBB_RX_BIT))     
#define SET_BBB_RX_SEL() {BBB_RX_SEL |= (1 << BBB_RX_BIT);}  
#define CLR_BBB_RX_SEL() {BBB_RX_SEL &= ~(1 << BBB_RX_BIT);} 
#define SET_BBB_RX_REN() {BBB_RX_REN |= (1 << BBB_RX_BIT);}  
#define CLR_BBB_RX_REN() {BBB_RX_REN &= ~(1 << BBB_RX_BIT);} 


#endif // __BBB_PIN_DEFINITION_H__
