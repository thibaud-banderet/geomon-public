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

#include "tests.h"

#include "ext_flash.h"
#include "io.h"
#include "project.h"
#include "rv_3049_c2.h"
#include "util.h"

#include <io430.h>


#define TEST_SIZE 100


uint8_t writeData[TEST_SIZE];
uint8_t readData[TEST_SIZE];

static bool rtcHappened = false;


void test_flash_bandwidth(void) {
  for (uint8_t i = 0; i < TEST_SIZE; i++) {
    writeData[i] = i;
  }  
  
  LED_GREEN_ON();
  WAIT_MS(100);
  LED_GREEN_OFF();
  
  while (ext_flash_get_write_available() > ((uint32_t)3*1024*1024)) {
    ext_flash_write(writeData, TEST_SIZE);
  }
  
  LED_GREEN_ON();
  WAIT_MS(100);
  LED_GREEN_OFF();  
  
  while (ext_flash_get_read_available() > 0) {
    ext_flash_read(readData, TEST_SIZE);
  }
  
  LED_GREEN_ON();  
  while(1);
}


void test_flash_validity(void) {
  for (uint8_t i = 0; i < TEST_SIZE; i++) {
    writeData[i] = TEST_SIZE-i;
    readData[i] = 0;
  }  

  ext_flash_erase();

  // Read part of data which should be 0xFF after erase
  ext_flash_dev(TEST_SIZE, 0); // Needed to read content of FLASH without writing to it  
  ext_flash_read(readData, TEST_SIZE);

  for (uint8_t i = 0; i < TEST_SIZE; i++) {
    ASSERT(readData[i] == 0xFF, 0x99);
  }  
  
  LED_GREEN_ON();
  WAIT_MS(100);
  LED_GREEN_OFF();
  
  ext_flash_write(writeData, TEST_SIZE);
  
  LED_GREEN_ON();
  WAIT_MS(100);
  LED_GREEN_OFF();  
  
  ext_flash_read(readData, TEST_SIZE);
  
  LED_GREEN_ON();
  WAIT_MS(100);
  LED_GREEN_OFF();   
  
  for (uint8_t i = 0; i < TEST_SIZE; i++) {
    ASSERT(writeData[i] == readData[i], 0x9A);
  }    

  LED_GREEN_ON();
  while(1);
}


void happened_callback(void) {
  rtcHappened = true;  
}


void test_rtc(void) {
  rtc_port_init();
  rtc_init();
  while(1) {
    rtc_set_soft_timer1(1, happened_callback);
    __low_power_mode_4();
    __no_operation();
    if (rtcHappened) {
      rtcHappened = false;
      rtc_clear_int_flags();
      LED_RED_OFF();
      LED_GREEN_ON();         
    } else {
      LED_GREEN_OFF();
      LED_RED_ON();             
    }
  }
}
