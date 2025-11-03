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

#ifndef __ADC12_H__
#define __ADC12_H__

#include <stdint.h>

// NAME              PORT  MSP_DIR  FUNC
//--------------------------------------
// ADC12        P6.7  in       ADC

#define ADC12_BIT 7    
#define ADC12_DIR P6DIR
#define ADC12_OUT P6OUT
#define ADC12_IN  P6IN 
#define ADC12_SEL P6SEL
#define ADC12_REN P6REN
#define SET_ADC12_DIR() {ADC12_DIR |= (1 << ADC12_BIT);} 
#define CLR_ADC12_DIR() {ADC12_DIR &= ~(1 << ADC12_BIT);}
#define SET_ADC12_OUT() {ADC12_OUT |= (1 << ADC12_BIT);} 
#define CLR_ADC12_OUT() {ADC12_OUT &= ~(1 << ADC12_BIT);}
#define GET_ADC12_IN()  (ADC12_IN & (1 << ADC12_BIT))    
#define SET_ADC12_SEL() {ADC12_SEL |= (1 << ADC12_BIT);} 
#define CLR_ADC12_SEL() {ADC12_SEL &= ~(1 << ADC12_BIT);}
#define SET_ADC12_REN() {ADC12_REN |= (1 << ADC12_BIT);} 
#define CLR_ADC12_REN() {ADC12_REN &= ~(1 << ADC12_BIT);}

#define ADC12_INCH INCH_7

#define ADC12_AMPLITUDE    4095  // 2^12 - 1
#define ADC12_VCC_100mV      33  // 3.3 V
#define ADC12_R_BRIDGE_UP    39  //  3.9MOhm
#define ADC12_R_BRIDGE_DOWN  10  // 10.0MOhm
#define ADC12_MEASURE_FACTOR ((float)(ADC12_R_BRIDGE_UP + ADC12_R_BRIDGE_DOWN)/(float)ADC12_R_BRIDGE_DOWN)


/**
 * Initializes the ADC
 */
void adc12_init(void);


/**
 * Measures an analog voltage and converts it to a digital value
 * @return the digital converted value
 */
uint8_t adc12_measure_value_100mv(void);


#endif // __ADC12_H__
