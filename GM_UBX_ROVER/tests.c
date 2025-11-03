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

#include "tests.h"

#include "accelerometer_sca3100.h"
#include "adc12.h"
#include "frame.h"
#include "io.h"
#include "neo_f9p.h"
#include "rm1.h"
#include "rm1_uart.h"
#include "ubx_uart.h"
#include "util.h"
#include "vector.h"

#include <string.h>


void test_accelerometer(void) {
  uint8_t buffer[8];
  vector16_t accel;
  while(1) {
    accel_power_up();

    sca3100_read_acceleration(&accel);
    buffer[0] = 0x07;
    buffer[1] = 0xAA;
    buffer[2] = accel.x >> 8;
    buffer[3] = accel.x;
    buffer[4] = accel.y >> 8;
    buffer[5] = accel.y;
    buffer[6] = accel.z >> 8;
    buffer[7] = accel.z;
    
    accel_power_down();
    
    rm1_send_data(buffer, buffer[0] + 1);
    LED_GREEN_ON();
    WAIT_MS(500);    
    rm1_uart_flush_rx_buffer();
  } 
}


void test_battery(void) {
  uint8_t buffer[3];
  uint8_t battVoltage100mV;
  
  while (1) {
    LED_YELLOW_ON();
    battVoltage100mV = adc12_measure_value_100mv();
    LED_YELLOW_OFF();
    
    buffer[0] = 0x02;
    buffer[1] = 0xAB;
    buffer[2] = battVoltage100mV;    
    
    rm1_send_data(buffer, buffer[0] + 1);
    LED_GREEN_ON();
    WAIT_MS(500);    
    rm1_uart_flush_rx_buffer();  
  }
}


void test_ubx(void) {
  rm1_power_down();  
  ubx_frame_init();
  frame_init(get_my_gps_id());
  ubx_power_up();

  while(1) {
    if (ubx_start_session(0, 13)) {
      LED_RED_OFF();
      LED_GREEN_ON();
    } else {
      LED_GREEN_OFF();   
      LED_RED_ON();
    }
    WAIT_MS(500);        
  }
}


void test_dev(void) {
  uint16_t result;
  uint8_t buffer[32];
  uint8_t src1[] = {0x10, 0x76, 0x01, 0x02, 0x03, 0x10, 0x03};                // OK 4 bytes 0x76, 0x01, 0x02, 0x03
  //uint8_t src2[] = {0x10, 0x76, 0x01, 0x10, 0x10, 0x02, 0x03, 0x10, 0x03};  // OK 5 bytes 0x76, 0x01, 0x10, 0x02, 0x03  
  //uint8_t src3[] = {0x76, 0x01, 0x10, 0x10, 0x02, 0x03, 0x10, 0x03};        // KO header
  //uint8_t src4[] = {0x10, 0x76, 0x01, 0x10, 0x02, 0x03, 0x03};              // KO inner
 
  result = ubx_extract_frame(buffer, src1, 3);
  
  rm1_send_data(buffer, result);
  LED_GREEN_ON();
  while(1);
}