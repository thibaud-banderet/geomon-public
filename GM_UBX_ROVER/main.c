/***********************************************************************************
Author      :     Folladore Laurent
Date        :     11.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     main.c

uC          :     MSP430x24x1
C compiler  :     IAR Embedded Workbench

Object      :     GM_GPS Main application

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#include "accelerometer_sca3100.h"
#include "adc12.h"
#include "frame.h"
#include "io.h"
#include "ism_commands.h"
#include "neo_f9p.h"
#include "ubx_uart.h"
#include "project.h"
#include "rm1.h"
#include "rm1_commands.h"
#include "rm1_uart.h"
#include "switches.h"
#include "tests.h"
#include "timer.h"
#include "util.h"
#include "vector.h"

#include <io430.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>


#define ISM_REQ_SIZE_INDEX     0
#define ISM_REQ_CMD_INDEX      1
#define ISM_REQ_SEQUENCE_INDEX 2
#define ISM_REQ_ARG_INDEX      3
                                
#define ISM_RESP_SIZE_INDEX    0
#define ISM_RESP_CMD_INDEX     1
#define ISM_RESP_GPS_ID_INDEX  2
#define ISM_RESP_ARG_INDEX     3

#define CMD_SEND_DATA            0xD2
#define IND_RECEIVED_DATA        0xD3
#define IND_ERROR                0x03


typedef enum {
  ERR_NO_ERROR            = 0x00,
  ERR_INVALID_SIZE        = 0x02,
  ERR_INVALID_INDEX       = 0x03,
  ERR_INVALID_ARGUMENT    = 0x04,
  ERR_TIMEOUT             = 0x05,
  ERR_CONTEXT             = 0x06,
  ERR_INVALID_COMMAND     = 0x07,
} error_t;


typedef enum {
  GM_GPS_STATE_INACTIVE,   // UBX is off
  GM_GPS_STATE_CONFIGURE,  // Transitional state in which UBX is powered on and/or (re)configured
  GM_GPS_STATE_ACTIVE,     // UBX is on and configured, its data is collected
  GM_GPS_STATE_SLEEP,      // UBX is off, RM1 is off
} gm_gps_state_t;


typedef struct {
  uint16_t number;
  uint8_t durationMinute;
  uint8_t constellations;
} session_t;


typedef enum {
  TEST_NOP = 0,
  TEST_ACCELEROMETER = 1,
  TEST_BATTERY = 2,
  TEST_PROG_RM1 = 3,
  TEST_UBX = 7,  

  TEST_DEV = 0x0F,
} test_mode_t;


typedef enum {
  SLEEP_ON_LOW_BATTERY,
  SLEEP_ON_NO_SYNC,
} sleep_reason_t;


static uint16_t sleepTimeMinute = 0;
static sleep_reason_t sleepReason = SLEEP_ON_LOW_BATTERY;

static session_t session = {0};
static gm_gps_state_t newState = GM_GPS_STATE_INACTIVE;
static gm_gps_state_t state = GM_GPS_STATE_INACTIVE;
static uint8_t readSwitches = 0;

static uint8_t buffer[81] = {0}; // Used to send commands to UBX or RM1 and response to RM1 requests
static const uint8_t firmware[] = {FIRMWARE_VERSION};

static uint8_t lastRssi = 0;

static uint8_t lastCoordinate[COORDINATE_SIZE] = {0};

// + 1 because it also contains the size byte
static uint8_t post_filter_read_buffer[DATA_SIZE_MAX + 1] = {0};


uint8_t get_my_gps_id(void) {
  return readSwitches >> 4;
}


static uint8_t get_rf_channel_switch(void) {
  return readSwitches & 0x0F;
}


static bool is_new_sequence(uint8_t sequence) {
  bool result;
  // Because this is a static variable, this init line only runs the first time
  // Sequence number increments from 0 to 255 and then loops back
  static uint16_t lastSequence = 256;
  result = (sequence != lastSequence);
  lastSequence = sequence;
  return result;  
}


static void test_battery_level(void) {
  if (adc12_measure_value_100mv() < BATTERY_LEVEL_THRESHOLD_LOW_100mV) {
    sleepTimeMinute = LOW_BATTERY_SLEEP_TIME_MINUTE;
    sleepReason = SLEEP_ON_LOW_BATTERY;
    newState = GM_GPS_STATE_SLEEP;
  }
}


static void prepare_get_information(void) {
  uint8_t i = 0;
  vector16_t accel;
  accel_power_up();
  sca3100_read_acceleration(&accel);
  accel_power_down();
  
  buffer[ISM_RESP_SIZE_INDEX] = 13 + COORDINATE_SIZE + 17; // = 13 + 50 + 17 (for backwards compatibility) = 80 = 0x50  // 0
  buffer[ISM_RESP_CMD_INDEX] = GET_INFORMATION;                                         // 1

  buffer[ISM_RESP_GPS_ID_INDEX] = get_my_gps_id();                                      // 2
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;                                                 // 3 | DEPRECATED UniqueID[2]
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;
  buffer[ISM_RESP_ARG_INDEX + i++] = FIRMWARE_VERSION_NUMBER;                           // 5
  buffer[ISM_RESP_ARG_INDEX + i++] = adc12_measure_value_100mv();                       // 6
  buffer[ISM_RESP_ARG_INDEX + i++] = lastRssi;                                          // 7

  buffer[ISM_RESP_ARG_INDEX + i++] = accel.x >> 8;                                      // 8
  buffer[ISM_RESP_ARG_INDEX + i++] = accel.x;
  buffer[ISM_RESP_ARG_INDEX + i++] = accel.y >> 8;                                      // 10
  buffer[ISM_RESP_ARG_INDEX + i++] = accel.y;
  buffer[ISM_RESP_ARG_INDEX + i++] = accel.z >> 8;                                      // 12
  buffer[ISM_RESP_ARG_INDEX + i++] = accel.z;

  buffer[ISM_RESP_ARG_INDEX + i++] = 0;                                                 // 14 | DEPRECATED SDAvailableSize[2]      
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;       

  buffer[ISM_RESP_ARG_INDEX + i++] = 0;                                                 // 16 | DEPRECATED Statistics[15]      
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;      
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;                                     
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;      
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;                                          
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;      
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;                                     
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;      
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;                                        
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;
  buffer[ISM_RESP_ARG_INDEX + i++] = 0;
  
  memcpy(&buffer[ISM_RESP_ARG_INDEX + i++], lastCoordinate, COORDINATE_SIZE);           // 31-80
}
  

static void ism_frame_interpret(uint8_t* cmd) {
  ASSERT((frame.state == FS_FILLED), 0x81);
  ASSERT((frame.data[FRAME_TYPE_INDEX] == FT_ISM), 0x82);  
 
  if (!is_new_sequence(cmd[ISM_REQ_SEQUENCE_INDEX])) {
    return;
  }
  
  switch(cmd[ISM_REQ_CMD_INDEX]) {
  case SOFT_RESET:
    // SIZE CMD SEQUENCE GPS_ID
    if (cmd[ISM_REQ_SIZE_INDEX] == 3) {
      if ((cmd[ISM_REQ_ARG_INDEX] == 0xFF) || (cmd[ISM_REQ_ARG_INDEX] == get_my_gps_id())) {
        RESET();
      }
    }
    break;
    
  case GET_FIRMWARE_VERSION:
    // SIZE CMD SEQUENCE
    // This is unused
    if (cmd[ISM_REQ_SIZE_INDEX] == 2) {
      buffer[ISM_RESP_SIZE_INDEX] = 2 + sizeof(firmware) - 1; // -1 to remove the NULL byte at the end
      buffer[ISM_RESP_CMD_INDEX] = cmd[ISM_REQ_CMD_INDEX];
      buffer[ISM_RESP_GPS_ID_INDEX] = get_my_gps_id();
      
      memcpy(&buffer[ISM_RESP_ARG_INDEX], firmware, sizeof(firmware) - 1);
    }
    break;
    
  case GET_INFORMATION:
    // SIZE CMD SEQUENCE
    // This is unused, information is sent when receiving START_SESSION instead
    if (cmd[ISM_REQ_SIZE_INDEX] == 2) {
      prepare_get_information();
    }
    break;
    
  case STOP_SESSION:
    // SIZE CMD SEQUENCE    
    if (cmd[ISM_REQ_SIZE_INDEX] == 2) {
      newState = GM_GPS_STATE_INACTIVE;
    }
    break;
    
  case START_SESSION:
    // SIZE CMD SEQUENCE CONFIG_NUMBER SESSION_MSB SESSION_LSB PROFILE DURATION_MINUTE CONSTELLATIONS
    // Profile is deprecated but is kept for backwards compatibility
    // Size can be 8 with UBX rovers, last field contains constellations and frequencies information for UBX
    if (cmd[ISM_REQ_SIZE_INDEX] == 7 || cmd[ISM_REQ_SIZE_INDEX] == 8) {
      session_t newSession = session;

      newSession.number = (cmd[ISM_REQ_ARG_INDEX + 1] << 8) + cmd[ISM_REQ_ARG_INDEX + 2];
      // profile = cmd[ISM_REQ_ARG_INDEX + 3];

      // Guard against infinite session upon receiving a duration of 0 
      // (it is also guarded at the BBB and BASE MSP level but radio corruption may happen)
      if (cmd[ISM_REQ_ARG_INDEX + 4] != 0) {
        newSession.durationMinute = cmd[ISM_REQ_ARG_INDEX + 4];
      } else {
        newSession.durationMinute = 1;
      }

      if (cmd[ISM_REQ_SIZE_INDEX] == 8) {
        newSession.constellations = cmd[ISM_REQ_ARG_INDEX + 5];
      } else {
        newSession.constellations = 13;
      }
           
      ASSERT(state == GM_GPS_STATE_INACTIVE, 0x83);
      session = newSession;
      newState = GM_GPS_STATE_CONFIGURE;
      ubx_set_session_number(session.number);
      
      prepare_get_information();
    }
    break;
        
  case SLEEP:
    // Sleep as if we missed sync signals because the base turned off
    // That way if the base resets, we wake up no matter when that happens
    sleepTimeMinute = NO_SYNC_SLEEP_TIME_MINUTE;
    sleepReason = SLEEP_ON_NO_SYNC;
    newState = GM_GPS_STATE_SLEEP;
    break;    
    
  default:
    break;
  }
    
  if (buffer[ISM_RESP_SIZE_INDEX]) {
    rm1_send_data(buffer, buffer[ISM_RESP_SIZE_INDEX] + 1);
        
    buffer[ISM_RESP_SIZE_INDEX] = 0; // Avoid sending twice
  }
}


// Called by timer T2 timeout
static void end_of_session_callback(void) {
  newState = GM_GPS_STATE_INACTIVE;
}


static void load_default_values(void) {
  session.number = 0;
  
  lastCoordinate[0] = 0;
  
  state = GM_GPS_STATE_INACTIVE;
  newState = GM_GPS_STATE_INACTIVE;
  readSwitches = switches_get();
}


static void button_init(void) {
  CLR_BUTTON_DIR(); // As input
  SET_BUTTON_OUT(); // Chose pull UP
  SET_BUTTON_REN(); // Enable pull
  SET_BUTTON_IES(); // Falling edge
  SET_BUTTON_IE();  // Enable interrupt
}


void system_low_power(void) {
  ubx_power_down();
  rm1_power_down();
  accel_power_down();
}


// This is not called anywhere but it is still used, do not remove
int __low_level_init(void) {
  WDTCTL = WDTPW + WDTHOLD; // Stop WDT (Watch Dog Timer)
  return 1; // Allow variables init
}


static void rm1_tx_sequence_supervisor(void) {
  static uint16_t lastTxSendSequence = 0; // 0 = not tx

  // Check RM1 send sequence to avoid blocking state
  uint16_t currentTxSendSequence = rm1_get_current_tx_send_sequence();
  // Problem detected if same sendSequence and != 0
  ASSERT((!currentTxSendSequence || (currentTxSendSequence != lastTxSendSequence)), 0x84);
  lastTxSendSequence = currentTxSendSequence;
}


static void rm1_sync_supervisor(void) {
  // Synchronisation is each 1.768s (52 timeslots x 34ms)
  // Supervision is each ~7s, so syncCount > 1
  if (rm1_reset_sync_count() == 0) {
    sleepTimeMinute = NO_SYNC_SLEEP_TIME_MINUTE;
    sleepReason = SLEEP_ON_NO_SYNC;
    newState = GM_GPS_STATE_SLEEP;
  }
}


// Called in watchdog timer ISR context, each ~3.5s
static void supervisor_callback(void) {
  static uint8_t batteryTime = BATTERY_SUPERVISION_INTERVAL;
  static uint8_t rm1SyncTime = RM1_SYNC_SUPERVISION_INTERVAL;
  static uint8_t rm1TxTime = RM1_TX_SUPERVISION_INTERVAL;  
  
  if (!--batteryTime) {
    batteryTime = BATTERY_SUPERVISION_INTERVAL;
    test_battery_level();
  }
  
  if (!--rm1SyncTime) {
    rm1SyncTime = RM1_SYNC_SUPERVISION_INTERVAL;
    rm1_sync_supervisor();
  }  
  
  if (!--rm1TxTime) {
    rm1TxTime = RM1_TX_SUPERVISION_INTERVAL;
    rm1_tx_sequence_supervisor();
  }
}


static void clock_set_dco_1_mhz(void) {
  #pragma diag_suppress=Pa082 // Warning[Pa082]: undefined behavior: the order of volatile accesses is undefined in this statement
  BCSCTL1 = (BCSCTL1 & 0xF0) | (CALBC1_1MHZ & 0x0F); // Only 4 lower bits are modified
  #pragma diag_default=Pa082
  DCOCTL = CALDCO_1MHZ; 
}


static void clock_set_dco_8_mhz(void) {
  #pragma diag_suppress=Pa082 // Warning[Pa082]: undefined behavior: the order of volatile accesses is undefined in this statement  
  BCSCTL1 = (BCSCTL1 & 0xF0) | (CALBC1_8MHZ & 0x0F); // Only 4 lower bits are modified
  #pragma diag_default=Pa082  
  DCOCTL = CALDCO_8MHZ;        
}


static void clock_set_aclk_on_vlo(void) {
  // DIVA is supposed to be the ACLK divider but it does nothing
  BCSCTL1_bit.DIVA0 = 1;
  BCSCTL1_bit.DIVA1 = 1; 
  BCSCTL1_bit.XTS = 0;
  BCSCTL3_bit.LFXT1S0 = 0; // VLO
  BCSCTL3_bit.LFXT1S1 = 1; // VLO
  // ACLK = VLO = 12kHz
}


static void unused_pins_init(void) {
  // P1.1 to P1.5 input pull down (no BBB)
  P1DIR &= ~0x3E; // 0011 1110 = 0x3E
  P1OUT &= ~0x3E;
  P1REN |= 0x3E;
  
  // P2.6 to P2.7 input pull down (no RTC)
  P2DIR &= ~0xC0; // 1100 0000 = 0xC0
  P2OUT &= ~0xC0;
  P2REN |= 0xC0;  
  
  // P5.4 to P5.5 input pull down (No FLASH)
  P5DIR &= ~0x30; // 0011 0000 = 0x30
  P5OUT &= ~0x30;
  P5REN |= 0x30;    
}


/////////////////////
//     GM_GPS      //
/////////////////////
int main(void) {
 
  __delay_cycles(1000000); // Wait for voltage stabilization

  SVSCTL = 0x98; // Change the Brown out detector value (MSP will reset if under 2.9V)

  clock_set_aclk_on_vlo(); // Used for interval WDT
 
  // Power Supplies OFF by default
  RM1_SUPPLY_OFF();
  UBX_SUPPLY_OFF();
  ACCEL_SUPPLY_OFF();
  
  // Ports and pins
  E_SUPPLY1_DIR_OUTPUT();
  E_SUPPLY2_DIR_OUTPUT();
  E_3V3_ON_DIR_OUTPUT(); 

  LED_GREEN_DIR_OUTPUT();
  LED_YELLOW_DIR_OUTPUT();
  LED_RED_DIR_OUTPUT();

  while (adc12_measure_value_100mv() < BATTERY_LEVEL_THRESHOLD_LOW_100mV) {
    LED_GREEN_ON();
    LED_YELLOW_ON();
    LED_RED_ON();
    
    __delay_cycles(20000);
    
    LED_GREEN_OFF();
    LED_YELLOW_OFF();
    LED_RED_OFF();

    __delay_cycles(5000000);
  }

  if ((CALBC1_8MHZ == 0xFF) || (CALDCO_8MHZ == 0xFF)){
    while(1); // If calibration constants erased do not load, trap CPU!!
  }
  BCSCTL1 = CALBC1_8MHZ; // 1, 8, 12, 16MHz
  DCOCTL = CALDCO_8MHZ;
  
#ifdef SMCLK_EQUALS_MCLK_DIV_8   
  // SMCLK = MCLK/8 = 1MHz
  BCSCTL2_bit.DIVS0 = 1;
  BCSCTL2_bit.DIVS1 = 1;
#else
  #warning Adapt code to other division
#endif

  // LEDS ON
  LED_GREEN_ON();
  LED_YELLOW_ON();
  LED_RED_ON();
  
  WAIT_MS(500);
  
  // LEDS OFF
  LED_GREEN_OFF();
  LED_YELLOW_OFF();
  LED_RED_OFF();
  
  unused_pins_init();

  adc12_init();  
  switches_init();
  button_init();
  
  load_default_values();

  ubx_frame_init();
  rm1_frame_init();
  frame_init(get_my_gps_id());
  
  rm1_init();
  rm1_power_down();
  ubx_power_down();
  accel_power_down();
  
  __enable_interrupt();      
  
  rm1_power_up();
    
  if (get_rf_channel_switch() == RF_CHANNEL_SWITCH_TEST_MODE) {
    switch (get_my_gps_id()) {
    case TEST_NOP:
      LED_YELLOW_ON();
      while(1);
      break;
      
    case TEST_ACCELEROMETER:
      ASSERT(rm1_configure(0x0E, get_my_gps_id()), 0x85);
      test_accelerometer();
      break;
   
    case TEST_BATTERY:
      ASSERT(rm1_configure(0x0E, get_my_gps_id()), 0x86);       
      test_battery();
      break;
      
    case TEST_PROG_RM1:
      rm1_program_configure();      
      while(1) {
        __low_power_mode_0(); // Exited upon Rx on RM1 or UBX Uart
      }      
      break;
      
    case TEST_UBX:
      test_ubx();
      break;
     
    case TEST_DEV:
      test_dev();
      break;
    }    
  }
    
  ASSERT(rm1_configure(get_rf_channel_switch(), get_my_gps_id()), 0x87);

  timer_start_interval_wdt(1, supervisor_callback); 

  while (1) {
    __low_power_mode_0(); // Exited upon Rx on RM1 or UBX Uart
    __no_operation(); 

    if (!rm1_is_tx_pending() && ubx_post_filter_get_read_available()) {
      uint8_t post_filter_frame_size = ubx_post_filter_get_frame(post_filter_read_buffer);
      ASSERT(post_filter_frame_size <= DATA_SIZE_MAX + 1, 0x88);
      // Add + 1 to the indexes because the frame already has the size byte at the beginning
      ASSERT((post_filter_read_buffer[FRAME_TYPE_INDEX + 1] == FT_UBX) && (post_filter_read_buffer[FRAME_GPS_ID_INDEX + 1] == get_my_gps_id()), 0x89);
      rm1_send_data(post_filter_read_buffer, post_filter_frame_size);
    }
    
    if (frame.state == FS_FREE) {
      if (rm1_uart_get_read_available()) {
        frame.state = FS_FILLING;
        frame.data[FRAME_TYPE_INDEX] = FT_ISM;
        frame.data[FRAME_GPS_ID_INDEX] = get_my_gps_id();
      }

      if (ubx_uart_get_read_available()) {
        frame.state = FS_FILLING;
        frame.data[FRAME_TYPE_INDEX] = FT_UBX;        
        frame.data[FRAME_GPS_ID_INDEX] = get_my_gps_id();
      }
    }
    
    if (frame.state == FS_FILLING) {
      if (frame.data[FRAME_TYPE_INDEX] == FT_ISM) {
        rm1_frame_fill();
      } else if (frame.data[FRAME_TYPE_INDEX] == FT_UBX) {
        LED_YELLOW_ON();
        ubx_frame_fill();
        LED_YELLOW_OFF();
      } else {
        frame_init(get_my_gps_id());
      }
    }
    
    if (frame.state == FS_FILLED) {
      
      if (frame.action.flag.interpret) {
        frame.action.flag.interpret = false;
        // Received frame should be encapsulated 0xXX 0xD3 PREFIX0..PREFIX7 size cmd sequence arg
        //                      RM1_DATA_INDEX + 0    1    2        9       10   11  12       13                 
        // So the 0xXX should be >= 12        
        if ((frame.data[RM1_DATA_INDEX] >= 12) && (frame.data[RM1_DATA_INDEX + 1] == IND_RECEIVED_DATA)) {
          lastRssi = frame.data[RM1_DATA_INDEX + 8]; // PREFIX6 in [0..7] is RSSI
          ism_frame_interpret(&frame.data[RM1_DATA_INDEX + 10]);        
        } else if ((frame.data[RM1_DATA_INDEX] == 1) && (frame.data[RM1_DATA_INDEX + 1] == CMD_SEND_DATA)) {
          // We received an ack from radio so the frame is being/has been sent
          __no_operation();
        } else if ((frame.data[RM1_DATA_INDEX] > 1) && (frame.data[RM1_DATA_INDEX + 1] == IND_ERROR)) {
          switch (frame.data[RM1_DATA_INDEX + 2]) {
          case RM1_ERR_NOT_SYNCHRONIZED:
            __no_operation();
            break;
          case RM1_ERR_NO_FREE_BUFFER:
            TRAP(0x00);
            break;
          case RM1_ERR_DUTY_CYCLE_REACHED:
            TRAP(0x01);
            break;    
          case RM1_ERR_INVALID_SIZE:
            TRAP(0x02);
            break;
          case RM1_ERR_INVALID_INDEX:
            TRAP(0x03);
            break;
          case RM1_ERR_INVALID_ARGUMENT:
            TRAP(0x04);
            break;
          case RM1_ERR_TIMEOUT:
            TRAP(0x05);
            break;
          case RM1_ERR_CONTEXT:
            TRAP(0x06);
            break;
          case RM1_ERR_INVALID_COMMAND:
            TRAP(0x07);
            break;
          case RM1_ERR_PROTOCOL_NOT_READY:
            TRAP(0x08);
            break;
          case RM1_ERR_NOT_TX_CHANNEL:
            TRAP(0x09);
            break;
          case RM1_ERR_FRAME_TOO_BIG:
            TRAP(0x0A);
            break;
          case RM1_ERR_INVALID_DESTINATION:
            TRAP(0x0B);
            break;
          case RM1_ERR_NO_RX_SYNC_SOURCE:
            TRAP(0x0C);
            break;
          case RM1_ERR_DATA_UNAVAILABLE:
            TRAP(0x0D);
            break;
          default :
            TRAP(0x0E);
          }
        }
      }
      
      if (frame.action.flag.decode) {
        frame.action.flag.decode = false;
        if (frame.data[UBX_DATA_INDEX + 2] == 0x01 && frame.data[UBX_DATA_INDEX + 3] == 0x02) {
          if (ubx_extract_frame(lastCoordinate, &frame.data[UBX_DATA_INDEX], sizeof(lastCoordinate)) != sizeof(lastCoordinate)) {
            lastCoordinate[0] = 0;
          }
        }
      }
      
      if (frame.action.flag.sendToIsm) {
        frame.action.flag.sendToIsm = false;
        ubx_store_for_sending(frame.data, frame.size);
      }
      
      if (frame.action.byte == 0) {
        rm1_frame_init();
        frame_init(get_my_gps_id());
      }
    }
    
    while ((newState != state) && (frame.state == FS_FREE)) {
      switch (newState) {
      case GM_GPS_STATE_ACTIVE:
        state = newState;
        if (session.durationMinute) {
          timer_start_t2(session.durationMinute, end_of_session_callback, false);
        }
        break;

      case GM_GPS_STATE_INACTIVE:
        state = newState;
        ubx_power_down();
        break;        
        
      case GM_GPS_STATE_CONFIGURE:
        if (state != GM_GPS_STATE_ACTIVE) {
          ubx_frame_init();
          frame_init(get_my_gps_id());
          ubx_power_up();
        }
        ASSERT(ubx_start_session(session.number, session.constellations), 0x8A);
        state = newState;
        newState = GM_GPS_STATE_ACTIVE;
        break;

      case GM_GPS_STATE_SLEEP:
        timer_stop_interval_wdt();
        system_low_power();
        
        LED_GREEN_OFF();
        LED_YELLOW_OFF();
        LED_RED_OFF();        
                
        state = newState;

        clock_set_dco_1_mhz();
        
        while(newState == GM_GPS_STATE_SLEEP) {
          timer_start_t2(sleepTimeMinute, NULL, true);
          while (!timer_has_t2_timeout_occured()) {
            
            __low_power_mode_0();
            __no_operation();
          }

          switch(sleepReason) {
          case SLEEP_ON_LOW_BATTERY:
            if (adc12_measure_value_100mv() > BATTERY_LEVEL_THRESHOLD_HIGH_100mV) {
              state = GM_GPS_STATE_INACTIVE;
              newState = GM_GPS_STATE_INACTIVE;
              clock_set_dco_8_mhz();
              rm1_power_up();
              rm1_configure(get_rf_channel_switch(), get_my_gps_id());
            }
            break;
            
          case SLEEP_ON_NO_SYNC:
            clock_set_dco_8_mhz();
            rm1_power_up();
            rm1_configure(get_rf_channel_switch(), get_my_gps_id());
            
            // Synchronisation is each 1,728s -> Give 3.5 seconds to RM1 to get synchronized or go back to sleep
            rm1_reset_sync_count();
            WAIT_MS(3500);
            
            if (rm1_reset_sync_count() > 0) {
              state = GM_GPS_STATE_INACTIVE;
              newState = GM_GPS_STATE_INACTIVE;
            } else {
              rm1_power_down();
              clock_set_dco_1_mhz();
            }                
            break;
          }
        }
  
        timer_start_interval_wdt(1, supervisor_callback);      
        break;
      }      
    }
  }
}
