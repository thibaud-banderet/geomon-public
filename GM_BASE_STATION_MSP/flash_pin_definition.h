/***********************************************************************************
Author      :     Laurent Folladore
Date        :     10.10.2014
Filename    :     flash_pin_definition.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Flash pin definition, works for both MX25 and SST

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#ifndef __FLASH_PIN_DEFINITION_H__
#define __FLASH_PIN_DEFINITION_H__

// NAME           PORT  MSP_DIR  FUNC
//-----------------------------------
// FLASH_nCS        P5.0  out
// FLASH_MOSI       P5.1  out      SPI
// FLASH_MISO       P5.2  in       SPI
// FLASH_SCLK       P5.3  out      SPI
// FLASH_nHOLD      P5.4  out
// FLASH_nWP        P5.5  out
                     
#define FLASH_nCS_BIT 0
#define FLASH_nCS_DIR P5DIR
#define FLASH_nCS_OUT P5OUT
#define FLASH_nCS_IN  P5IN
#define FLASH_nCS_SEL P5SEL
#define FLASH_nCS_REN P5REN
#define SET_FLASH_nCS_DIR() {FLASH_nCS_DIR |= (1 << FLASH_nCS_BIT);} 
#define CLR_FLASH_nCS_DIR() {FLASH_nCS_DIR &= ~(1 << FLASH_nCS_BIT);}
#define SET_FLASH_nCS_OUT() {FLASH_nCS_OUT |= (1 << FLASH_nCS_BIT);} 
#define CLR_FLASH_nCS_OUT() {FLASH_nCS_OUT &= ~(1 << FLASH_nCS_BIT);}
#define GET_FLASH_nCS_IN()  (FLASH_nCS_IN & (1 << FLASH_nCS_BIT))    
#define SET_FLASH_nCS_REN() {FLASH_nCS_REN |= (1 << FLASH_nCS_BIT);} 
#define CLR_FLASH_nCS_REN() {FLASH_nCS_REN &= ~(1 << FLASH_nCS_BIT);}

#define FLASH_MOSI_BIT 1
#define FLASH_MOSI_DIR P5DIR
#define FLASH_MOSI_OUT P5OUT
#define FLASH_MOSI_IN  P5IN
#define FLASH_MOSI_SEL P5SEL
#define FLASH_MOSI_REN P5REN
#define SET_FLASH_MOSI_DIR() {FLASH_MOSI_DIR |= (1 << FLASH_MOSI_BIT);} 
#define CLR_FLASH_MOSI_DIR() {FLASH_MOSI_DIR &= ~(1 << FLASH_MOSI_BIT);}
#define SET_FLASH_MOSI_OUT() {FLASH_MOSI_OUT |= (1 << FLASH_MOSI_BIT);} 
#define CLR_FLASH_MOSI_OUT() {FLASH_MOSI_OUT &= ~(1 << FLASH_MOSI_BIT);}
#define GET_FLASH_MOSI_IN()  (FLASH_MOSI_IN & (1 << FLASH_MOSI_BIT))    
#define SET_FLASH_MOSI_SEL() {FLASH_MOSI_SEL |= (1 << FLASH_MOSI_BIT);} 
#define CLR_FLASH_MOSI_SEL() {FLASH_MOSI_SEL &= ~(1 << FLASH_MOSI_BIT);}
#define SET_FLASH_MOSI_REN() {FLASH_MOSI_REN |= (1 << FLASH_MOSI_BIT);} 
#define CLR_FLASH_MOSI_REN() {FLASH_MOSI_REN &= ~(1 << FLASH_MOSI_BIT);}

#define FLASH_MISO_BIT 2
#define FLASH_MISO_DIR P5DIR
#define FLASH_MISO_OUT P5OUT
#define FLASH_MISO_IN  P5IN
#define FLASH_MISO_SEL P5SEL
#define FLASH_MISO_REN P5REN
#define SET_FLASH_MISO_DIR() {FLASH_MISO_DIR |= (1 << FLASH_MISO_BIT);} 
#define CLR_FLASH_MISO_DIR() {FLASH_MISO_DIR &= ~(1 << FLASH_MISO_BIT);}
#define SET_FLASH_MISO_OUT() {FLASH_MISO_OUT |= (1 << FLASH_MISO_BIT);} 
#define CLR_FLASH_MISO_OUT() {FLASH_MISO_OUT &= ~(1 << FLASH_MISO_BIT);}
#define GET_FLASH_MISO_IN()  (FLASH_MISO_IN & (1 << FLASH_MISO_BIT))    
#define SET_FLASH_MISO_SEL() {FLASH_MISO_SEL |= (1 << FLASH_MISO_BIT);} 
#define CLR_FLASH_MISO_SEL() {FLASH_MISO_SEL &= ~(1 << FLASH_MISO_BIT);}
#define SET_FLASH_MISO_REN() {FLASH_MISO_REN |= (1 << FLASH_MISO_BIT);} 
#define CLR_FLASH_MISO_REN() {FLASH_MISO_REN &= ~(1 << FLASH_MISO_BIT);}

#define FLASH_SCLK_BIT 3
#define FLASH_SCLK_DIR P5DIR
#define FLASH_SCLK_OUT P5OUT
#define FLASH_SCLK_IN  P5IN
#define FLASH_SCLK_SEL P5SEL
#define FLASH_SCLK_REN P5REN
#define SET_FLASH_SCLK_DIR() {FLASH_SCLK_DIR |= (1 << FLASH_SCLK_BIT);} 
#define CLR_FLASH_SCLK_DIR() {FLASH_SCLK_DIR &= ~(1 << FLASH_SCLK_BIT);}
#define SET_FLASH_SCLK_OUT() {FLASH_SCLK_OUT |= (1 << FLASH_SCLK_BIT);} 
#define CLR_FLASH_SCLK_OUT() {FLASH_SCLK_OUT &= ~(1 << FLASH_SCLK_BIT);}
#define GET_FLASH_SCLK_IN()  (FLASH_SCLK_IN & (1 << FLASH_SCLK_BIT))    
#define SET_FLASH_SCLK_SEL() {FLASH_SCLK_SEL |= (1 << FLASH_SCLK_BIT);} 
#define CLR_FLASH_SCLK_SEL() {FLASH_SCLK_SEL &= ~(1 << FLASH_SCLK_BIT);}
#define SET_FLASH_SCLK_REN() {FLASH_SCLK_REN |= (1 << FLASH_SCLK_BIT);} 
#define CLR_FLASH_SCLK_REN() {FLASH_SCLK_REN &= ~(1 << FLASH_SCLK_BIT);}

#define FLASH_nHOLD_BIT 4
#define FLASH_nHOLD_DIR P5DIR
#define FLASH_nHOLD_OUT P5OUT
#define FLASH_nHOLD_IN  P5IN
#define FLASH_nHOLD_SEL P5SEL
#define FLASH_nHOLD_REN P5REN
#define SET_FLASH_nHOLD_DIR() {FLASH_nHOLD_DIR |= (1 << FLASH_nHOLD_BIT);} 
#define CLR_FLASH_nHOLD_DIR() {FLASH_nHOLD_DIR &= ~(1 << FLASH_nHOLD_BIT);}
#define SET_FLASH_nHOLD_OUT() {FLASH_nHOLD_OUT |= (1 << FLASH_nHOLD_BIT);} 
#define CLR_FLASH_nHOLD_OUT() {FLASH_nHOLD_OUT &= ~(1 << FLASH_nHOLD_BIT);}
#define GET_FLASH_nHOLD_IN()  (FLASH_nHOLD_IN & (1 << FLASH_nHOLD_BIT))    
#define SET_FLASH_nHOLD_REN() {FLASH_nHOLD_REN |= (1 << FLASH_nHOLD_BIT);} 
#define CLR_FLASH_nHOLD_REN() {FLASH_nHOLD_REN &= ~(1 << FLASH_nHOLD_BIT);}

#define FLASH_nWP_BIT 5
#define FLASH_nWP_DIR P5DIR
#define FLASH_nWP_OUT P5OUT
#define FLASH_nWP_IN  P5IN
#define FLASH_nWP_SEL P5SEL
#define FLASH_nWP_REN P5REN
#define SET_FLASH_nWP_DIR() {FLASH_nWP_DIR |= (1 << FLASH_nWP_BIT);} 
#define CLR_FLASH_nWP_DIR() {FLASH_nWP_DIR &= ~(1 << FLASH_nWP_BIT);}
#define SET_FLASH_nWP_OUT() {FLASH_nWP_OUT |= (1 << FLASH_nWP_BIT);} 
#define CLR_FLASH_nWP_OUT() {FLASH_nWP_OUT &= ~(1 << FLASH_nWP_BIT);}
#define GET_FLASH_nWP_IN()  (FLASH_nWP_IN & (1 << FLASH_nWP_BIT))    
#define SET_FLASH_nWP_REN() {FLASH_nWP_REN |= (1 << FLASH_nWP_BIT);} 
#define CLR_FLASH_nWP_REN() {FLASH_nWP_REN &= ~(1 << FLASH_nWP_BIT);}


#endif // __FLASH_PIN_DEFINITION_H__
