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

#include "project.h"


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
#define LED_GREEN_ONE()         {LED_GREEN_POUT |= LED_GREEN_MASK;}
#define LED_GREEN_ZERO()        {LED_GREEN_POUT &= ~LED_GREEN_MASK;}
#define LED_GREEN_ON()          {if (isNewBoard) {LED_GREEN_ZERO();} else {LED_GREEN_ONE();}}
#define LED_GREEN_OFF()         {if (isNewBoard) {LED_GREEN_ONE();} else {LED_GREEN_ZERO();}}

#define LED_YELLOW_POUT         P6OUT
#define LED_YELLOW_DIR          P6DIR
#define LED_YELLOW_MASK         (1 << 1)
#define LED_YELLOW_DIR_OUTPUT() {LED_YELLOW_DIR |= LED_YELLOW_MASK;}
#define LED_YELLOW_ONE()        {LED_YELLOW_POUT |= LED_YELLOW_MASK;}
#define LED_YELLOW_ZERO()       {LED_YELLOW_POUT &= ~LED_YELLOW_MASK;}
#define LED_YELLOW_ON()         {if (isNewBoard) {LED_YELLOW_ZERO();} else {LED_YELLOW_ONE();}}
#define LED_YELLOW_OFF()        {if (isNewBoard) {LED_YELLOW_ONE();} else {LED_YELLOW_ZERO();}}

#define LED_RED_POUT            P6OUT
#define LED_RED_DIR             P6DIR
#define LED_RED_MASK            (1 << 2)
#define LED_RED_DIR_OUTPUT()    {LED_RED_DIR |= LED_RED_MASK;}
#define LED_RED_ONE()           {LED_RED_POUT |= LED_RED_MASK;}
#define LED_RED_ZERO()          {LED_RED_POUT &= ~LED_RED_MASK;}
#define LED_RED_ON()            {if (isNewBoard) {LED_RED_ZERO();} else {LED_RED_ONE();}}
#define LED_RED_OFF()           {if (isNewBoard) {LED_RED_ONE();} else {LED_RED_ZERO();}}

#define RM1_SUPPLY_ON()         E_SUPPLY1_ON()
#define RM1_SUPPLY_OFF()        E_SUPPLY1_OFF()

#define BBB_SUPPLY_ON()         E_SUPPLY2_ON()
#define BBB_SUPPLY_OFF()        E_SUPPLY2_OFF()

#define RTC_MEM_SUPPLY_ON()     E_3V3_ON_ON()
#define RTC_MEM_SUPPLY_OFF()    E_3V3_ON_OFF()


#endif // __IO_H__
