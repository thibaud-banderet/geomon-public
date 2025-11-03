/*******************************************************************************
Author      :     Folladore Laurent
Date        :     30.10.2014
Filename    :     switches.c

uC          :     MSP430F2417
C compiler  :     IAR C/C++ Compiler for MSP430 5.51.1 (5.51.1.50592)

Object      :     Rotative commutator switch

Project     :     GEOMON

Copyright   :     MIS-DC
*******************************************************************************/

#include "switches.h"

#include "project.h"

#include <io430.h>


#define SW0_1_REN P4REN_bit.P0
#define SW0_1_OUT P4OUT_bit.P0
#define SW0_1_IN  P4IN_bit.P0
#define SW0_1_DIR P4DIR_bit.P0
                              
#define SW0_2_REN P4REN_bit.P1
#define SW0_2_OUT P4OUT_bit.P1
#define SW0_2_IN  P4IN_bit.P1 
#define SW0_2_DIR P4DIR_bit.P1
                              
#define SW0_4_REN P4REN_bit.P2
#define SW0_4_OUT P4OUT_bit.P2
#define SW0_4_IN  P4IN_bit.P2 
#define SW0_4_DIR P4DIR_bit.P2
                              
#define SW0_8_REN P4REN_bit.P3
#define SW0_8_OUT P4OUT_bit.P3
#define SW0_8_IN  P4IN_bit.P3 
#define SW0_8_DIR P4DIR_bit.P3

#define SW1_1_REN P4REN_bit.P4
#define SW1_1_OUT P4OUT_bit.P4
#define SW1_1_IN  P4IN_bit.P4 
#define SW1_1_DIR P4DIR_bit.P4
                              
#define SW1_2_REN P4REN_bit.P5
#define SW1_2_OUT P4OUT_bit.P5
#define SW1_2_IN  P4IN_bit.P5 
#define SW1_2_DIR P4DIR_bit.P5
                              
#define SW1_4_REN P4REN_bit.P6
#define SW1_4_OUT P4OUT_bit.P6
#define SW1_4_IN  P4IN_bit.P6 
#define SW1_4_DIR P4DIR_bit.P6
                              
#define SW1_8_REN P4REN_bit.P7
#define SW1_8_OUT P4OUT_bit.P7
#define SW1_8_IN  P4IN_bit.P7 
#define SW1_8_DIR P4DIR_bit.P7


void switches_init(void) {
  // Init pull up to read switch
  SW0_1_REN = 1;
  SW0_1_OUT = 0;
  SW0_1_DIR = 0;
  SW0_2_REN = 1;
  SW0_2_OUT = 0;
  SW0_2_DIR = 0;
  SW0_4_REN = 1;
  SW0_4_OUT = 0;
  SW0_4_DIR = 0;
  SW0_8_REN = 1;
  SW0_8_OUT = 0;
  SW0_8_DIR = 0;
  SW1_1_REN = 1;
  SW1_1_OUT = 0;
  SW1_1_DIR = 0;
  SW1_2_REN = 1;
  SW1_2_OUT = 0;
  SW1_2_DIR = 0;
  SW1_4_REN = 1;
  SW1_4_OUT = 0;
  SW1_4_DIR = 0;
  SW1_8_REN = 1;
  SW1_8_OUT = 0;
  SW1_8_DIR = 0;
}


uint8_t switches_get(void) {
  uint8_t result;
  
  // Set pull up
  // Pull-up
  SW0_1_OUT = 1;
  SW0_2_OUT = 1;
  SW0_4_OUT = 1;
  SW0_8_OUT = 1;
  SW1_1_OUT = 1;
  SW1_2_OUT = 1;
  SW1_4_OUT = 1;
  SW1_8_OUT = 1;
  
  // Wait 80us for stabilisation
  WAIT_US(80);
  
  result = !SW1_8_IN;  result = result << 1;
  result += !SW1_4_IN; result = result << 1;
  result += !SW1_2_IN; result = result << 1;
  result += !SW1_1_IN; result = result << 1;
  result += !SW0_8_IN; result = result << 1;
  result += !SW0_4_IN; result = result << 1;
  result += !SW0_2_IN; result = result << 1;  
  result += !SW0_1_IN;
  
  // Pull-down to avoid consumption
  SW0_1_OUT = 0;
  SW0_2_OUT = 0;
  SW0_4_OUT = 0;
  SW0_8_OUT = 0;
  SW1_1_OUT = 0;
  SW1_2_OUT = 0;
  SW1_4_OUT = 0;
  SW1_8_OUT = 0;
  
  return result;  
}