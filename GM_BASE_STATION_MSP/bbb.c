/***********************************************************************************
Author      :     Laurent Folladore
Date        :     23.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     bbb.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     BeagleBone Black

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#include "bbb.h"

#include "bbb_commands.h"
#include "bbb_pin_definition.h"
#include "bbb_uart.h"
#include "frame.h"
#include "io.h"
#include "project.h"
#include "timer.h"
#include "util.h"

#include <io430.h>
#include <string.h>


#define BBB_STARTUP_TIMEOUT_MS 100
#define BBB_SHUTDOWN_TIME_S 30
#define BBB_SHUTDOWN_FAST_TIME_S 1

#define BBB_RESPONSE_TIMEOUT_MS 5000 
#define BBB_FRAME_TIMEOUT_MS 1000

#define SIZE_INDEX 0
#define CMD_INDEX  1
#define ARG_INDEX  2

#define FRAME_BBB_SIZE_INDEX (BBB_DATA_INDEX + SIZE_INDEX)
#define FRAME_BBB_CMD_INDEX  (FRAME_BBB_SIZE_INDEX + CMD_INDEX)
#define FRAME_BBB_ARG_INDEX  (FRAME_BBB_SIZE_INDEX + ARG_INDEX)


typedef enum {
  BBB_WAIT_SIZE,
  BBB_WAIT_DATA,
} bbb_frame_state_t;


typedef struct {
  uint8_t index;
  uint8_t sizeLeft;
  bbb_frame_state_t state;
} bbb_frame_t;


uint8_t cmdSetStationName[16] =        {0x03, BBB_SET_STATION_NAME};
uint8_t cmdSetSessionNumber[4] =       {0x03, BBB_SET_SESSION_NUMBER};
uint8_t cmdSetTime[6] =                {0x05, BBB_SET_TIME};
uint8_t cmdSetInfo[5] =                {0x04, FT_INFO, 255};

const uint8_t cmdPrepareNewSession[] = {0x01, BBB_PREPARE_NEW_SESSION};
const uint8_t cmdGetFtpParameters[] =  {0x01, BBB_GET_FTP_PARAMETERS};
const uint8_t cmdShutdown[] =          {0x01, BBB_SHUTDOWN};
              
const uint8_t cmdStartTreatment[] =    {0x01, BBB_START_TREATMENT};

static bbb_frame_t bbbFrame;
static bool hasBeenPoweredUp = false;


void bbb_frame_fill(void) {
  uint16_t readCount;
  
  // SIZE CMD ARG0..ARGN
  ASSERT(frame.state == FS_FILLING, 0x80);
  ASSERT(frame.data[FRAME_TYPE_INDEX] == FT_BBB, 0x81);
    
  // Timeout case
  if (timer_has_t1_timeout_occured()) {
    timer_clear_t1_timeout_occured();
    // Currently constituted frame is discarded
    bbb_frame_init();
    frame_init();
    return;
  }
  
  while (bbb_uart_get_read_available() && (frame.state == FS_FILLING)) {
    // Timeout case
    if (timer_has_t1_timeout_occured()) {
      timer_clear_t1_timeout_occured();
      // Currently constituted frame is discarded
      bbb_frame_init();
      frame_init();
      return;
    }

    switch(bbbFrame.state) {
    case BBB_WAIT_SIZE:
      ASSERT(bbb_uart_read(&frame.data[FRAME_BBB_SIZE_INDEX], 1) == 1, 0x82);
      bbbFrame.sizeLeft = frame.data[FRAME_BBB_SIZE_INDEX];
      bbbFrame.index = FRAME_BBB_SIZE_INDEX + 1;
      
      if (bbbFrame.sizeLeft < (sizeof(frame.data) - 1)) {
        bbbFrame.state = BBB_WAIT_DATA;
        timer_start_t1(BBB_FRAME_TIMEOUT_MS, NULL);        
      } else {
        bbb_frame_init();
        frame_init();
      }      
      break;
      
    case BBB_WAIT_DATA:
      readCount = bbb_uart_read(&frame.data[bbbFrame.index], bbbFrame.sizeLeft);      
      bbbFrame.sizeLeft -= readCount;
      bbbFrame.index += readCount;
      
      if (bbbFrame.sizeLeft == 0) {
        timer_stop_t1();
        bbbFrame.state = BBB_WAIT_SIZE;
        frame.size = FRAME_BBB_SIZE_INDEX + frame.data[FRAME_BBB_SIZE_INDEX] + 1;
        frame.state = FS_FILLED;
        frame.action.byte = 0;
        frame.action.flag.fromBbbToInterpret = true;
      }
      break;      
    }
  }
}


bool bbb_send_command(const uint8_t* pCmd, uint8_t* pResult, uint8_t maxResultSize) {
  uint8_t totalToSend;
  uint8_t sentCount;  

  totalToSend = pCmd[SIZE_INDEX] + 1;
  sentCount = 0;
  do {
    sentCount += bbb_uart_write(&pCmd[sentCount], totalToSend - sentCount);
  } while (sentCount < totalToSend);
  
  ASSERT(frame.state == FS_FREE, 0x83);
  frame_init();
  
  // Read answer
  frame.data[FRAME_TYPE_INDEX] = FT_BBB;
  frame.state = FS_FILLING;
  timer_start_t1(BBB_RESPONSE_TIMEOUT_MS, NULL);
  while(frame.state == FS_FILLING) {
    bbb_frame_fill();
  }
  timer_stop_t1();

  // Timeout case
  if (frame.state != FS_FILLED) {
    frame_init();
    return false; 
  }

  if (pResult) {
    uint8_t copySize = MIN(maxResultSize, frame.data[FRAME_BBB_SIZE_INDEX] + 1);
    memcpy(pResult, &frame.data[FRAME_BBB_SIZE_INDEX], copySize); 
  }

  bool success = frame.data[FRAME_BBB_SIZE_INDEX] && (pCmd[CMD_INDEX] == frame.data[FRAME_BBB_CMD_INDEX]);
  frame_init();
  return success;
}


void bbb_send_shutdown() {
  uint8_t totalToSend = 2;
  uint8_t sentCount = 0;  
  // If somehow bbb_uart_write only returns 0, watchdog will eventually force a reset
  do {
    sentCount += bbb_uart_write(&cmdShutdown[sentCount], totalToSend - sentCount);
  } while (sentCount < totalToSend);
  for (uint8_t i = 0; i < BBB_SHUTDOWN_TIME_S; i++) {   
    WAIT_MS(1000);
    watchdog_clear();
  }   
}


void bbb_frame_init(void) {
  bbbFrame.sizeLeft = 0;
  bbbFrame.index = 0;
  bbbFrame.state = BBB_WAIT_SIZE;
}


void bbb_power_down_fast(void) {
  // Do not send a shutdown command even if BBB was up
  hasBeenPoweredUp = false;
  bbb_power_down();

  for (uint8_t i = 0; i < BBB_SHUTDOWN_FAST_TIME_S; i++) {   
    WAIT_MS(1000);
    watchdog_clear();
  }
}


void bbb_power_down(void) {
  // All BBB lines are set as input with pull-down
  if (hasBeenPoweredUp) {
    bbb_send_command(cmdShutdown, NULL, 0);
  }
  
  bbb_uart_uninit();
  
  // As input
  CLR_BBB_IO0_DIR();       
  CLR_BBB_IO1_DIR();       
  CLR_BBB_nSYS_RESET_DIR();
  CLR_BBB_nRTS_DIR();
  CLR_BBB_nCTS_DIR();      
  CLR_BBB_TX_DIR();        
  CLR_BBB_RX_DIR();
  
  // Pull-down
  CLR_BBB_IO0_OUT();
  CLR_BBB_IO1_OUT();       
  CLR_BBB_nSYS_RESET_OUT();
  CLR_BBB_nRTS_OUT();
  CLR_BBB_nCTS_OUT();
  CLR_BBB_TX_OUT();
  CLR_BBB_RX_OUT();
  
  // Activate pull resistor
  SET_BBB_IO0_REN();
  SET_BBB_IO1_REN();       
  SET_BBB_nSYS_RESET_REN();
  SET_BBB_nRTS_REN();
  SET_BBB_nCTS_REN();      
  SET_BBB_TX_REN();
  SET_BBB_RX_REN();
  
  if (hasBeenPoweredUp) {
    for (uint8_t i = 0; i < BBB_SHUTDOWN_TIME_S; i++) {   
      WAIT_MS(1000);
      watchdog_clear();
    }      
  }
  BBB_SUPPLY_OFF();
  hasBeenPoweredUp = false;
}


static void bbb_data_receive_callback(void) {
  __no_operation();
}


static void bbb_tx_buffer_not_full_callback(void) {
  __no_operation();
}


static void bbb_tx_buffer_empty_callback(void) {
  __no_operation();
}


static void bbb_rx_buffer_overflow_callback(void) {
  TRAP(0x00, 0, 0);
}


static bool power_up(void) {
  BBB_SUPPLY_ON();
  hasBeenPoweredUp = true;
  
  // Deactivate pull resistor                                
  CLR_BBB_IO0_REN();                                         
  CLR_BBB_IO1_REN();                                         
  CLR_BBB_nSYS_RESET_REN();                                  
  CLR_BBB_nRTS_REN();                                        
  CLR_BBB_nCTS_REN();                                        
  CLR_BBB_TX_REN();                                          
  CLR_BBB_RX_REN();                                          
                                                             
  // Wait for BBB_nSYS_RESET before setting output lines
  timer_start_t1(BBB_STARTUP_TIMEOUT_MS, NULL);
  while (!GET_BBB_nSYS_RESET_IN() && !timer_has_t1_timeout_occured());
  timer_stop_t1();
  if (timer_has_t1_timeout_occured()) {
    // Make sure the BBB is powered down correctly if we fail to power it up
    timer_clear_t1_timeout_occured();
    hasBeenPoweredUp = false;
    bbb_power_down();
    return false;
  }
  
  bbb_uart_init(bbb_data_receive_callback,
              bbb_tx_buffer_not_full_callback,
              bbb_tx_buffer_empty_callback,
              bbb_rx_buffer_overflow_callback,
              UART_115200, PARITY_NONE, STOP_BITS_1);
  
  return true;
}


void bbb_power_up(void) {
  uint8_t retry = 5;
  while (!power_up() && retry--);
  ASSERT(retry > 0, 0x84);
}