/***********************************************************************************
Author      :     Michel Demierre and Fabrice Steffen
Date        :     1.06.2011
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     accelerometer_sca3100.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     3D Accelerometer SCA3100

Project     :     UGPS2WELL

Copyright   :     HEIG-VD MIS-DC
************************************************************************************/

#ifndef __ACCELEROMETER_SCA3100_H__
#define __ACCELEROMETER_SCA3100_H__

#include "vector.h"

#include <stdint.h>


/**
 * Powers up the accelerometer and its power supply
 * The accelerometer is ready for use after this call
 */
void accel_power_up(void);


/**
 * Powers down the accelerometer and its power supply
 */
void accel_power_down(void);


/**
 * Reads the Rover's acceleration into a variable
 * @param pAcceleration the variable in which to write the acceleration
 */
void sca3100_read_acceleration(vector16_t* pAcceleration);


#endif // __ACCELEROMETER_SCA3100_H__