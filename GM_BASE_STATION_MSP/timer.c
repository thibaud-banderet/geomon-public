/***********************************************************************************
Author      :     Folladore Laurent
Date        :     30.07.2009
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     timer.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Timer

Project     :     MTS2

Copyright   :
************************************************************************************/

#include "timer.h"

#include "project.h"

#include <io430.h>
#include <string.h>


static bool timeoutT1Occured;
static uint16_t timeoutT1Ms;
static timer_callback_t callbackT1;

static uint32_t timeoutT2S;
static timer_callback_t callbackT2;
static timer_callback_t secondCallbackT2;


bool timer_has_t1_timeout_occured(void) {
  return timeoutT1Occured;
}


void timer_clear_t1_timeout_occured(void) {
  timeoutT1Occured = false;
}


void timer_start_t1(uint16_t timeoutMsNew, timer_callback_t callbackNew) {
  timeoutT1Occured = false;
  timeoutT1Ms = timeoutMsNew;  
  callbackT1 = callbackNew;
  
  // Timer 
  TACTL = TACLR | TASSEL_2 | ID_0;
  // IRQ each 1ms => 1ms*SMCLK = TACCR0
  TACCR0 = (SMCLK/1000) - 1;  
  TACTL |= MC_1 + TAIE; // Start up to CCR0
}


void timer_stop_t1(void) {
  TACTL = MC_0;
}


// Timer A interrupt service routine
#pragma vector=TIMERA0_VECTOR
__interrupt void TimerA0IRQHandler(void) {
  // TACCR0             TIMERA0_VECTOR
}


#pragma vector=TIMERA1_VECTOR
__interrupt void TimerA1IRQHandler(void) {
  switch (TAIV) {         // Efficient switch-implementation
  case TAIV_NONE:          
    break;
  case TAIV_TACCR1:        // TACCR1             TIMERA1_VECTOR
    break;
  case TAIV_TACCR2:        // TACCR2             TIMERA1_VECTOR
    break;
  case TAIV_TAIFG:         // Timer_A3 overflow  TIMERA1_VECTOR
    if (!--timeoutT1Ms) {
      timer_stop_t1();
      timeoutT1Occured = true;
      if (callbackT1) {
        callbackT1();
      }
    }
    break;
  default:
    break;
  }  
}


void timer_start_t2(timer_callback_t secondCallbackNew) {
  secondCallbackT2 = secondCallbackNew;
    
  // Timer 
  TBCTL = TBCLR | TBSSEL_2 | ID_0;
  // IRQ each 1s => 1ms*SMCLK = TBCCR0
  TBCCR0 = (SMCLK/1000) - 1;  
  TBCTL |= MC_1 + TBIE; // Start Up to CCR0
}


void timer_start_timeout_t2(uint16_t timeoutSNew, timer_callback_t callbackNew) {
  timeoutT2S = timeoutSNew;  
  callbackT2 = callbackNew;
}


void timer_stop_timeout_t2(void) {
  callbackT2 = NULL;  
}

// Timer B interrupt service routine
#pragma vector=TIMERB0_VECTOR
__interrupt void TimerB0IRQHandler(void) {
  // TBCCR0             TIMERA0_VECTOR
}


#pragma vector=TIMERB1_VECTOR
__interrupt void TimerB1IRQHandler(void) {
  static uint16_t divider = 1000;
  switch (TBIV) {         // Efficient switch-implementation
  case TBIV_NONE:          
    break;
  case TBIV_TBCCR1:
    break;
  case TBIV_TBCCR2:
    break;
  case TBIV_TBCCR3:
    break;
  case TBIV_TBCCR4:
    break;
  case TBIV_TBCCR5:
    break;
  case TBIV_TBCCR6:
    break;    
  case TBIV_TBIFG:         // Timer_B overflow  TIMERB1_VECTOR
    if (!--divider) { // occurs each ms and treatments only each s
      divider = 1000;
      if (secondCallbackT2) {
        secondCallbackT2();
      }
      
      if (!--timeoutT2S) {
        if (callbackT2) {
          timer_callback_t temp;
          temp = callbackT2;
          callbackT2 = NULL;
          temp();
        }
      }
    }
    break;
  default:
    break;
  }
}

