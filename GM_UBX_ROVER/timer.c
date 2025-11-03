/***********************************************************************************
Author      :     Folladore Laurent
Date        :     30.07.2009
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     timer.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Timer

Project     :     MTS2

Copyright   :
************************************************************************************/

#include "timer.h"

#include "io.h"
#include "project.h"
#include "util.h"

#include <io430.h>


static uint16_t timeoutIntervalWDTCount;
static uint16_t timeoutIntervalWDTCountReload;
static timerCallback_t callbackIntervalWDT;

static bool timeoutT1Occured;
static uint16_t timeoutT1Ms;
static timerCallback_t callbackT1;

static bool timeoutT2Occured;
static uint32_t timeoutT2HalfSecond;
static timerCallback_t callbackT2;


void timer_start_interval_wdt(uint16_t timeoutCount, timerCallback_t callback) {
  timeoutIntervalWDTCountReload = timeoutIntervalWDTCount = timeoutCount;
  callbackIntervalWDT = callback;
  
  // Init Watchdog as interval timer on ACLK
  IE1_bit.WDTIE = 0;
  IFG1_bit.WDTIFG = 0;    
  WDTCTL = (WDTPW + WDTTMSEL + WDTSSEL + WDTCNTCL); // interval timer every 32678/ACLK seconds
  IE1_bit.WDTIE = 1; // Enable IRQ  
}


void timer_stop_interval_wdt(void) {
  WDTCTL = (WDTPW+WDTHOLD);
  IE1_bit.WDTIE = 0;
}


#pragma vector=WDT_VECTOR
__interrupt void WDT_isr(void) {
  if (!--timeoutIntervalWDTCount) {
    timeoutIntervalWDTCount = timeoutIntervalWDTCountReload;
    if (callbackIntervalWDT) {
      callbackIntervalWDT();
    }
  }
  __low_power_mode_off_on_exit();
}


bool timer_has_t1_timeout_occured(void) {
  return timeoutT1Occured;
}


void timer_clear_t1_timeout_occured(void) {
  timeoutT1Occured = false;
}


void timer_start_t1(uint16_t timeoutMs, timerCallback_t callbackNew) {
  timeoutT1Occured = false;
  timeoutT1Ms = timeoutMs;  
  callbackT1 = callbackNew;
  
  // Timer 
  TACTL = TACLR | TASSEL_2 | ID_0;
  // IRQ each 1ms => 1ms*SMCLK = TACCR0
  TACCR0 = (SMCLK/1000)-1;  
  TACTL |= MC_1 + TAIE; // Start Up to CCR0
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


bool timer_has_t2_timeout_occured(void) {
  return timeoutT2Occured;
}


void timer_start_t2(uint16_t timeoutMinute, timerCallback_t callbackNew, bool freqDividedBy8) {
  uint32_t ccr0;

  timeoutT2Occured = false;
  timeoutT2HalfSecond = timeoutMinute*120;
  callbackT2 = callbackNew;
  
  // Timer 
  if (freqDividedBy8) {
    TBCTL = TBCLR | TBSSEL_2; // SMCLK => 125kHz
  } else {
    TBCTL = TBCLR | TBSSEL_2 | ID_3; // SMCLK/8 => 125kHz  
  }
   
  ccr0 = (SMCLK/8)/2; // TBCCR0 = (SMCLK/8)*500ms = (SMCLK/8)/2;
  ASSERT((ccr0 < 65536), 0x9D); // on failure change behaviour or clock values
  
  // IRQ each 500ms => 500ms*125kHz = 62500
  TBCCR0 = ccr0 - 1;
  TBCTL |= MC_1 + TBIE; // Start Up to CCR0
}


static void timer_stop_t2(void) {
  TBCTL = MC_0;
}


// Timer B interrupt service routine
#pragma vector=TIMERB0_VECTOR
__interrupt void TimerB0IRQHandler(void) {
  // TBCCR0             TIMERA0_VECTOR
}


#pragma vector=TIMERB1_VECTOR
__interrupt void TimerB1IRQHandler(void) {
  bool low_power_mode_off_on_exit = false;
  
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
    if (!--timeoutT2HalfSecond) {
      timer_stop_t2();
      timeoutT2Occured = true;
      low_power_mode_off_on_exit = true;
      if (callbackT2) {
        callbackT2();
      }      
    }
    break;
  default:
    break;
  }
  
  if (low_power_mode_off_on_exit) {
    low_power_mode_off_on_exit = false;
    __low_power_mode_off_on_exit();
  }
}
