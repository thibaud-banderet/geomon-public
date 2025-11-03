/***********************************************************************************
Author      :     Laurent Folladore
Date        :     09.09.2014
Filename    :     nv08c_csm_pin_definition.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     GPS NVS NV08C-CSM

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#ifndef __NV08C_CSM_PIN_DEFINITION_H__
#define __NV08C_CSM_PIN_DEFINITION_H__

// NAME           PORT  MSP_DIR  FUNC
//-----------------------------------
// NVS_ANTFLAG    P1.6  in
// NVS_PPS        P1.7  in
// NVS_nRESET     P2.0  out
// NVS_SLEEPFLAG  P2.1  in
// NVS_TX         P3.4  out      UART
// NVS_RX         P3.5  in       UART

#define NVS_ANTFLAG_BIT 6    
#define NVS_ANTFLAG_DIR P1DIR
#define NVS_ANTFLAG_OUT P1OUT
#define NVS_ANTFLAG_IN  P1IN 
#define NVS_ANTFLAG_SEL P1SEL
#define NVS_ANTFLAG_REN P1REN
#define SET_NVS_ANTFLAG_DIR() {NVS_ANTFLAG_DIR |= (1 << NVS_ANTFLAG_BIT);} 
#define CLR_NVS_ANTFLAG_DIR() {NVS_ANTFLAG_DIR &= ~(1 << NVS_ANTFLAG_BIT);}
#define SET_NVS_ANTFLAG_OUT() {NVS_ANTFLAG_OUT |= (1 << NVS_ANTFLAG_BIT);} 
#define CLR_NVS_ANTFLAG_OUT() {NVS_ANTFLAG_OUT &= ~(1 << NVS_ANTFLAG_BIT);}
#define GET_NVS_ANTFLAG_IN()  (NVS_ANTFLAG_IN & (1 << NVS_ANTFLAG_BIT))    
#define SET_NVS_ANTFLAG_SEL() {NVS_ANTFLAG_SEL |= (1 << NVS_ANTFLAG_BIT);} 
#define CLR_NVS_ANTFLAG_SEL() {NVS_ANTFLAG_SEL &= ~(1 << NVS_ANTFLAG_BIT);}
#define SET_NVS_ANTFLAG_REN() {NVS_ANTFLAG_REN |= (1 << NVS_ANTFLAG_BIT);} 
#define CLR_NVS_ANTFLAG_REN() {NVS_ANTFLAG_REN &= ~(1 << NVS_ANTFLAG_BIT);}

#define NVS_PPS_BIT 7
#define NVS_PPS_DIR P1DIR
#define NVS_PPS_OUT P1OUT
#define NVS_PPS_IN  P1IN
#define NVS_PPS_SEL P1SEL
#define NVS_PPS_REN P1REN
#define SET_NVS_PPS_DIR() {NVS_PPS_DIR |= (1 << NVS_PPS_BIT);} 
#define CLR_NVS_PPS_DIR() {NVS_PPS_DIR &= ~(1 << NVS_PPS_BIT);}
#define SET_NVS_PPS_OUT() {NVS_PPS_OUT |= (1 << NVS_PPS_BIT);} 
#define CLR_NVS_PPS_OUT() {NVS_PPS_OUT &= ~(1 << NVS_PPS_BIT);}
#define GET_NVS_PPS_IN()  (NVS_PPS_IN & (1 << NVS_PPS_BIT))    
#define SET_NVS_PPS_SEL() {NVS_PPS_SEL |= (1 << NVS_PPS_BIT);} 
#define CLR_NVS_PPS_SEL() {NVS_PPS_SEL &= ~(1 << NVS_PPS_BIT);}
#define SET_NVS_PPS_REN() {NVS_PPS_REN |= (1 << NVS_PPS_BIT);} 
#define CLR_NVS_PPS_REN() {NVS_PPS_REN &= ~(1 << NVS_PPS_BIT);}

#define NVS_nRESET_BIT 0
#define NVS_nRESET_DIR P2DIR
#define NVS_nRESET_OUT P2OUT
#define NVS_nRESET_IN P2IN
#define NVS_nRESET_SEL P2SEL
#define NVS_nRESET_REN P2REN
#define SET_NVS_nRESET_DIR() {NVS_nRESET_DIR |= (1 << NVS_nRESET_BIT);} 
#define CLR_NVS_nRESET_DIR() {NVS_nRESET_DIR &= ~(1 << NVS_nRESET_BIT);}
#define SET_NVS_nRESET_OUT() {NVS_nRESET_OUT |= (1 << NVS_nRESET_BIT);} 
#define CLR_NVS_nRESET_OUT() {NVS_nRESET_OUT &= ~(1 << NVS_nRESET_BIT);}
#define GET_NVS_nRESET_IN()  (NVS_nRESET_IN & (1 << NVS_nRESET_BIT))    
#define SET_NVS_nRESET_SEL() {NVS_nRESET_SEL |= (1 << NVS_nRESET_BIT);} 
#define CLR_NVS_nRESET_SEL() {NVS_nRESET_SEL &= ~(1 << NVS_nRESET_BIT);}
#define SET_NVS_nRESET_REN() {NVS_nRESET_REN |= (1 << NVS_nRESET_BIT);} 
#define CLR_NVS_nRESET_REN() {NVS_nRESET_REN &= ~(1 << NVS_nRESET_BIT);}

#define NVS_SLEEPFLAG_BIT 1
#define NVS_SLEEPFLAG_DIR P2DIR
#define NVS_SLEEPFLAG_OUT P2OUT
#define NVS_SLEEPFLAG_IN  P2IN
#define NVS_SLEEPFLAG_SEL P2SEL
#define NVS_SLEEPFLAG_REN P2REN
#define SET_NVS_SLEEPFLAG_DIR() {NVS_SLEEPFLAG_DIR |= (1 << NVS_SLEEPFLAG_BIT);}      
#define CLR_NVS_SLEEPFLAG_DIR() {NVS_SLEEPFLAG_DIR &= ~(1 << NVS_SLEEPFLAG_BIT);}     
#define SET_NVS_SLEEPFLAG_OUT() {NVS_SLEEPFLAG_OUT |= (1 << NVS_SLEEPFLAG_BIT);}      
#define CLR_NVS_SLEEPFLAG_OUT() {NVS_SLEEPFLAG_OUT &= ~(1 << NVS_SLEEPFLAG_BIT);}     
#define GET_NVS_SLEEPFLAG_IN()  (NVS_SLEEPFLAG_IN & (1 << NVS_SLEEPFLAG_BIT))         
#define SET_NVS_SLEEPFLAG_SEL() {NVS_SLEEPFLAG_SEL |= (1 << NVS_SLEEPFLAG_BIT);}      
#define CLR_NVS_SLEEPFLAG_SEL() {NVS_SLEEPFLAG_SEL &= ~(1 << NVS_SLEEPFLAG_BIT);}     
#define SET_NVS_SLEEPFLAG_REN() {NVS_SLEEPFLAG_REN |= (1 << NVS_SLEEPFLAG_BIT);}      
#define CLR_NVS_SLEEPFLAG_REN() {NVS_SLEEPFLAG_REN &= ~(1 << NVS_SLEEPFLAG_BIT);}     

#define NVS_TX_BIT 4
#define NVS_TX_DIR P3DIR
#define NVS_TX_OUT P3OUT
#define NVS_TX_IN  P3IN
#define NVS_TX_SEL P3SEL
#define NVS_TX_REN P3REN
#define SET_NVS_TX_DIR() {NVS_TX_DIR |= (1 << NVS_TX_BIT);} 
#define CLR_NVS_TX_DIR() {NVS_TX_DIR &= ~(1 << NVS_TX_BIT);}
#define SET_NVS_TX_OUT() {NVS_TX_OUT |= (1 << NVS_TX_BIT);} 
#define CLR_NVS_TX_OUT() {NVS_TX_OUT &= ~(1 << NVS_TX_BIT);}
#define GET_NVS_TX_IN()  (NVS_TX_IN & (1 << NVS_TX_BIT))    
#define SET_NVS_TX_REN() {NVS_TX_REN |= (1 << NVS_TX_BIT);} 
#define CLR_NVS_TX_REN() {NVS_TX_REN &= ~(1 << NVS_TX_BIT);}

#define NVS_RX_BIT 5    
#define NVS_RX_DIR P3DIR
#define NVS_RX_OUT P3OUT
#define NVS_RX_IN  P3IN 
#define NVS_RX_SEL P3SEL
#define NVS_RX_REN P3REN
#define SET_NVS_RX_DIR() {NVS_RX_DIR |= (1 << NVS_RX_BIT);}  
#define CLR_NVS_RX_DIR() {NVS_RX_DIR &= ~(1 << NVS_RX_BIT);} 
#define SET_NVS_RX_OUT() {NVS_RX_OUT |= (1 << NVS_RX_BIT);}  
#define CLR_NVS_RX_OUT() {NVS_RX_OUT &= ~(1 << NVS_RX_BIT);} 
#define GET_NVS_RX_IN()  (NVS_RX_IN & (1 << NVS_RX_BIT))     
#define SET_NVS_RX_SEL() {NVS_RX_SEL |= (1 << NVS_RX_BIT);}  
#define CLR_NVS_RX_SEL() {NVS_RX_SEL &= ~(1 << NVS_RX_BIT);} 
#define SET_NVS_RX_REN() {NVS_RX_REN |= (1 << NVS_RX_BIT);}  
#define CLR_NVS_RX_REN() {NVS_RX_REN &= ~(1 << NVS_RX_BIT);} 


#endif // __NV08C_CSM_PIN_DEFINITION_H__
