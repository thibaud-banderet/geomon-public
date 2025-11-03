/***********************************************************************************
Author      :     Michel Demierre
Date        :     07.08.2014
Filename    :     rv_3049_c2_pin_definition.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     RTC RV-3049-C2

Project     :     GEOMON

Copyright   :     Motilis Medica SA
************************************************************************************/

#ifndef __RV_3049_C2_PIN_DEFINITION_H__
#define __RV_3049_C2_PIN_DEFINITION_H__


#define RTC_nINT_BIT 6
#define RTC_nINT_DIR P2DIR
#define RTC_nINT_OUT P2OUT
#define RTC_nINT_IN  P2IN 
#define RTC_nINT_SEL P2SEL
#define RTC_nINT_REN P2REN
#define RTC_nINT_IFG P2IFG
#define RTC_nINT_IES P2IES
#define RTC_nINT_IE  P2IE
#define SET_RTC_nINT_DIR() {RTC_nINT_DIR |= (1 << RTC_nINT_BIT);}  
#define CLR_RTC_nINT_DIR() {RTC_nINT_DIR &= ~(1 << RTC_nINT_BIT);} 
#define SET_RTC_nINT_OUT() {RTC_nINT_OUT |= (1 << RTC_nINT_BIT);}  
#define CLR_RTC_nINT_OUT() {RTC_nINT_OUT &= ~(1 << RTC_nINT_BIT);} 
#define GET_RTC_nINT_IN()  (RTC_nINT_IN & (1 << RTC_nINT_BIT))     
#define SET_RTC_nINT_SEL() {RTC_nINT_SEL |= (1 << RTC_nINT_BIT);}  
#define CLR_RTC_nINT_SEL() {RTC_nINT_SEL &= ~(1 << RTC_nINT_BIT);}
#define SET_RTC_nINT_REN() {RTC_nINT_REN |= (1 << RTC_nINT_BIT);} 
#define CLR_RTC_nINT_REN() {RTC_nINT_REN &= ~(1 << RTC_nINT_BIT);}
#define SET_RTC_nINT_IFG() {RTC_nINT_IFG |= (1 << RTC_nINT_BIT);} 
#define CLR_RTC_nINT_IFG() {RTC_nINT_IFG &= ~(1 << RTC_nINT_BIT);}
#define SET_RTC_nINT_IES() {RTC_nINT_IES |= (1 << RTC_nINT_BIT);} 
#define CLR_RTC_nINT_IES() {RTC_nINT_IES &= ~(1 << RTC_nINT_BIT);}
#define SET_RTC_nINT_IE()  {RTC_nINT_IE |= (1 << RTC_nINT_BIT);} 
#define CLR_RTC_nINT_IE()  {RTC_nINT_IE &= ~(1 << RTC_nINT_BIT);}

#define RTC_CS_DIR    P2DIR_bit.P2DIR_7
#define SET_RTC_CS_DIR() {P2DIR |= (1 << 7);}
#define CLR_RTC_CS_DIR() {P2DIR &= ~(1 << 7);}

#define RTC_CS_OUT    P2OUT_bit.P2OUT_7
#define SET_RTC_CS_OUT() {P2OUT |= (1 << 7);}
#define CLR_RTC_CS_OUT() {P2OUT &= ~(1 << 7);}

#define RTC_MOSI_OUT   P3OUT_bit.P3OUT_1
#define SET_RTC_MOSI_OUT() {P3OUT |= (1 << 1);}
#define CLR_RTC_MOSI_OUT() {P3OUT &= ~(1 << 1);}

#define RTC_MOSI_DIR   P3DIR_bit.P3DIR_1
#define SET_RTC_MOSI_DIR() {P3DIR |= (1 << 1);}
#define CLR_RTC_MOSI_DIR() {P3DIR &= ~(1 << 1);}

#define RTC_MOSI_SEL   P3SEL_bit.P3SEL_1
#define SET_RTC_MOSI_SEL() {P3SEL |= (1 << 1);}
#define CLR_RTC_MOSI_SEL() {P3SEL &= ~(1 << 1);}

#define RTC_MISO_IN    P3IN_bit.P3IN_2
#define SET_RTC_MISO_IN() {P3IN |= (1 << 2);}
#define CLR_RTC_MISO_IN() {P3IN &= ~(1 << 2);}

#define RTC_MISO_DIR   P3DIR_bit.P3DIR_2
#define SET_RTC_MISO_DIR() {P3DIR |= (1 << 2);}
#define CLR_RTC_MISO_DIR() {P3DIR &= ~(1 << 2);}

#define RTC_MISO_SEL   P3SEL_bit.P3SEL_2
#define SET_RTC_MISO_SEL() {P3SEL |= (1 << 2);}
#define CLR_RTC_MISO_SEL() {P3SEL &= ~(1 << 2);}

#define RTC_SCLK_OUT   P3OUT_bit.P3OUT_3
#define SET_RTC_SCLK_OUT() {P3OUT |= (1 << 3);}
#define CLR_RTC_SCLK_OUT() {P3OUT &= ~(1 << 3);}

#define RTC_SCLK_DIR   P3DIR_bit.P3DIR_3
#define SET_RTC_SCLK_DIR() {P3DIR |= (1 << 3);}
#define CLR_RTC_SCLK_DIR() {P3DIR &= ~(1 << 3);}

#define RTC_SCLK_SEL   P3SEL_bit.P3SEL_3
#define SET_RTC_SCLK_SEL() {P3SEL |= (1 << 3);}
#define CLR_RTC_SCLK_SEL() {P3SEL &= ~(1 << 3);}

// USART (SPI UCB0)
#define CTL0               UCB0CTL0
#define CTL1               UCB0CTL1
#define BR0                UCB0BR0
#define BR1                UCB0BR1
#define RXBUF              UCB0RXBUF
#define TXBUF              UCB0TXBUF
#define RXIFG_TEST         (IFG2&UCB0RXIFG)

#define SPI_CLOCK_SEL      UCSSEL_2  //Clock source 2 SMCLK


#endif // __RV_3049_C2_PIN_DEFINITION_H__
