/***********************************************************************************
Author      :     Folladore Laurent
Date        :     30.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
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
 * Tests the bandwidth of the flash memory
 */
void test_flash_bandwidth(void);


/**
 * Tests the validity of the flash memory
 */
void test_flash_validity(void);


/**
 * Tests the RTC
 */
void test_rtc(void);


#endif // __TESTS_H__
