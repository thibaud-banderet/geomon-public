/***********************************************************************************
Author      :     Laurent Folladore
Date        :     09.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     rm1.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Y-Lynx RM1

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#include "rm1.h"

#include "frame.h"
#include "io.h"
#include "nvs_uart.h"
#include "project.h"
#include "rm1_pin_definition.h"
#include "rm1_uart.h"
#include "rm1_commands.h"
#include "timer.h"
#include "util.h"

#include <io430.h>
#include <string.h>


#define GPS_COUNT_MAX 16 // Review timeslot planning in rm1.c in case of modification

#define ISM_DEV_FREQUENCY  REDACTED
#define ISM_PROD_FREQUENCY REDACTED

#define ISM_FCC_FREQUENCY0 REDACTED
#define ISM_FCC_FREQUENCY1 REDACTED

#define ISM_DEV_POWER      0x10
#define ISM_PROD_POWER     0x3B

#define SYNC_SERVER_ADDRESS ISM_BASE_STATION_ADDRESS // BASE is the sync server
#define ISM_HOST_BAUDRATE 115200

#define RM1_HOST_BAUDRATE0 ((uint8_t)(ISM_HOST_BAUDRATE >> 16))
#define RM1_HOST_BAUDRATE1 ((uint8_t)(ISM_HOST_BAUDRATE >> 8))
#define RM1_HOST_BAUDRATE2 ((uint8_t)(ISM_HOST_BAUDRATE))

#define RM1_TIMESLOT_COUNT 52
#define RM1_TIMESLOT_DURATION 34  // Change frame.h DATA_SIZE_MAX if you change this

#define RM1_RESPONSE_TIMEOUT_MS 100
#define RM1_FRAME_TIMEOUT_MS 100
#define RM1_POWER_UP_TIME_MS 1000
#define RM1_CHANGE_BAUDRATE_TIME_MS 2

#define SIZE_INDEX 0
#define CMD_INDEX  1
#define ARG_INDEX  2

#define FRAME_RM1_SIZE_INDEX (RM1_DATA_INDEX + SIZE_INDEX)
#define FRAME_RM1_CMD_INDEX  (FRAME_RM1_SIZE_INDEX + CMD_INDEX)
#define FRAME_RM1_ARG_INDEX  (FRAME_RM1_SIZE_INDEX + ARG_INDEX)

#define TIMESLOT_RX_ALLOWED 0x01
#define TIMESLOT_TX_ALLOWED 0x02

#define RM1_SYNC_OUT       0x01
#define RM1_TIMESLOT_OUT   0x02
#define RM1_SYNC_TIME_OUT  0x03
#define RM1_SYNC_IN        0x04
#define RM1_TX_PENDING_OUT 0x05
#define RM1_TX_ACK_OUT     0x06

#define SYNC_RX_MODE_NONE 0
#define SYNC_RX_MODE_RF 1
#define SYNC_TX_MODE_NONE 0
#define SYNC_TX_MODE_RF 1

#define MULTICAST_ADDRESS 0xFF

// 32 bits patterns
#define ISM_PATTERN0 REDACTED // REDACTED
#define ISM_PATTERN1 REDACTED
#define ISM_PATTERN2 REDACTED
#define ISM_PATTERN3 REDACTED
#define ISM_PATTERN4 REDACTED
#define ISM_PATTERN5 REDACTED
#define ISM_PATTERN6 REDACTED
#define ISM_PATTERN7 REDACTED
#define ISM_PATTERN8 REDACTED
#define ISM_PATTERN9 REDACTED
#define ISM_PATTERNA REDACTED
#define ISM_PATTERNB REDACTED
#define ISM_PATTERNC REDACTED
#define ISM_PATTERND REDACTED


typedef enum {
  RM1_WAIT_SIZE,
  RM1_WAIT_DATA,
} rm1_frame_state_t;


typedef struct {
  uint8_t index;
  uint8_t sizeLeft;
  rm1_frame_state_t state;
} rm1_frame_t;


typedef struct {
  uint32_t frequency;
  uint32_t pattern;
  uint8_t power;    
} profile_t;


static const profile_t profiles[15] = {
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERN0, .power = ISM_PROD_POWER},
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERN1, .power = ISM_PROD_POWER},
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERN2, .power = ISM_PROD_POWER},
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERN3, .power = ISM_PROD_POWER},
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERN4, .power = ISM_PROD_POWER},
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERN5, .power = ISM_PROD_POWER},
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERN6, .power = ISM_PROD_POWER},
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERN7, .power = ISM_PROD_POWER},
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERN8, .power = ISM_PROD_POWER},
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERN9, .power = ISM_PROD_POWER},
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERNA, .power = ISM_PROD_POWER},
  {.frequency = ISM_PROD_FREQUENCY, .pattern = ISM_PATTERNB, .power = ISM_PROD_POWER},
  {.frequency = ISM_FCC_FREQUENCY0, .pattern = ISM_PATTERNC, .power = ISM_PROD_POWER},  // 0x0C FCC frequency used
  {.frequency = ISM_FCC_FREQUENCY1, .pattern = ISM_PATTERND, .power = ISM_PROD_POWER},  // 0x0D FCC frequency used
  {.frequency = ISM_DEV_FREQUENCY,  .pattern = ISM_PATTERN0, .power = ISM_DEV_POWER},  // 0x0E DEV parameters
};                                                                                     // 0x0F Doesn't exist as it is used for TEST functions


static const uint8_t confSetHostBaudrate[] =     {0x04, CMD_SET_HOST_BAUDRATE, RM1_HOST_BAUDRATE0, RM1_HOST_BAUDRATE1, RM1_HOST_BAUDRATE2};
static const uint8_t confSetTimeslotCount[] =    {0x02, CMD_SET_TIMESLOT_COUNT, RM1_TIMESLOT_COUNT};
static const uint8_t confSetTimeslotDuration[] = {0x02, CMD_SET_TIMESLOT_DURATION, RM1_TIMESLOT_DURATION};
static const uint8_t confSetSyncTxMode[] =       {0x02, CMD_SET_SYNC_TX_MODE, SYNC_TX_MODE_RF};
static const uint8_t confSetSyncRxMissMax[] =    {0x02, CMD_SET_SYNC_RX_MISS_MAX, 0x02};
static const uint8_t confSetGpio0Signal[] =      {0x02, CMD_SET_GPIO0_SIGNAL, RM1_TX_PENDING_OUT};
static const uint8_t confSetGpio1Signal[] =      {0x02, CMD_SET_GPIO1_SIGNAL, RM1_SYNC_OUT};

static uint8_t confSetAddress[] =                {0x02, CMD_SET_ADDRESS, 0x00};
static uint8_t confSetDestAddress[] =            {0x02, CMD_SET_DEST_ADDRESS, SYNC_SERVER_ADDRESS};
static uint8_t confSetTimeslotType[] =           {0x03, CMD_SET_TIMESLOT_TYPE, 0x00, 0x00};
static uint8_t confSetSyncRxMode[] =             {0x02, CMD_SET_SYNC_RX_MODE, 0x00};
static uint8_t confSetHostDataMode[] =           {0x02, CMD_SET_HOST_DATA_MODE, 0x00};
static uint8_t confSetFrequency[] =              {0x05, CMD_SET_FREQUENCY, 0x00, 0x00, 0x00, 0x00};
static uint8_t confSetPattern[] =                {0x05, CMD_SET_PATTERN, 0x00, 0x00, 0x00, 0x00};

static rm1_frame_t rm1Frame;

static bool txPending;

static volatile uint8_t syncCount = 0;

static uint16_t rm1SendSequence; // incremented each send call

//  Timeslots organisation
//
//  1 SYNC written as S
//  1 BASE written as B
//  16 GPS written as G0..15
//
//  Timeslots         0   1   2   3   4   5   6   7   8   9  10  11  12  13  14  15  16  17  18  19  20  21  22  23  24  25  26  27  28  29  30  31  32  33  34  35  36  37  38  39  40  41  42  43  44  45  46  47  48  49  50  51
//  Tx Allowed        S   B  G0  G1  G2  G3  G4  G5  G6  G7  G8  G9 G10 G11 G12 G13 G14 G15   B  G0  G1  G2  G3  G4  G5  G6  G7  G8  G9 G10 G11 G12 G13 G14 G15   B  G0  G1  G2  G3  G4  G5  G6  G7  G8  G9 G10 G11 G12 G13 G14 G15 
//  GPS Rx allowed        X                                                                   X                                                                   X
//  BASE Rx allowed           X   X   X   X   X   X   X   X   X   X   X   X   X   X   X   X       X   X   X   X   X   X   X   X   X   X   X   X   X   X   X   X       X   X   X   X   X   X   X   X   X   X   X   X   X   X   X   X

static void set_tx_pending(bool state) {
  txPending = state;
  if (txPending) {
    SET_RM1_GPIO0_IE();
    LED_GREEN_ON();    
  } else {
    CLR_RM1_GPIO0_IE(); 
    LED_GREEN_OFF();    
  }
}


static void rm1_enable_sync_count(bool enable) {
  if (enable) {
    syncCount = 0;
    SET_RM1_GPIO1_IE(); // SYNC
  } else {
    CLR_RM1_GPIO1_IE(); // SYNC
  }
}


void rm1_frame_init(void) {
  rm1Frame.sizeLeft = 0;
  rm1Frame.index = 0;
  rm1Frame.state = RM1_WAIT_SIZE;
}


#if RM1_TIMESLOT_COUNT != 52
#error Adapt the timeslot type allocation in isServerTxTimeslot and determineTimeslotType
#endif
static bool is_server_tx_timeslot(uint8_t timeslot) {
  return ((timeslot == 1) ||
          (timeslot == 1 + (GPS_COUNT_MAX + 1)) ||
          (timeslot == 1 + (2*(GPS_COUNT_MAX + 1))));
}


static uint8_t determine_timeslot_type(uint8_t address, uint8_t timeslot) {
  if (address == SYNC_SERVER_ADDRESS) {
    // Server
    if (is_server_tx_timeslot(timeslot)) {
      return TIMESLOT_TX_ALLOWED;
    } else {
      return TIMESLOT_RX_ALLOWED;
    }
  } else {
    // GPS
    if ((timeslot == (2+address)) ||
        (timeslot == (2+address) + (GPS_COUNT_MAX + 1)) ||
        (timeslot == (2+address) + (2*(GPS_COUNT_MAX + 1)))) {
      return TIMESLOT_TX_ALLOWED;
    } else if (is_server_tx_timeslot(timeslot)) {
      return TIMESLOT_RX_ALLOWED;      
    } else {
      return 0;
    }
  }
}


static bool rm1_send_command(const uint8_t* pCmd, uint8_t* pResult, uint8_t maxResultSize) {
  ASSERT(rm1_uart_write(pCmd, pCmd[SIZE_INDEX]+1) == pCmd[SIZE_INDEX] + 1, 0x99);

  ASSERT((frame.state == FS_FREE), 0x9A);
  // Read answer
  frame.data[FRAME_TYPE_INDEX] = FT_ISM;
  frame.state = FS_FILLING;
  timer_start_t1(RM1_RESPONSE_TIMEOUT_MS, NULL);
  while(frame.state == FS_FILLING) {
    rm1_frame_fill();
  }
  timer_stop_t1();

  // Timeout case
  if (frame.state != FS_FILLED) {
    frame_init(get_my_gps_id());
    return false;
  }

  if (pResult) {
    uint8_t copySize = MIN(maxResultSize, frame.data[FRAME_RM1_SIZE_INDEX] + 1);
    memcpy(pResult, &frame.data[FRAME_RM1_SIZE_INDEX], copySize); 
  }

  bool success = frame.data[FRAME_RM1_SIZE_INDEX] && (pCmd[CMD_INDEX] == frame.data[FRAME_RM1_CMD_INDEX]);
  frame_init(get_my_gps_id());
  return success;
}


static void rm1_data_receive_callback(void) {
  __no_operation();
}


static void rm1_tx_buffer_not_full_callback(void) {
  __no_operation();
}


static void rm1_tx_buffer_empty_callback(void) {
  __no_operation();
}


static void rm1_rx_buffer_overflow_callback(void) {
  TRAP(0x12);
}


void rm1_power_down(void) {
  // All RM1 lines are set as input with pull-down
  
  rm1_enable_sync_count(false);
  
  rm1_uart_uninit();
  
  // As input
  CLR_RM1_TX_DIR();
  CLR_RM1_RX_DIR();
  CLR_RM1_GPIO0_DIR();
  CLR_RM1_GPIO1_DIR();
  CLR_RM1_BOOT0_DIR();
  CLR_RM1_nRST_DIR();
  CLR_RM1_RTS_DIR();
  CLR_RM1_CTS_DIR();
  
  // Pull-down
  CLR_RM1_TX_OUT();
  CLR_RM1_RX_OUT();
  CLR_RM1_GPIO0_OUT();
  CLR_RM1_GPIO1_OUT();
  CLR_RM1_BOOT0_OUT();
  CLR_RM1_nRST_OUT();
  CLR_RM1_RTS_OUT();
  CLR_RM1_CTS_OUT();
  
  // Activate pull resistor
  SET_RM1_TX_REN();
  SET_RM1_RX_REN();
  SET_RM1_GPIO0_REN();
  SET_RM1_GPIO1_REN();
  SET_RM1_BOOT0_REN();
  SET_RM1_nRST_REN();
  SET_RM1_RTS_REN();
  SET_RM1_CTS_REN();    

  RM1_SUPPLY_OFF();
  
  rm1_uart_flush_rx_buffer();
  rm1_uart_flush_tx_buffer();
}


void rm1_program_configure(void) {
  CLR_RM1_nRST_DIR();
}


void rm1_power_up(void) {
  
  RM1_SUPPLY_ON();

  // Deactivate pull resistor
  CLR_RM1_TX_REN();
  CLR_RM1_RX_REN();  
  CLR_RM1_GPIO0_REN();
  CLR_RM1_GPIO1_REN();  
  CLR_RM1_BOOT0_REN();
  CLR_RM1_nRST_REN();
  
  // Set direction (excepted uart which is done in uart_init)
  CLR_RM1_BOOT0_OUT(); // Reset in normal mode (!program)
  SET_RM1_BOOT0_DIR();

  CLR_RM1_nRST_OUT();  // Reset
  SET_RM1_nRST_DIR();
  WAIT_MS(10);
  SET_RM1_nRST_OUT();  // !Reset
    
  rm1_uart_init(rm1_data_receive_callback,
                rm1_tx_buffer_not_full_callback,
                rm1_tx_buffer_empty_callback,
                rm1_rx_buffer_overflow_callback,
                UART_9600, PARITY_NONE, STOP_BITS_1);
  
  WAIT_MS(RM1_POWER_UP_TIME_MS);
}


bool rm1_configure(uint8_t profile, uint8_t address) {  
  syncCount = 0;
  set_tx_pending(false);
    
  ASSERT(profile < 15, 0x9B);
    
  // Prepare commands depending on profile
  confSetFrequency[ARG_INDEX + 0] = profiles[profile].frequency >> 24;
  confSetFrequency[ARG_INDEX + 1] = profiles[profile].frequency >> 16;
  confSetFrequency[ARG_INDEX + 2] = profiles[profile].frequency >> 8;
  confSetFrequency[ARG_INDEX + 3] = profiles[profile].frequency >> 0;  
  confSetPattern[ARG_INDEX + 0] = profiles[profile].pattern >> 24;
  confSetPattern[ARG_INDEX + 1] = profiles[profile].pattern >> 16;
  confSetPattern[ARG_INDEX + 2] = profiles[profile].pattern >> 8;
  confSetPattern[ARG_INDEX + 3] = profiles[profile].pattern >> 0; 
  
  confSetSyncRxMode[ARG_INDEX] = SYNC_RX_MODE_NONE;
  if (!rm1_send_command(confSetSyncRxMode, NULL, 0)) {
    return false;
  }

  if (!rm1_send_command(confSetHostBaudrate, NULL, 0)) {
    return false;
  }
  
  rm1_uart_init(rm1_data_receive_callback,
                rm1_tx_buffer_not_full_callback,
                rm1_tx_buffer_empty_callback,
                rm1_rx_buffer_overflow_callback,
                UART_115200, PARITY_NONE, STOP_BITS_1);

  WAIT_MS(RM1_CHANGE_BAUDRATE_TIME_MS);
  
  confSetAddress[ARG_INDEX] = address;
  if (!rm1_send_command(confSetAddress, NULL, 0)) {
    return false;
  }      

  if (!rm1_send_command(confSetFrequency, NULL, 0)) {
    return false;
  }      

  if (!rm1_send_command(confSetPattern, NULL, 0)) {
    return false;
  }            

  if (!rm1_send_command(confSetTimeslotCount, NULL, 0)) {
    return false;
  }

  if (!rm1_send_command(confSetTimeslotDuration, NULL, 0)) {
    return false;
  }

  if (!rm1_send_command(confSetSyncRxMissMax, NULL, 0)) {
    return false;
  }

  if (!rm1_send_command(confSetGpio0Signal, NULL, 0)) {
    return false;
  }

  if (!rm1_send_command(confSetGpio1Signal, NULL, 0)) {
    return false;
  } 

  for (uint8_t i = 0; i < confSetTimeslotCount[ARG_INDEX]; i++) {
    confSetTimeslotType[ARG_INDEX] = i;
    confSetTimeslotType[ARG_INDEX + 1] = determine_timeslot_type(address, i);
    if (!rm1_send_command(confSetTimeslotType, NULL, 0)) {
      return false;
    }          
  }

  if (address == SYNC_SERVER_ADDRESS) {
    if (!rm1_send_command(confSetSyncTxMode, NULL, 0)) {
      return false;
    }

    confSetDestAddress[ARG_INDEX] = MULTICAST_ADDRESS;
    if (!rm1_send_command(confSetDestAddress, NULL, 0)) {
      return false;
    }

    if (!rm1_send_command(confSetHostDataMode, NULL, 0)) {
      return false;
    }    
    
  } else {
    confSetSyncRxMode[ARG_INDEX] = SYNC_RX_MODE_RF;
    if (!rm1_send_command(confSetSyncRxMode, NULL, 0)) {
      return false;
    }

    confSetDestAddress[ARG_INDEX] = SYNC_SERVER_ADDRESS;
    if (!rm1_send_command(confSetDestAddress, NULL, 0)) {
      return false;
    }    

    confSetHostDataMode[ARG_INDEX] = 0x01;
    if (!rm1_send_command(confSetHostDataMode, NULL, 0)) {
      return false;
    }
  }
  
  rm1_enable_sync_count(true);    
  return true; 
}


void rm1_init(void) {
  rm1SendSequence = 1;
  SET_RM1_GPIO0_IES(); // Falling edge for TX_PENDING to detect end of tx
  CLR_RM1_GPIO1_IES(); // Rising edge for SYNC to detect synchronization
}


void rm1_frame_fill(void) {
  uint16_t readCount;
  
  // SIZE CMD ARG0..ARGN
  ASSERT((frame.state == FS_FILLING), 0x9C);
  ASSERT((frame.data[FRAME_TYPE_INDEX] == FT_ISM), 0x9D);
    
  // Timeout case
  if (timer_has_t1_timeout_occured()) {
    timer_clear_t1_timeout_occured();
    rm1_frame_init();
    frame_init(get_my_gps_id());
    return;
  }
  
  while (rm1_uart_get_read_available() && (frame.state != FS_FILLED)) {
    switch(rm1Frame.state) {
     
    case RM1_WAIT_SIZE:
      ASSERT(rm1_uart_read(&frame.data[FRAME_RM1_SIZE_INDEX], 1) == 1, 0x9E);

      rm1Frame.sizeLeft = frame.data[FRAME_RM1_SIZE_INDEX];
      rm1Frame.index = FRAME_RM1_SIZE_INDEX + 1;
      
      if (rm1Frame.sizeLeft < (sizeof(frame.data) - 1)) {
        rm1Frame.state = RM1_WAIT_DATA;
      }
      
      timer_start_t1(RM1_FRAME_TIMEOUT_MS, NULL);
      break;
      
    case RM1_WAIT_DATA:
      readCount = rm1_uart_read(&frame.data[rm1Frame.index], rm1Frame.sizeLeft);      
      rm1Frame.sizeLeft -= readCount;
      rm1Frame.index += readCount;
      
      if (rm1Frame.sizeLeft == 0) {
        timer_stop_t1();
        rm1Frame.state = RM1_WAIT_SIZE;
        frame.size = FRAME_RM1_SIZE_INDEX + frame.data[FRAME_RM1_SIZE_INDEX] + 1;
        frame.state = FS_FILLED;
        frame.action.byte = 0;
        frame.action.flag.interpret = true;
        frame.action.flag.store = true;

        if (frame.data[FRAME_RM1_CMD_INDEX] == IND_ERROR) {
          set_tx_pending(false);
        }
      }
      break;      
    }
  }
}


bool rm1_send_data(uint8_t* pData, uint8_t size) {
  uint8_t buffer[2];
  buffer[0] = size + 1;
  buffer[1] = CMD_SEND_DATA;
  
  if (rm1_uart_get_write_available() < buffer[0]) {
    return false;
  }
  
  ASSERT(rm1_uart_write(buffer, 2) == 2, 0x9F);
  ASSERT(rm1_uart_write(pData, size) == size, 0xA0);
  
  set_tx_pending(true);
  
  if(!++rm1SendSequence) {
    rm1SendSequence = 1;
  }
  
  return true;
}


bool rm1_send_data_prefixed_with_size(uint8_t* pData, uint8_t size) {
  uint8_t buffer[3];
  buffer[0] = size + 2;
  buffer[1] = CMD_SEND_DATA;
  buffer[2] = size;
  
  if (rm1_uart_get_write_available() < buffer[0]) {
    return false;
  }
  
  rm1_uart_write(buffer, 3);
  rm1_uart_write(pData, size);
  
  set_tx_pending(true);
  
  if(!++rm1SendSequence) {
    rm1SendSequence = 1;
  }
  
  return true;
}


void rm1_gpio0_isr(void) {  // TX_PENDING
  set_tx_pending(false);
}


void rm1_gpio1_isr(void) {  // SYNC_OUT
  syncCount++;
}


bool rm1_is_tx_pending(void) {
  if (txPending) {
    LED_YELLOW_ON();
  } else {
    LED_YELLOW_OFF();
  }
  
  return txPending; 
}


// return 0 if not currently sending (else 1..65535)
uint16_t rm1_get_current_tx_send_sequence(void) {
  if (txPending) {
    return rm1SendSequence;
  }
  return 0;
}


__monitor uint8_t rm1_reset_sync_count(void) {
  uint8_t val;
  val = syncCount;
  syncCount = 0;
  return val;
}
