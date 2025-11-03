/***********************************************************************************
Author      :     Laurent Folladore
Date        :     17.12.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     adc12.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     ADC (Used for battery level measure)

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#include "adc12.h"

#include <io430.h>


void adc12_init(void) {
  CLR_ADC12_REN();
  CLR_ADC12_DIR();
  SET_ADC12_SEL();
}


static void adc12_start(void) {
  ADC12CTL0 = SHT0_2 + ADC12ON;             // 16 ADC12CLK cycles for sampling (about 3.2us), turn on ADC12
  ADC12MCTL0 = ADC12_INCH + SREF_0;         // channel Ax, VR+ = AVCC and VR- = AVSS
  ADC12CTL1 = SHP;                          // Pulse mode, Use sampling timer, ADC12 clock source select ADC12OSC, single channel
  ADC12CTL0 |= ENC;                         // Conversion enabled
}


static void adc12_stop(void) {
  ADC12CTL0 = 0;
}


static uint16_t adc12_get_value(void) {
  ADC12CTL0 |= ADC12SC;                 // start conversion
  while ((ADC12CTL1 & ADC12BUSY) != 0); // wait end of conversion
  return ADC12MEM0;
}


uint8_t adc12_measure_value_100mv(void) {
  uint16_t value16;  
  adc12_start();
  value16 = adc12_get_value();
  adc12_stop();
  return (uint8_t)(value16*(((float)ADC12_VCC_100mV/(float)ADC12_AMPLITUDE)*(float)ADC12_MEASURE_FACTOR));
}
