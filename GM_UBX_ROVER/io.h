/***********************************************************************************
Author      :     Demierre Michel
Date        :     05.09.2011
Filename    :     io.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     I/O

Project     :     UGPS2

Copyright   :
************************************************************************************/

#ifndef __IO_H__
#define __IO_H__


#define BUTTON_BIT 0    
#define BUTTON_DIR P1DIR
#define BUTTON_OUT P1OUT
#define BUTTON_IN  P1IN 
#define BUTTON_SEL P1SEL
#define BUTTON_REN P1REN
#define BUTTON_IFG P1IFG
#define BUTTON_IES P1IES
#define BUTTON_IE  P1IE
#define SET_BUTTON_DIR() {BUTTON_DIR |= (1 << BUTTON_BIT);}  
#define CLR_BUTTON_DIR() {BUTTON_DIR &= ~(1 << BUTTON_BIT);} 
#define SET_BUTTON_OUT() {BUTTON_OUT |= (1 << BUTTON_BIT);}  
#define CLR_BUTTON_OUT() {BUTTON_OUT &= ~(1 << BUTTON_BIT);} 
#define GET_BUTTON_IN()  (BUTTON_IN & (1 << BUTTON_BIT))     
#define SET_BUTTON_SEL() {BUTTON_SEL |= (1 << BUTTON_BIT);}  
#define CLR_BUTTON_SEL() {BUTTON_SEL &= ~(1 << BUTTON_BIT);}
#define SET_BUTTON_REN() {BUTTON_REN |= (1 << BUTTON_BIT);} 
#define CLR_BUTTON_REN() {BUTTON_REN &= ~(1 << BUTTON_BIT);}
#define SET_BUTTON_IFG() {BUTTON_IFG |= (1 << BUTTON_BIT);} 
#define CLR_BUTTON_IFG() {BUTTON_IFG &= ~(1 << BUTTON_BIT);}
#define SET_BUTTON_IES() {BUTTON_IES |= (1 << BUTTON_BIT);} 
#define CLR_BUTTON_IES() {BUTTON_IES &= ~(1 << BUTTON_BIT);}
#define SET_BUTTON_IE()  {BUTTON_IE |= (1 << BUTTON_BIT);} 
#define CLR_BUTTON_IE()  {BUTTON_IE &= ~(1 << BUTTON_BIT);}

#define E_SUPPLY1_POUT          P6OUT
#define E_SUPPLY1_DIR           P6DIR
#define E_SUPPLY1_MASK          (1 << 4)
#define E_SUPPLY1_DIR_OUTPUT()  {E_SUPPLY1_DIR |= E_SUPPLY1_MASK;}
#define E_SUPPLY1_ON()          {E_SUPPLY1_POUT |= E_SUPPLY1_MASK;}
#define E_SUPPLY1_OFF()         {E_SUPPLY1_POUT &= ~E_SUPPLY1_MASK;}

#define E_SUPPLY2_POUT          P6OUT
#define E_SUPPLY2_DIR           P6DIR
#define E_SUPPLY2_MASK          (1 << 5)
#define E_SUPPLY2_DIR_OUTPUT()  {E_SUPPLY2_DIR |= E_SUPPLY2_MASK;}
#define E_SUPPLY2_ON()          {E_SUPPLY2_POUT |= E_SUPPLY2_MASK;}
#define E_SUPPLY2_OFF()         {E_SUPPLY2_POUT &= ~E_SUPPLY2_MASK;}

#define E_3V3_ON_POUT           P6OUT
#define E_3V3_ON_DIR            P6DIR
#define E_3V3_ON_MASK           (1 << 3)
#define E_3V3_ON_DIR_OUTPUT()   {E_3V3_ON_DIR |= E_3V3_ON_MASK;}
#define E_3V3_ON_ON()           {E_3V3_ON_POUT |= E_3V3_ON_MASK;}
#define E_3V3_ON_OFF()          {E_3V3_ON_POUT &= ~E_3V3_ON_MASK;}

#define LED_GREEN_POUT          P6OUT
#define LED_GREEN_DIR           P6DIR
#define LED_GREEN_MASK          (1 << 0)
#define LED_GREEN_DIR_OUTPUT()  {LED_GREEN_DIR |= LED_GREEN_MASK;}
#define LED_GREEN_ON()          {LED_GREEN_POUT &= ~LED_GREEN_MASK;}
#define LED_GREEN_OFF()         {LED_GREEN_POUT |= LED_GREEN_MASK;}

#define LED_YELLOW_POUT         P6OUT
#define LED_YELLOW_DIR          P6DIR
#define LED_YELLOW_MASK         (1 << 1)
#define LED_YELLOW_DIR_OUTPUT() {LED_YELLOW_DIR |= LED_YELLOW_MASK;}
#define LED_YELLOW_ON()         {LED_YELLOW_POUT &= ~LED_YELLOW_MASK;}
#define LED_YELLOW_OFF()        {LED_YELLOW_POUT |= LED_YELLOW_MASK;}

#define LED_RED_POUT            P6OUT
#define LED_RED_DIR             P6DIR
#define LED_RED_MASK            (1 << 2)
#define LED_RED_DIR_OUTPUT()    {LED_RED_DIR |= LED_RED_MASK;}
#define LED_RED_ON()            {LED_RED_POUT &= ~LED_RED_MASK;}
#define LED_RED_OFF()           {LED_RED_POUT |= LED_RED_MASK;}

#define RM1_SUPPLY_ON()         E_SUPPLY1_ON()
#define RM1_SUPPLY_OFF()        E_SUPPLY1_OFF()

#define UBX_SUPPLY_ON()         E_SUPPLY2_ON()
#define UBX_SUPPLY_OFF()        E_SUPPLY2_OFF()

#define ACCEL_SUPPLY_ON()       E_3V3_ON_ON()
#define ACCEL_SUPPLY_OFF()      E_3V3_ON_OFF()


#endif // __IO_H__
