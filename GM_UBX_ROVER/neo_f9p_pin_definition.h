/***********************************************************************************
Author      :     Laurent Folladore
Date        :     09.09.2014
Filename    :     neo_f9p_pin_definition.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     GPS UBX NEO-F9P

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#ifndef __NEO_F9P_PIN_DEFINITION_H__
#define __NEO_F9P_PIN_DEFINITION_H__

// NAME           PORT  MSP_DIR  FUNC
//-----------------------------------
// UBX_EXTINT     P1.6  out      Unused
// UBX_PPS        P1.7  in       Time pulse
// UBX_nRESET     P2.0  out      Reset
// UBX_nSAFEBOOT  P2.1  out      Unused
// UBX_TX         P3.4  out      UART
// UBX_RX         P3.5  in       UART

#define UBX_EXTINT_BIT 6    
#define UBX_EXTINT_DIR P1DIR
#define UBX_EXTINT_OUT P1OUT
#define UBX_EXTINT_IN  P1IN 
#define UBX_EXTINT_SEL P1SEL
#define UBX_EXTINT_REN P1REN
#define SET_UBX_EXTINT_DIR() {UBX_EXTINT_DIR |= (1 << UBX_EXTINT_BIT);} 
#define CLR_UBX_EXTINT_DIR() {UBX_EXTINT_DIR &= ~(1 << UBX_EXTINT_BIT);}
#define SET_UBX_EXTINT_OUT() {UBX_EXTINT_OUT |= (1 << UBX_EXTINT_BIT);} 
#define CLR_UBX_EXTINT_OUT() {UBX_EXTINT_OUT &= ~(1 << UBX_EXTINT_BIT);}
#define GET_UBX_EXTINT_IN()  (UBX_EXTINT_IN & (1 << UBX_EXTINT_BIT))    
#define SET_UBX_EXTINT_SEL() {UBX_EXTINT_SEL |= (1 << UBX_EXTINT_BIT);} 
#define CLR_UBX_EXTINT_SEL() {UBX_EXTINT_SEL &= ~(1 << UBX_EXTINT_BIT);}
#define SET_UBX_EXTINT_REN() {UBX_EXTINT_REN |= (1 << UBX_EXTINT_BIT);} 
#define CLR_UBX_EXTINT_REN() {UBX_EXTINT_REN &= ~(1 << UBX_EXTINT_BIT);}

#define UBX_PPS_BIT 7
#define UBX_PPS_DIR P1DIR
#define UBX_PPS_OUT P1OUT
#define UBX_PPS_IN  P1IN
#define UBX_PPS_SEL P1SEL
#define UBX_PPS_REN P1REN
#define SET_UBX_PPS_DIR() {UBX_PPS_DIR |= (1 << UBX_PPS_BIT);} 
#define CLR_UBX_PPS_DIR() {UBX_PPS_DIR &= ~(1 << UBX_PPS_BIT);}
#define SET_UBX_PPS_OUT() {UBX_PPS_OUT |= (1 << UBX_PPS_BIT);} 
#define CLR_UBX_PPS_OUT() {UBX_PPS_OUT &= ~(1 << UBX_PPS_BIT);}
#define GET_UBX_PPS_IN()  (UBX_PPS_IN & (1 << UBX_PPS_BIT))    
#define SET_UBX_PPS_SEL() {UBX_PPS_SEL |= (1 << UBX_PPS_BIT);} 
#define CLR_UBX_PPS_SEL() {UBX_PPS_SEL &= ~(1 << UBX_PPS_BIT);}
#define SET_UBX_PPS_REN() {UBX_PPS_REN |= (1 << UBX_PPS_BIT);} 
#define CLR_UBX_PPS_REN() {UBX_PPS_REN &= ~(1 << UBX_PPS_BIT);}

#define UBX_nRESET_BIT 0
#define UBX_nRESET_DIR P2DIR
#define UBX_nRESET_OUT P2OUT
#define UBX_nRESET_IN P2IN
#define UBX_nRESET_SEL P2SEL
#define UBX_nRESET_REN P2REN
#define SET_UBX_nRESET_DIR() {UBX_nRESET_DIR |= (1 << UBX_nRESET_BIT);} 
#define CLR_UBX_nRESET_DIR() {UBX_nRESET_DIR &= ~(1 << UBX_nRESET_BIT);}
#define SET_UBX_nRESET_OUT() {UBX_nRESET_OUT |= (1 << UBX_nRESET_BIT);} 
#define CLR_UBX_nRESET_OUT() {UBX_nRESET_OUT &= ~(1 << UBX_nRESET_BIT);}
#define GET_UBX_nRESET_IN()  (UBX_nRESET_IN & (1 << UBX_nRESET_BIT))    
#define SET_UBX_nRESET_SEL() {UBX_nRESET_SEL |= (1 << UBX_nRESET_BIT);} 
#define CLR_UBX_nRESET_SEL() {UBX_nRESET_SEL &= ~(1 << UBX_nRESET_BIT);}
#define SET_UBX_nRESET_REN() {UBX_nRESET_REN |= (1 << UBX_nRESET_BIT);} 
#define CLR_UBX_nRESET_REN() {UBX_nRESET_REN &= ~(1 << UBX_nRESET_BIT);}

#define UBX_nSAFEBOOT_BIT 1
#define UBX_nSAFEBOOT_DIR P2DIR
#define UBX_nSAFEBOOT_OUT P2OUT
#define UBX_nSAFEBOOT_IN  P2IN
#define UBX_nSAFEBOOT_SEL P2SEL
#define UBX_nSAFEBOOT_REN P2REN
#define SET_UBX_nSAFEBOOT_DIR() {UBX_nSAFEBOOT_DIR |= (1 << UBX_nSAFEBOOT_BIT);}      
#define CLR_UBX_nSAFEBOOT_DIR() {UBX_nSAFEBOOT_DIR &= ~(1 << UBX_nSAFEBOOT_BIT);}     
#define SET_UBX_nSAFEBOOT_OUT() {UBX_nSAFEBOOT_OUT |= (1 << UBX_nSAFEBOOT_BIT);}      
#define CLR_UBX_nSAFEBOOT_OUT() {UBX_nSAFEBOOT_OUT &= ~(1 << UBX_nSAFEBOOT_BIT);}     
#define GET_UBX_nSAFEBOOT_IN()  (UBX_nSAFEBOOT_IN & (1 << UBX_nSAFEBOOT_BIT))         
#define SET_UBX_nSAFEBOOT_SEL() {UBX_nSAFEBOOT_SEL |= (1 << UBX_nSAFEBOOT_BIT);}      
#define CLR_UBX_nSAFEBOOT_SEL() {UBX_nSAFEBOOT_SEL &= ~(1 << UBX_nSAFEBOOT_BIT);}     
#define SET_UBX_nSAFEBOOT_REN() {UBX_nSAFEBOOT_REN |= (1 << UBX_nSAFEBOOT_BIT);}      
#define CLR_UBX_nSAFEBOOT_REN() {UBX_nSAFEBOOT_REN &= ~(1 << UBX_nSAFEBOOT_BIT);}     

#define UBX_TX_BIT 4
#define UBX_TX_DIR P3DIR
#define UBX_TX_OUT P3OUT
#define UBX_TX_IN  P3IN
#define UBX_TX_SEL P3SEL
#define UBX_TX_REN P3REN
#define SET_UBX_TX_DIR() {UBX_TX_DIR |= (1 << UBX_TX_BIT);} 
#define CLR_UBX_TX_DIR() {UBX_TX_DIR &= ~(1 << UBX_TX_BIT);}
#define SET_UBX_TX_OUT() {UBX_TX_OUT |= (1 << UBX_TX_BIT);} 
#define CLR_UBX_TX_OUT() {UBX_TX_OUT &= ~(1 << UBX_TX_BIT);}
#define GET_UBX_TX_IN()  (UBX_TX_IN & (1 << UBX_TX_BIT))    
#define SET_UBX_TX_REN() {UBX_TX_REN |= (1 << UBX_TX_BIT);} 
#define CLR_UBX_TX_REN() {UBX_TX_REN &= ~(1 << UBX_TX_BIT);}

#define UBX_RX_BIT 5    
#define UBX_RX_DIR P3DIR
#define UBX_RX_OUT P3OUT
#define UBX_RX_IN  P3IN 
#define UBX_RX_SEL P3SEL
#define UBX_RX_REN P3REN
#define SET_UBX_RX_DIR() {UBX_RX_DIR |= (1 << UBX_RX_BIT);}  
#define CLR_UBX_RX_DIR() {UBX_RX_DIR &= ~(1 << UBX_RX_BIT);} 
#define SET_UBX_RX_OUT() {UBX_RX_OUT |= (1 << UBX_RX_BIT);}  
#define CLR_UBX_RX_OUT() {UBX_RX_OUT &= ~(1 << UBX_RX_BIT);} 
#define GET_UBX_RX_IN()  (UBX_RX_IN & (1 << UBX_RX_BIT))     
#define SET_UBX_RX_SEL() {UBX_RX_SEL |= (1 << UBX_RX_BIT);}  
#define CLR_UBX_RX_SEL() {UBX_RX_SEL &= ~(1 << UBX_RX_BIT);} 
#define SET_UBX_RX_REN() {UBX_RX_REN |= (1 << UBX_RX_BIT);}  
#define CLR_UBX_RX_REN() {UBX_RX_REN &= ~(1 << UBX_RX_BIT);} 


#endif // __NEO_F9P_PIN_DEFINITION_H__
