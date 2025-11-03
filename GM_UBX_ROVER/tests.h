/***********************************************************************************
Author      :     Banderet Thibaud
Date        :     26.11.2024
Filename    :     tests.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Tests

Project     :     GEOMON

Copyright   :     MIS-DC
************************************************************************************/

#ifndef __TESTS_H__
#define __TESTS_H__


/**
 * Tests the accelerometer
 */
void test_accelerometer(void);


/**
 * Tests the battery
 */
void test_battery(void);


/**
 * Tests the communication with the ubx module
 */
void test_ubx(void);


/**
 * Tests the extract_frame function and rm1_send_data
 */
void test_dev(void);


#endif // __TESTS_H__
