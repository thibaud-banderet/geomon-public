/*******************************************************************************
Author      :     Folladore Laurent
Date        :     30.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     switches.h

uC          :     MSP430F2417
C compiler  :     IAR C/C++ Compiler for MSP430 5.51.1 (5.51.1.50592)

Object      :     Rotative commutator switch

Project     :     GEOMON

Copyright   :     MIS-DC
*******************************************************************************/

#ifndef _SWITCHES_H_
#define _SWITCHES_H_


#include <stdint.h>


/**
 * Initializes switches
 */
void switches_init(void);


/**
 * Gets switches
 * @return the switches value
 */
uint8_t switches_get(void);


// Defines to help read switches value
#define switch_rf_channel_get() (switches_get() & 0x0F)

#define switch_mode_get() (switches_get() >> 4)


#endif // _SWITCHES_H_ 
