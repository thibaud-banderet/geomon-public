/***********************************************************************************
Author      :     Laurent Folladore
Date        :     09.09.2014
Filename    :     rm1_pin_definition.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Y-Lynx RM1

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#ifndef __RM1_PIN_DEFINITION_H__
#define __RM1_PIN_DEFINITION_H__

// NAME           PORT  MSP_DIR  FUNC
//-----------------------------------

// RM1_TX         P3.6  out      UART
// RM1_RX         P3.7  in       UART
// RM1_GPIO0      P2.2  in       normal
// RM1_GPIO1      P2.3  in       normal
// RM1_BOOT0      P5.7  out      normal
// RM1_nRST       P5.6  out      normal
// RM1_RTS        P2.4  
// RM1_CTS        P2.5  

#define RM1_TX_BIT 6
#define RM1_TX_DIR P3DIR
#define RM1_TX_OUT P3OUT
#define RM1_TX_IN  P3IN
#define RM1_TX_SEL P3SEL
#define RM1_TX_REN P3REN
#define SET_RM1_TX_DIR() {RM1_TX_DIR |= (1 << RM1_TX_BIT);} 
#define CLR_RM1_TX_DIR() {RM1_TX_DIR &= ~(1 << RM1_TX_BIT);}
#define SET_RM1_TX_OUT() {RM1_TX_OUT |= (1 << RM1_TX_BIT);} 
#define CLR_RM1_TX_OUT() {RM1_TX_OUT &= ~(1 << RM1_TX_BIT);}
#define GET_RM1_TX_IN()  (RM1_TX_IN & (1 << RM1_TX_BIT))    
#define SET_RM1_TX_SEL() {RM1_TX_SEL |= (1 << RM1_TX_BIT);} 
#define CLR_RM1_TX_SEL() {RM1_TX_SEL &= ~(1 << RM1_TX_BIT);}
#define SET_RM1_TX_REN() {RM1_TX_REN |= (1 << RM1_TX_BIT);} 
#define CLR_RM1_TX_REN() {RM1_TX_REN &= ~(1 << RM1_TX_BIT);}

#define RM1_RX_BIT 7    
#define RM1_RX_DIR P3DIR
#define RM1_RX_OUT P3OUT
#define RM1_RX_IN  P3IN 
#define RM1_RX_SEL P3SEL
#define RM1_RX_REN P3REN
#define SET_RM1_RX_DIR() {RM1_RX_DIR |= (1 << RM1_RX_BIT);}  
#define CLR_RM1_RX_DIR() {RM1_RX_DIR &= ~(1 << RM1_RX_BIT);} 
#define SET_RM1_RX_OUT() {RM1_RX_OUT |= (1 << RM1_RX_BIT);}  
#define CLR_RM1_RX_OUT() {RM1_RX_OUT &= ~(1 << RM1_RX_BIT);} 
#define GET_RM1_RX_IN()  (RM1_RX_IN & (1 << RM1_RX_BIT))     
#define SET_RM1_RX_SEL() {RM1_RX_SEL |= (1 << RM1_RX_BIT);}  
#define CLR_RM1_RX_SEL() {RM1_RX_SEL &= ~(1 << RM1_RX_BIT);}
#define SET_RM1_RX_REN() {RM1_RX_REN |= (1 << RM1_RX_BIT);} 
#define CLR_RM1_RX_REN() {RM1_RX_REN &= ~(1 << RM1_RX_BIT);}

#define RM1_GPIO0_BIT 2    
#define RM1_GPIO0_DIR P2DIR
#define RM1_GPIO0_OUT P2OUT
#define RM1_GPIO0_IN  P2IN 
#define RM1_GPIO0_SEL P2SEL
#define RM1_GPIO0_REN P2REN
#define RM1_GPIO0_IFG P2IFG
#define RM1_GPIO0_IES P2IES
#define RM1_GPIO0_IE  P2IE
#define SET_RM1_GPIO0_DIR() {RM1_GPIO0_DIR |= (1 << RM1_GPIO0_BIT);}  
#define CLR_RM1_GPIO0_DIR() {RM1_GPIO0_DIR &= ~(1 << RM1_GPIO0_BIT);} 
#define SET_RM1_GPIO0_OUT() {RM1_GPIO0_OUT |= (1 << RM1_GPIO0_BIT);}  
#define CLR_RM1_GPIO0_OUT() {RM1_GPIO0_OUT &= ~(1 << RM1_GPIO0_BIT);} 
#define GET_RM1_GPIO0_IN()  (RM1_GPIO0_IN & (1 << RM1_GPIO0_BIT))     
#define SET_RM1_GPIO0_SEL() {RM1_GPIO0_SEL |= (1 << RM1_GPIO0_BIT);}  
#define CLR_RM1_GPIO0_SEL() {RM1_GPIO0_SEL &= ~(1 << RM1_GPIO0_BIT);}
#define SET_RM1_GPIO0_REN() {RM1_GPIO0_REN |= (1 << RM1_GPIO0_BIT);} 
#define CLR_RM1_GPIO0_REN() {RM1_GPIO0_REN &= ~(1 << RM1_GPIO0_BIT);}
#define SET_RM1_GPIO0_IFG() {RM1_GPIO0_IFG |= (1 << RM1_GPIO0_BIT);} 
#define CLR_RM1_GPIO0_IFG() {RM1_GPIO0_IFG &= ~(1 << RM1_GPIO0_BIT);}
#define SET_RM1_GPIO0_IES() {RM1_GPIO0_IES |= (1 << RM1_GPIO0_BIT);} 
#define CLR_RM1_GPIO0_IES() {RM1_GPIO0_IES &= ~(1 << RM1_GPIO0_BIT);}
#define SET_RM1_GPIO0_IE()  {RM1_GPIO0_IE |= (1 << RM1_GPIO0_BIT);} 
#define CLR_RM1_GPIO0_IE()  {RM1_GPIO0_IE &= ~(1 << RM1_GPIO0_BIT);}

#define RM1_GPIO1_BIT 3
#define RM1_GPIO1_DIR P2DIR
#define RM1_GPIO1_OUT P2OUT
#define RM1_GPIO1_IN  P2IN 
#define RM1_GPIO1_SEL P2SEL
#define RM1_GPIO1_REN P2REN
#define RM1_GPIO1_IFG P2IFG
#define RM1_GPIO1_IES P2IES
#define RM1_GPIO1_IE  P2IE
#define SET_RM1_GPIO1_DIR() {RM1_GPIO1_DIR |= (1 << RM1_GPIO1_BIT);}  
#define CLR_RM1_GPIO1_DIR() {RM1_GPIO1_DIR &= ~(1 << RM1_GPIO1_BIT);} 
#define SET_RM1_GPIO1_OUT() {RM1_GPIO1_OUT |= (1 << RM1_GPIO1_BIT);}  
#define CLR_RM1_GPIO1_OUT() {RM1_GPIO1_OUT &= ~(1 << RM1_GPIO1_BIT);} 
#define GET_RM1_GPIO1_IN()  (RM1_GPIO1_IN & (1 << RM1_GPIO1_BIT))     
#define SET_RM1_GPIO1_SEL() {RM1_GPIO1_SEL |= (1 << RM1_GPIO1_BIT);}  
#define CLR_RM1_GPIO1_SEL() {RM1_GPIO1_SEL &= ~(1 << RM1_GPIO1_BIT);}
#define SET_RM1_GPIO1_REN() {RM1_GPIO1_REN |= (1 << RM1_GPIO1_BIT);} 
#define CLR_RM1_GPIO1_REN() {RM1_GPIO1_REN &= ~(1 << RM1_GPIO1_BIT);}
#define SET_RM1_GPIO1_IFG() {RM1_GPIO1_IFG |= (1 << RM1_GPIO1_BIT);} 
#define CLR_RM1_GPIO1_IFG() {RM1_GPIO1_IFG &= ~(1 << RM1_GPIO1_BIT);}
#define SET_RM1_GPIO1_IES() {RM1_GPIO1_IES |= (1 << RM1_GPIO1_BIT);} 
#define CLR_RM1_GPIO1_IES() {RM1_GPIO1_IES &= ~(1 << RM1_GPIO1_BIT);}
#define SET_RM1_GPIO1_IE()  {RM1_GPIO1_IE |= (1 << RM1_GPIO1_BIT);} 
#define CLR_RM1_GPIO1_IE()  {RM1_GPIO1_IE &= ~(1 << RM1_GPIO1_BIT);}

#define RM1_BOOT0_BIT 7    
#define RM1_BOOT0_DIR P5DIR
#define RM1_BOOT0_OUT P5OUT
#define RM1_BOOT0_IN  P5IN 
#define RM1_BOOT0_SEL P5SEL
#define RM1_BOOT0_REN P5REN
#define SET_RM1_BOOT0_DIR() {RM1_BOOT0_DIR |= (1 << RM1_BOOT0_BIT);}  
#define CLR_RM1_BOOT0_DIR() {RM1_BOOT0_DIR &= ~(1 << RM1_BOOT0_BIT);} 
#define SET_RM1_BOOT0_OUT() {RM1_BOOT0_OUT |= (1 << RM1_BOOT0_BIT);}  
#define CLR_RM1_BOOT0_OUT() {RM1_BOOT0_OUT &= ~(1 << RM1_BOOT0_BIT);} 
#define GET_RM1_BOOT0_IN()  (RM1_BOOT0_IN & (1 << RM1_BOOT0_BIT))     
#define SET_RM1_BOOT0_SEL() {RM1_BOOT0_SEL |= (1 << RM1_BOOT0_BIT);}  
#define CLR_RM1_BOOT0_SEL() {RM1_BOOT0_SEL &= ~(1 << RM1_BOOT0_BIT);}
#define SET_RM1_BOOT0_REN() {RM1_BOOT0_REN |= (1 << RM1_BOOT0_BIT);} 
#define CLR_RM1_BOOT0_REN() {RM1_BOOT0_REN &= ~(1 << RM1_BOOT0_BIT);}

#define RM1_nRST_BIT 6    
#define RM1_nRST_DIR P5DIR
#define RM1_nRST_OUT P5OUT
#define RM1_nRST_IN  P5IN 
#define RM1_nRST_SEL P5SEL
#define RM1_nRST_REN P5REN
#define SET_RM1_nRST_DIR() {RM1_nRST_DIR |= (1 << RM1_nRST_BIT);}  
#define CLR_RM1_nRST_DIR() {RM1_nRST_DIR &= ~(1 << RM1_nRST_BIT);} 
#define SET_RM1_nRST_OUT() {RM1_nRST_OUT |= (1 << RM1_nRST_BIT);}  
#define CLR_RM1_nRST_OUT() {RM1_nRST_OUT &= ~(1 << RM1_nRST_BIT);} 
#define GET_RM1_nRST_IN()  (RM1_nRST_IN & (1 << RM1_nRST_BIT))     
#define SET_RM1_nRST_SEL() {RM1_nRST_SEL |= (1 << RM1_nRST_BIT);}  
#define CLR_RM1_nRST_SEL() {RM1_nRST_SEL &= ~(1 << RM1_nRST_BIT);}
#define SET_RM1_nRST_REN() {RM1_nRST_REN |= (1 << RM1_nRST_BIT);} 
#define CLR_RM1_nRST_REN() {RM1_nRST_REN &= ~(1 << RM1_nRST_BIT);}

#define RM1_RTS_BIT 4    
#define RM1_RTS_DIR P2DIR
#define RM1_RTS_OUT P2OUT
#define RM1_RTS_IN  P2IN 
#define RM1_RTS_SEL P2SEL
#define RM1_RTS_REN P2REN
#define SET_RM1_RTS_DIR() {RM1_RTS_DIR |= (1 << RM1_RTS_BIT);}  
#define CLR_RM1_RTS_DIR() {RM1_RTS_DIR &= ~(1 << RM1_RTS_BIT);} 
#define SET_RM1_RTS_OUT() {RM1_RTS_OUT |= (1 << RM1_RTS_BIT);}  
#define CLR_RM1_RTS_OUT() {RM1_RTS_OUT &= ~(1 << RM1_RTS_BIT);} 
#define GET_RM1_RTS_IN()  (RM1_RTS_IN & (1 << RM1_RTS_BIT))     
#define SET_RM1_RTS_SEL() {RM1_RTS_SEL |= (1 << RM1_RTS_BIT);}  
#define CLR_RM1_RTS_SEL() {RM1_RTS_SEL &= ~(1 << RM1_RTS_BIT);}
#define SET_RM1_RTS_REN() {RM1_RTS_REN |= (1 << RM1_RTS_BIT);} 
#define CLR_RM1_RTS_REN() {RM1_RTS_REN &= ~(1 << RM1_RTS_BIT);}

#define RM1_CTS_BIT 5   
#define RM1_CTS_DIR P2DIR
#define RM1_CTS_OUT P2OUT
#define RM1_CTS_IN  P2IN 
#define RM1_CTS_SEL P2SEL
#define RM1_CTS_REN P2REN
#define SET_RM1_CTS_DIR() {RM1_CTS_DIR |= (1 << RM1_CTS_BIT);}  
#define CLR_RM1_CTS_DIR() {RM1_CTS_DIR &= ~(1 << RM1_CTS_BIT);} 
#define SET_RM1_CTS_OUT() {RM1_CTS_OUT |= (1 << RM1_CTS_BIT);}  
#define CLR_RM1_CTS_OUT() {RM1_CTS_OUT &= ~(1 << RM1_CTS_BIT);} 
#define GET_RM1_CTS_IN()  (RM1_CTS_IN & (1 << RM1_CTS_BIT))     
#define SET_RM1_CTS_SEL() {RM1_CTS_SEL |= (1 << RM1_CTS_BIT);}  
#define CLR_RM1_CTS_SEL() {RM1_CTS_SEL &= ~(1 << RM1_CTS_BIT);}
#define SET_RM1_CTS_REN() {RM1_CTS_REN |= (1 << RM1_CTS_BIT);} 
#define CLR_RM1_CTS_REN() {RM1_CTS_REN &= ~(1 << RM1_CTS_BIT);}


#endif // __RM1_PIN_DEFINITION_H__
