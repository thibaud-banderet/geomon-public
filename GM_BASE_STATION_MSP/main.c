/***********************************************************************************
Author      :     Folladore Laurent
Date        :     09.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     main.c

uC          :     MSP430x24x1
C compiler  :     IAR Embedded Workbench

Object      :     GM_BASE_STATION Main application

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/


#include "adc12.h"
#include "bbb.h"
#include "bbb_commands.h"
#include "bbb_uart.h"
#include "ext_flash.h"
#include "frame.h"
#include "gps_time.h"
#include "io.h"
#include "ism_commands.h"
#include "project.h"
#include "rm1.h"
#include "rm1_uart.h"
#include "rv_3049_c2.h"
#include "switches.h"
#include "tests.h"
#include "timer.h"
#include "util.h"

#include <io430.h>
#include <stdbool.h>


#define ISM_REQ_SIZE_INDEX     0
#define ISM_REQ_CMD_INDEX      1
#define ISM_REQ_SEQUENCE_INDEX 2
#define ISM_REQ_ARG_INDEX      3

#define BBB_SIZE_INDEX         0
#define BBB_CMD_INDEX          1
#define BBB_ARG_INDEX          2

#define GPS_PART_SIZE_INDEX    0
#define GPS_PART_CMD_INDEX     1
#define GPS_PART_ARG_INDEX     2

#define GPS_PART_FRAG_INDEX    7
#define GPS_PART_DATA0_INDEX   8

#define CMD_SEND_DATA            0xD2
#define IND_RECEIVED_DATA        0xD3


typedef enum {
  TEST_NOP = 0,
  TEST_FLASH_BANDWIDTH = 1,
  TEST_FLASH_VALIDITY = 2,
  TEST_PROG_RM1 = 5,
  TEST_RTC = 9,
} test_mode_t;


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
  CSTATE_WAITING_FOR_RTC,
  CSTATE_RECEIVED_RTC,
  CSTATE_WAITING_FOR_BBB_AWAKE,
  CSTATE_RECEIVED_BBB_AWAKE,
  CSTATE_WAITING_FOR_BBB_PARAMETERS_END,
  CSTATE_RECEIVED_BBB_PARAMETERS_END,
  CSTATE_WAITING_FOR_BBB_TREATMENT_END,
  CSTATE_RECEIVED_BBB_TREATMENT_END,
  CSTATE_BBB_TREATMENT_END_TIMEOUT,
  CSTATE_BBB_AWAKE_TIMEOUT,
} cstate_t;


typedef struct {
  uint16_t number;
  uint8_t durationMinute;
  uint8_t constellations;
} session_t;


typedef struct {
  uint8_t bbbTreatmentMaxInMinutes;
  uint16_t wakeupPeriodInMinutes;
  uint8_t ismMulticastTxCount;
} param_t;


typedef enum {
  RTC_SIGNAL_NOTHING,
  RTC_SIGNAL_BBB_WAKEUP,
  RTC_SIGNAL_START_SESSION,
  RTC_SIGNAL_END_SESSION,
} rtc_signal_t;


typedef enum {
  BBB_SIGNAL_NOTHING,
  BBB_SIGNAL_TIMEOUT,
  BBB_TREATMENT_END_TIMEOUT,
} bbb_signal_t;


// myName is stored in INFOD (address 0x1000)
static const char myName[12] @ 0x1000 = BASE_STATION_NAME; // "GM_BASE_XXXX", 12bytes (without tailing 0x00)

static bool resetGpsUpdated = false;
static uint8_t resetGpsId = 0;

static uint8_t configNumber = 0;
static bool sleepAllowed = false;

static rtc_signal_t rtcSignal = RTC_SIGNAL_NOTHING;
static volatile rtc_signal_t rtcAsyncSignal = RTC_SIGNAL_NOTHING;

static volatile bbb_signal_t bbbAsyncSignal = BBB_SIGNAL_NOTHING;

static param_t parameters;

static session_t session;
static cstate_t newState = CSTATE_WAITING_FOR_RTC;
static cstate_t state = CSTATE_WAITING_FOR_RTC;

static uint8_t batteryLevel100mV = 0;

static volatile bool batteryTestOk = true;


#define BUFFER_SIZE 128
static uint8_t buffer[BUFFER_SIZE];      // Used to send flash data to BBB
static uint8_t ismSequenceNumber = 0;

static uint8_t ismStartSession[] =       {0x07, START_SESSION, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // SIZE CMD SEQUENCE CONFIG_NUMBER SESSION_MSB SESSION_LSB PROFILE(DEPRECATED) DURATION_MINUTE (CONSTELLATIONS only when not default)
static uint8_t ismResetGps[] =           {0x03, SOFT_RESET, 0x00, 0x00}; // SIZE CMD SEQUENCE GPS_ID

#define GPS_TIME_VALIDITY_S 3600
static volatile uint32_t gpsTime = 0;
static uint16_t gpsTimeValidity = 0;

static uint16_t syncSleepMinute = 0;

int isNewBoard = 1;


static void watchdog_stop(void) {
  WDTCTL = WDTPW + WDTHOLD;
}


void watchdog_clear(void) {
#ifdef ACTIVATE_WATCHDOG
  WDTCTL = WDTPW + WDTSSEL + WDTCNTCL;
#else
  watchdog_stop();
#endif
}


// Watchdog period = 32768/(ACLK/8) = 32768/(12000/8) = 21.8s
static void watchdog_start(void) {
  BCSCTL1_bit.DIVA0 = 1;
  BCSCTL1_bit.DIVA1 = 1; // ACLK divider = 8
  BCSCTL1_bit.XTS = 0;   // LFXTCLK 0:Low Freq.

  BCSCTL3_bit.LFXT1S0 = 0;
  BCSCTL3_bit.LFXT1S1 = 1;  // Use VLO (~12kHz) to clock ACLK 
    
  watchdog_clear();  // Sets ACLK to clock watchdog
}


static bool test_battery_level_threshold(bool previousTest) {
  batteryLevel100mV = adc12_measure_value_100mv();
  
  if (previousTest) {
    return (batteryLevel100mV >= BATTERY_LEVEL_THRESHOLD_LOW_100mV);
  } else {
    return (batteryLevel100mV >= BATTERY_LEVEL_THRESHOLD_HIGH_100mV);
  }
}


static void ism_send_command(uint8_t* cmd) {
  // ismSequenceNumber loops back to 0 after 255 as it is a uint8_t
  cmd[ISM_REQ_SEQUENCE_INDEX] = ismSequenceNumber++;
  // Send the command multiple times to be sure rovers catch it at least once
  // Redundancy avoidance code is in GM_ROVER (lastSequence)
  for (uint8_t i = 0; i < parameters.ismMulticastTxCount; i++) {
    while(rm1_is_tx_pending());
    rm1_send_data(cmd, cmd[ISM_REQ_SIZE_INDEX] + 1);
  }
}


static void bbb_frame_interpret(uint8_t* cmd) {
  ASSERT(frame.state == FS_FILLED, 0x85);
  ASSERT(frame.data[FRAME_TYPE_INDEX] == FT_BBB, 0x86);  
     
  switch(cmd[BBB_CMD_INDEX]) {
  case IND_EVENT_AWAKE:
    newState = CSTATE_RECEIVED_BBB_AWAKE;
    break;
    
  case IND_PARAMETERS_END:
    newState = CSTATE_RECEIVED_BBB_PARAMETERS_END;
    break;
    
  case IND_TREATMENT_END:
    newState = CSTATE_RECEIVED_BBB_TREATMENT_END;
    if (cmd[BBB_CMD_INDEX + 1] || cmd[BBB_CMD_INDEX + 2]) {
      syncSleepMinute = (cmd[BBB_CMD_INDEX + 1] << 8) + cmd[BBB_CMD_INDEX + 2];
    }
    break;    
    
  case IND_PARAMETER:
    switch(cmd[BBB_ARG_INDEX]) {  
    case PARAM_WAKEUP_PERIOD_IN_MINUTES:
      if (cmd[BBB_SIZE_INDEX] == 4) {
        parameters.wakeupPeriodInMinutes = (cmd[BBB_ARG_INDEX + 1] << 8) + cmd[BBB_ARG_INDEX + 2];
        // Disallow > 10 days period
        if (parameters.wakeupPeriodInMinutes > 10*24*60) {
          parameters.wakeupPeriodInMinutes = 12;
        }
      }         
      break;  

    case PARAM_SESSION_DURATION_IN_MINUTES: 
      if (cmd[BBB_SIZE_INDEX] == 3) {
        session.durationMinute = cmd[BBB_ARG_INDEX + 1];
      }             
      break;

    case PARAM_CONSTELLATIONS: 
      if (cmd[BBB_SIZE_INDEX] == 3) {
        session.constellations = cmd[BBB_ARG_INDEX + 1];
      }             
      break;

    case PARAM_MULTICAST_TX_COUNT:
      if (cmd[BBB_SIZE_INDEX] == 3) {
        parameters.ismMulticastTxCount = cmd[BBB_ARG_INDEX + 1];
      }
      break;

    case PARAM_BBB_TREAT_MAX_IN_MINUTES:
      if (cmd[BBB_SIZE_INDEX] == 3) {
        parameters.bbbTreatmentMaxInMinutes = cmd[BBB_ARG_INDEX + 1];
      }           
      break;  

    case PARAM_RESET_GPS:
      if (cmd[BBB_SIZE_INDEX] == 3) {
        resetGpsId = cmd[BBB_ARG_INDEX + 1]; // 0..15 for unicast reset or 255 to reset all
        resetGpsUpdated = true;
      }     
      break; 

    case PARAM_RESET_BASE:
      if (cmd[BBB_SIZE_INDEX] == 3) {
        if (cmd[BBB_ARG_INDEX + 1] == 1) {
          RESET();
        }
      }      
      break;  

    case PARAM_CONFIG_NUMBER:
      if (cmd[BBB_SIZE_INDEX] == 3) {
        configNumber = cmd[BBB_ARG_INDEX + 1];
      }
      break;
    default:
      // Ignore all deprecated parameters from older versions
      break;
    }    
    break;
  }
}


static void transfer_all_flash_to_bbb(void) {
  uint8_t answer[3] = {0};
  uint8_t readCount = 0;
  do {
    readCount = ext_flash_read(buffer, 1);
    if (readCount) {
      if (buffer[0] <= sizeof(buffer) - 1) {
        readCount = ext_flash_read(&buffer[1], buffer[0]);
        if (readCount == buffer[0]) {
          // If answer timed out or got an error, just ignore and continue, worst case frame is dropped
          bbb_send_command(buffer, answer, 3);
        }
      } else {
        // Data in Flash is corrupted, skip end of flash
        break;
      }
    }
    watchdog_clear();
  } while (readCount);
}


static void update_gps_time(uint8_t* gpsPart) {
  uint32_t gpsNewTime = 0;
  
  if (gpsTimeValidity) {
    return;
  }
  
  // Part is expected as
  // [SIZE = 8 + N - 1] [IND_GPS_PART_FRAME = 0x30] [GPS_ID] [SESSION_MSB] [SESSION_LSB] [FRAME_MSB] [FRAME_LSB] [FRAGMENT] [GPS_DATA_0]..[GPS_DATA_N - 1]          
  // Ensure correct minimum size and fragment number
  if ((gpsPart[GPS_PART_SIZE_INDEX] < 8) || 
      (gpsPart[GPS_PART_FRAG_INDEX] != 0)) {
    return;
  }

  gpsNewTime = gps_time_get(&gpsPart[GPS_PART_DATA0_INDEX]);

  if (gpsNewTime != 0) {
    // Protect gpsTime and gpsTimeValidity from timer irq modification
    __istate_t s = __get_interrupt_state();
    __disable_interrupt();
    gpsTimeValidity = GPS_TIME_VALIDITY_S;
    gpsTime = gpsNewTime;
    __set_interrupt_state(s);
  } else {
    // Date was invalid
    __no_operation();
  }
}


static void gps_part_store(uint8_t* gpsPart) {
  // Part is expected as
  // [SIZE = 8 + N - 1] [COMMAND_ID] [GPS_ID] [SESSION_MSB] [SESSION_LSB] [FRAME_MSB] [FRAME_LSB] [FRAGMENT] [GPS_DATA_0]..[GPS_DATA_N - 1]          
  // Ensure correct minimum size and command ID
  if ((gpsPart[GPS_PART_SIZE_INDEX] >= 8) && 
      ((gpsPart[GPS_PART_CMD_INDEX] == IND_NVS_PART_FRAME) || 
       (gpsPart[GPS_PART_CMD_INDEX] == IND_UBX_PART_FRAME) || 
       (gpsPart[GPS_PART_CMD_INDEX] == GET_INFORMATION))) { 

    ASSERT(ext_flash_write(gpsPart, gpsPart[GPS_PART_SIZE_INDEX] + 1) == gpsPart[GPS_PART_SIZE_INDEX] + 1, 0x87);
  }
}


static void load_default_values(void) {
  // Start state is same state as when
  // BASE turns on BBB before session
  rtcSignal = RTC_SIGNAL_NOTHING;
  state = CSTATE_WAITING_FOR_RTC;
  newState = CSTATE_WAITING_FOR_RTC;
  rtcAsyncSignal = RTC_SIGNAL_BBB_WAKEUP;

  // Default values from the .ini config file
  // Please update them if they are modified
  parameters.ismMulticastTxCount = 3;
  parameters.wakeupPeriodInMinutes = 12;
  parameters.bbbTreatmentMaxInMinutes = 20;

  configNumber = 0;
  sleepAllowed = false;
  
  session.durationMinute = 1;
  session.constellations = 13;

  session.number = -1; // We increment it before each session so it will start at 0
  
  cmdSetSessionNumber[2] = session.number >> 8;
  cmdSetSessionNumber[3] = session.number;
  
  cmdSetStationName[0] = 1;
 
  if (myName[0] != 0xFF) {
    cmdSetStationName[0] = 1 + sizeof(myName);
    for (uint8_t i = 0; i < sizeof(myName); i++) {
      cmdSetStationName[2 + i] = myName[i];
    }
  }
  
  resetGpsUpdated = false;
  resetGpsId = 0;
  
  batteryLevel100mV = adc12_measure_value_100mv();
}


static void rtc_bbb_wakeup(void) {
  rtcAsyncSignal = RTC_SIGNAL_BBB_WAKEUP;
}


static void rtc_end_session(void) {
  rtcAsyncSignal = RTC_SIGNAL_END_SESSION;  
}


static void rtc_start_session(void) {
  rtcAsyncSignal = RTC_SIGNAL_START_SESSION;  
}


static void bbb_treatment_timeout(void) {
  bbbAsyncSignal = BBB_TREATMENT_END_TIMEOUT;
}


static void bbb_awake_timeout(void) {
  bbbAsyncSignal = BBB_SIGNAL_TIMEOUT;
}


static void bbb_wakeup_timeout_stop(void) {
  timer_stop_timeout_t2();
  bbbAsyncSignal = BBB_SIGNAL_NOTHING;
}


static void bbb_wakeup_timeout_start(void) {
  timer_start_timeout_t2(BBB_AWAKE_TIMEOUT_S, bbb_awake_timeout);
}


static void bbb_send_set_session_number(void) {
  uint8_t answer[3] = {0};  
  
  cmdSetSessionNumber[2] = session.number >> 8;
  cmdSetSessionNumber[3] = session.number;
  
  if (!bbb_send_command(cmdSetSessionNumber, answer, 3)) {
    if (answer[1] == 0x00) {
      if (BBB_SEND_TRAP_ON_TIMEOUT_CONDITION()) {
        TRAP(0x01, 0, 0);
      }
    } else {
      if (BBB_SEND_TRAP_ON_ERROR_CONDITION()) {
        TRAP(0x02, answer[0], answer[1]);
      }
    }
  }
}


static void bbb_send_set_time(void) {
  uint8_t answer[3] = {0};  
  
  cmdSetTime[2] = gpsTime >> 24;
  cmdSetTime[3] = gpsTime >> 16; 
  cmdSetTime[4] = gpsTime >> 8;  
  cmdSetTime[5] = gpsTime;

  if (!bbb_send_command(cmdSetTime, answer, 3)) {
    if (answer[1] == 0x00) {
      if (BBB_SEND_TRAP_ON_TIMEOUT_CONDITION()) {
        TRAP(0x03, 0, 0);
      }
    } else {
      if (BBB_SEND_TRAP_ON_ERROR_CONDITION()) {
        TRAP(0x04, answer[0], answer[1]);
      }
    }
  }  
}


static void bbb_send_set_info(void) {
  uint8_t answer[3] = {0};

  cmdSetInfo[3] = FIRMWARE_VERSION_NUMBER;
  cmdSetInfo[4] = batteryLevel100mV;
  
  if (!bbb_send_command(cmdSetInfo, answer, 3)) {
    if (answer[1] == 0x00) {
      if (BBB_SEND_TRAP_ON_TIMEOUT_CONDITION()) {
        TRAP(0x05, 0, 0);
      }
    } else {
      if (BBB_SEND_TRAP_ON_ERROR_CONDITION()) {
        TRAP(0x06, answer[0], answer[1]);
      }
    }
  }      
}


static void bbb_send_set_station_name(void) {
  uint8_t answer[3] = {0};
      
  if (!bbb_send_command(cmdSetStationName, answer, 3)) {
    if (answer[1] == 0x00) {
      if (BBB_SEND_TRAP_ON_TIMEOUT_CONDITION()) {
        TRAP(0x07, 0, 0);
      }
    } else {
      if (BBB_SEND_TRAP_ON_ERROR_CONDITION()) {
        TRAP(0x08, answer[0], answer[1]);
      }
    }
  }    
}


static void bbb_send_prepare_new_session(void) {
  uint8_t answer[3] = {0};
      
  if (!bbb_send_command(cmdPrepareNewSession, answer, 3)) {
    if (answer[1] == 0x00) {
      if (BBB_SEND_TRAP_ON_TIMEOUT_CONDITION()) {
        TRAP(0x09, 0, 0);
      }
    } else {
      if (BBB_SEND_TRAP_ON_ERROR_CONDITION()) {
        TRAP(0x0A, answer[0], answer[1]);
      }
    }
  }  
}


static void bbb_send_get_ftp_parameters(void) {
  uint8_t answer[3] = {0};
      
  if (!bbb_send_command(cmdGetFtpParameters, answer, 3)) {
    if (answer[1] == 0x00) {
      if (BBB_SEND_TRAP_ON_TIMEOUT_CONDITION()) {
        TRAP(0x0B, 0, 0);
      }
    } else {
      if (BBB_SEND_TRAP_ON_ERROR_CONDITION()) {
        TRAP(0x0C, answer[0], answer[1]);
      }
    }
  }    
}


static bool bbb_send_flash_data(void) {
  uint8_t answer[3] = {0};

  transfer_all_flash_to_bbb();
  
  if (!bbb_send_command(cmdStartTreatment, answer, 3)) {
    if (answer[1] == 0x00) {
      if (BBB_SEND_TRAP_ON_TIMEOUT_CONDITION()) {
        TRAP(0x0D, 0, 0);
      }
    } else {
      if (BBB_SEND_TRAP_ON_ERROR_CONDITION()) {
        TRAP(0x0E, answer[0], answer[1]);
      }
    }
  }  
  return true;
}


static void ism_send_reset_gps(uint8_t gpsId) {
  ismResetGps[ISM_REQ_ARG_INDEX + 0] = gpsId;
  ism_send_command(ismResetGps);
}


static void ism_send_start_session(void) {
  ismStartSession[ISM_REQ_SIZE_INDEX] = 7;
  ismStartSession[ISM_REQ_ARG_INDEX + 0] = configNumber;  
  ismStartSession[ISM_REQ_ARG_INDEX + 1] = session.number >> 8;
  ismStartSession[ISM_REQ_ARG_INDEX + 2] = session.number;
  // This byte represents the rover GPS profile, it is deprecated
  // This is kept for backwards compatibility with rovers, it needs to be 0
  ismStartSession[ISM_REQ_ARG_INDEX + 3] = 0;
  ismStartSession[ISM_REQ_ARG_INDEX + 4] = session.durationMinute;
  
  // Only send this extra byte when it is not the default value to be compatible with old rovers in the default case
  if (session.constellations != 13) {
    ismStartSession[ISM_REQ_ARG_INDEX + 5] = session.constellations;
    ismStartSession[ISM_REQ_SIZE_INDEX] = 8;
  }
  ism_send_command(ismStartSession);
}


static void norm_state_machine(void) {
  while ((newState != state) && (frame.state == FS_FREE)) {
    switch (newState) {    
    case CSTATE_RECEIVED_RTC:
      state = newState;
      
      if (rtcSignal == RTC_SIGNAL_BBB_WAKEUP) {
        batteryTestOk = test_battery_level_threshold(batteryTestOk);
        rtc_set_soft_timer1(BBB_WAKING_TIME_MINUTES, rtc_start_session);
        // Preemptively erase flash as the command takes ~90s to complete
        ext_flash_erase();
        if (batteryTestOk) {
          bbb_power_up();
          bbb_wakeup_timeout_start();
          newState = CSTATE_WAITING_FOR_BBB_AWAKE;
          sleepAllowed = false;
          rm1_power_up();
          rm1_configure(switch_rf_channel_get(), ISM_BASE_STATION_ADDRESS);
          rm1_disable_rx();
        } else {
          newState = CSTATE_WAITING_FOR_RTC;
          sleepAllowed = true;
          rm1_power_down();
        }
      } else if (rtcSignal == RTC_SIGNAL_START_SESSION) {
        session.number++;
                        
        if (batteryTestOk) {
          if (session.durationMinute) {
            rtc_set_soft_timer1(session.durationMinute, rtc_end_session);
          
          rm1_enable_rx();
          if (resetGpsUpdated) {
            resetGpsUpdated = false;
            ism_send_reset_gps(resetGpsId);            
          }
          ism_send_start_session();
          newState = CSTATE_WAITING_FOR_RTC;
          // If session duration is 0, do not start a session and just skip to treatment
          } else {
            newState = CSTATE_WAITING_FOR_RTC;
            rtc_end_session();
          }
          
        } else {
          if (parameters.wakeupPeriodInMinutes <= session.durationMinute + BBB_WAKING_TIME_MINUTES) {
            parameters.wakeupPeriodInMinutes = session.durationMinute + BBB_WAKING_TIME_MINUTES + parameters.bbbTreatmentMaxInMinutes;
          }
          rtc_set_soft_timer1(parameters.wakeupPeriodInMinutes - BBB_WAKING_TIME_MINUTES, rtc_bbb_wakeup);
          
          newState = CSTATE_WAITING_FOR_RTC;
          sleepAllowed = true;
        }
        
        // BBB should have shut down on its own, this mostly clears pins to ensure no energy consumption
        bbb_power_down();
        
      } else if (rtcSignal == RTC_SIGNAL_END_SESSION) {
        if (parameters.wakeupPeriodInMinutes <= session.durationMinute + BBB_WAKING_TIME_MINUTES) {
          parameters.wakeupPeriodInMinutes = session.durationMinute + BBB_WAKING_TIME_MINUTES + parameters.bbbTreatmentMaxInMinutes;
        }
        
        rtc_set_soft_timer1(parameters.wakeupPeriodInMinutes - session.durationMinute - BBB_WAKING_TIME_MINUTES, rtc_bbb_wakeup);
        rtc_set_soft_timer2(parameters.bbbTreatmentMaxInMinutes, bbb_treatment_timeout);
        bbb_power_up();
        bbb_wakeup_timeout_start();
        
        newState = CSTATE_WAITING_FOR_BBB_AWAKE;
        
      } else {
        TRAP(0x0F, 0, 0);
      }
      break;
      
    case CSTATE_WAITING_FOR_RTC:
      state = newState;
      break;
          
    case CSTATE_WAITING_FOR_BBB_AWAKE:
      state = newState;
      break;
      
    case CSTATE_RECEIVED_BBB_AWAKE:                                                                
      state = newState;
      
      bbb_wakeup_timeout_stop();

      if (rtcSignal == RTC_SIGNAL_BBB_WAKEUP) {
        bbb_send_set_time();
        bbb_send_set_station_name();  
        bbb_send_get_ftp_parameters();
        newState = CSTATE_WAITING_FOR_BBB_PARAMETERS_END;
      } else if (rtcSignal == RTC_SIGNAL_END_SESSION) {
        rm1_disable_rx();
        bbb_send_set_time();
        bbb_send_set_session_number();
        bbb_send_prepare_new_session();
        bbb_send_set_station_name();
        bbb_send_set_info();
        bbb_send_flash_data();
        newState = CSTATE_WAITING_FOR_BBB_TREATMENT_END;
      } else {
        TRAP(0x10, 0, 0);
      }      
      break;
      
    case CSTATE_WAITING_FOR_BBB_PARAMETERS_END:
      state = newState;
      break;
      
    case CSTATE_RECEIVED_BBB_PARAMETERS_END:
      state = newState;  
     
      // If we received a new RTC signal before PARAMETERS_END,
      // TRAP because timings are messed up
      ASSERT(rtcSignal == RTC_SIGNAL_BBB_WAKEUP, 0x88);
      bbb_power_down();  
    
      newState = CSTATE_WAITING_FOR_RTC;
      break;
     
    case CSTATE_WAITING_FOR_BBB_TREATMENT_END:
      state = newState;
      break;
      
    case CSTATE_BBB_TREATMENT_END_TIMEOUT: 
      state = newState;

      bbb_power_down();
      newState = CSTATE_WAITING_FOR_RTC;
      break;            
      
    case CSTATE_RECEIVED_BBB_TREATMENT_END:
      state = newState;
      
      ASSERT(rtcSignal == RTC_SIGNAL_END_SESSION, 0x89);
      rtc_clr_soft_timer2(); // bbb_treatment_timeout
      if (syncSleepMinute > 0) {
        rtc_set_soft_timer1(syncSleepMinute, rtc_bbb_wakeup);
        syncSleepMinute = 0;
      }

      bbb_power_down();
      newState = CSTATE_WAITING_FOR_RTC;
      sleepAllowed = true;
      rm1_power_down();
      break;      
      
    case CSTATE_BBB_AWAKE_TIMEOUT:
      state = newState;
     
      bbb_power_down_fast();
      bbb_power_up();
      bbb_wakeup_timeout_start();
      newState = CSTATE_WAITING_FOR_BBB_AWAKE;      
      break;
    }    
  }
}


// This is not called anywhere but it is still used, do not remove
int __low_level_init(void) {
  watchdog_stop();
  return 1; // Allow variables init
}


static bool ism_treat_allowed(void) {
  return (state != CSTATE_WAITING_FOR_BBB_AWAKE) && 
         (state != CSTATE_RECEIVED_BBB_AWAKE);
}


// Called each second via timer2 callback
static void second_callback(void) {
  if (gpsTime) {
    gpsTime++;
  }
  
  if (gpsTimeValidity) {
    gpsTimeValidity--;
  }
}


// New boards have LEDs on when their signal is 0
// Old boards have LEDs on when their signal is 1
static void detect_board_version(void) {
  // Check what input becomes if we put output to 1 and then change back to input mode
  // The LED will automatically turn off, so if it is 0 it is an old board
  // Pull-up/down resistor needs to be off because the pull is precisely what we want to see
  P6REN &= ~LED_GREEN_MASK;
  P6DIR |= LED_GREEN_MASK;
  P6OUT |= LED_GREEN_MASK;
  __delay_cycles(100);
  P6DIR &= ~LED_GREEN_MASK;
  __delay_cycles(5000);
  if (P6IN & LED_GREEN_MASK) {
    isNewBoard = 1;
  } else {
    isNewBoard = 0;
  }
}


/////////////////////////////
//     GM_BASE_STATION     //
/////////////////////////////
int main(void) {
    
  __delay_cycles(1000000); // Wait for voltage stabilization

  detect_board_version();

  if (isNewBoard) {
    SVSCTL = 0x98; // Change the Brown out detector value to 2.9V
  } else {
    SVSCTL = 0x68; // Change the Brown out detector value (MSP will reset if under 2.5V)
  }
  
  
  watchdog_start();
  
  RM1_SUPPLY_OFF();
  BBB_SUPPLY_OFF();
  RTC_MEM_SUPPLY_OFF();
  
  // Ports and pins
  E_SUPPLY1_DIR_OUTPUT();
  E_SUPPLY2_DIR_OUTPUT();
  E_3V3_ON_DIR_OUTPUT(); 

  LED_GREEN_DIR_OUTPUT();
  LED_YELLOW_DIR_OUTPUT();
  LED_RED_DIR_OUTPUT();

  while (!test_battery_level_threshold(1)) {
    LED_GREEN_ON();
    LED_YELLOW_ON();
    LED_RED_ON();
    
    __delay_cycles(20000);
    
    LED_GREEN_OFF();
    LED_YELLOW_OFF();
    LED_RED_OFF();

    __delay_cycles(5000000);
  }
  
  if ((CALBC1_16MHZ == 0xFF) || (CALDCO_16MHZ == 0xFF)) {
    while(1); // If calibration constants erased do not load, trap CPU, there is nothing we can do anymore
  }
  BCSCTL1 = (BCSCTL1 & 0xF0) | (CALBC1_16MHZ & 0x0F); // 1, 8, 12, 16MHz
  DCOCTL = CALDCO_16MHZ;

#ifdef SMCLK_EQUALS_MCLK_DIV_2
  // SMCLK = MCLK/2
  BCSCTL2_bit.DIVS0 = 1;
  BCSCTL2_bit.DIVS1 = 0;
#else
  #warning Adapt code to other division
#endif
  
  // On NVS rovers and older bases, turning on the 3V3 supply incurs a large voltage drop
  // to avoid browning out, we momentarily lower the threshold (in this case we start with a lower threshold)
  RTC_MEM_SUPPLY_ON();
  if (!isNewBoard) {
    WAIT_MS(10);
    SVSCTL = 0x98; // Change the Brown out detector value to 2.9V
  }

  LED_GREEN_ON();
  LED_YELLOW_ON();
  LED_RED_ON();
  
  WAIT_MS(300);
  
  LED_GREEN_OFF();
  LED_YELLOW_OFF();
  LED_RED_OFF();
  
  switches_init();  
  rm1_frame_init();
  bbb_frame_init();
  frame_init();
  adc12_init();

  load_default_values();
  
  __enable_interrupt();
  
  timer_start_t2(second_callback);
  
  rm1_init();
  bbb_power_down();
  rtc_port_init();
  ASSERT(rtc_init() == 0, 0x8A);
  ASSERT(ext_flash_init(), 0x8B);

  if (switch_rf_channel_get() == RF_CHANNEL_SWITCH_TEST_MODE) {
    watchdog_stop();
    switch (switch_mode_get()) {
    case TEST_NOP:
      rm1_power_down();
      bbb_power_up();
      LED_YELLOW_ON();
      while(1) {
        watchdog_clear();
      }
      break;
      
    case TEST_FLASH_BANDWIDTH:
      test_flash_bandwidth();
      break;
      
    case TEST_FLASH_VALIDITY:
      test_flash_validity();
      break;
      
    case TEST_PROG_RM1:
      rm1_program_configure();      
      while(1) {
        __low_power_mode_0(); // Exited upon rx on RM1
      }      
      break;
      
    case TEST_RTC:
      test_rtc();
      break;      
    }    
  }
    
  while(1) {
    if (sleepAllowed && 
        frame.state == FS_FREE && 
        rtcAsyncSignal == RTC_SIGNAL_NOTHING) {
      // No job has currently been requested
      // minimize consumption by going to sleep
      // until an ISR from RTC
      watchdog_stop();
      __low_power_mode_4();
      __no_operation();

      // Some interrupt woke us up
      watchdog_start();
    } else {
      __enable_interrupt();
      watchdog_clear();
    }
    
    while(switch_rf_channel_get() == RF_CHANNEL_SWITCH_TEST_MODE) {
      LED_YELLOW_ON();
      WAIT_MS(500);
      LED_YELLOW_OFF();
      watchdog_clear();
    }
    
    if (frame.state == FS_FREE) {
      // ism_treat_allowed depends on state (with BBB)
      if (ism_treat_allowed() && rm1_uart_get_read_available()) {
        frame.state = FS_FILLING;
        frame.data[FRAME_TYPE_INDEX] = FT_ISM;
        frame.data[FRAME_GPS_ID_INDEX] = ISM_BASE_STATION_ADDRESS;
      }

      if (bbb_uart_get_read_available()) {
        frame.state = FS_FILLING;
        frame.data[FRAME_TYPE_INDEX] = FT_BBB;        
        frame.data[FRAME_GPS_ID_INDEX] = ISM_BASE_STATION_ADDRESS;
      }
    }
    
    if (frame.state == FS_FILLING) {
      if (frame.data[FRAME_TYPE_INDEX] == FT_ISM) {
        rm1_frame_fill();
      } else if (frame.data[FRAME_TYPE_INDEX] == FT_BBB) {
        bbb_frame_fill();
      } else {
        TRAP(0x11, frame.data[FRAME_TYPE_INDEX], frame.data[FRAME_TYPE_INDEX]);
      }
    }
    
    if (frame.state == FS_FILLED) {
      if (frame.action.flag.fromBbbToInterpret) {
        frame.action.flag.fromBbbToInterpret = false;
        bbb_frame_interpret(&frame.data[BBB_DATA_INDEX]);        
        __no_operation();
      }
      
      if (frame.action.flag.fromIsmToStore) {
        frame.action.flag.fromIsmToStore = false;
        if (frame.data[FRAME_TYPE_INDEX] != FT_ISM) {
          TRAP(0x12, frame.data[FRAME_TYPE_INDEX], frame.data[FRAME_TYPE_INDEX]);
        }      
        
        //                                    id : 2    3    4    5   6..N
        // Received frame should be encapsulated : 0xXX 0xD3 size cmd arg
        if ((frame.data[RM1_DATA_INDEX] >= 3) && (frame.data[RM1_DATA_INDEX + 1] == IND_RECEIVED_DATA)) {
          LED_YELLOW_ON();
          update_gps_time(&frame.data[RM1_DATA_INDEX + 2]);
          gps_part_store(&frame.data[RM1_DATA_INDEX + 2]);
          LED_YELLOW_OFF();
        } else if ((frame.data[RM1_DATA_INDEX] == 1) && (frame.data[RM1_DATA_INDEX + 1] == CMD_SEND_DATA)) {
          __no_operation();
        } else if ((frame.data[RM1_DATA_INDEX] > 1) && (frame.data[RM1_DATA_INDEX + 1] == IND_ERROR)) {
          TRAP(0x13, frame.data[RM1_DATA_INDEX + 2], frame.data[RM1_DATA_INDEX + 2]);
        }          
      }
            
      if (frame.action.byte == 0) {
        bbb_frame_init();
        rm1_frame_init();
        frame_init();
      }     
    }
    
    if (rtcAsyncSignal != RTC_SIGNAL_NOTHING) {
      newState = CSTATE_RECEIVED_RTC;
      rtcSignal = rtcAsyncSignal;
      rtcAsyncSignal = RTC_SIGNAL_NOTHING;            
    }
    
    switch (bbbAsyncSignal) {
    case BBB_SIGNAL_NOTHING:
      break;

    case BBB_SIGNAL_TIMEOUT:
      newState = CSTATE_BBB_AWAKE_TIMEOUT;
      bbbAsyncSignal = BBB_SIGNAL_NOTHING;
      break;

    case BBB_TREATMENT_END_TIMEOUT:
      newState = CSTATE_BBB_TREATMENT_END_TIMEOUT;
      bbbAsyncSignal = BBB_SIGNAL_NOTHING;
      break;
    }    
    
    watchdog_clear();
    norm_state_machine();
  }
}