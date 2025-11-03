/*******************************************************************************
Author      :     Folladore Laurent
Date        :     25.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     project.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     General information

Project     :     GEOMON

Copyright   :     MIS-DC
*******************************************************************************/

#ifndef __PROJECT_H__
#define __PROJECT_H__

#define ACTIVATE_WATCHDOG

#define BBB_SEND_TRAP_ON_TIMEOUT_CONDITION()   (1) // Always Trap on timeout
#define BBB_SEND_TRAP_ON_ERROR_CONDITION()     (1) // Always Trap on error 

#define BASE_STATION_NAME "GM_BASE_0000" // 12 bytes (without tailing 0x00)

#define FIRMWARE_VERSION "GM_BASE_STATION:3.5"
#define FIRMWARE_VERSION_NUMBER 0x35


/*
#define FIRMWARE_VERSION        "GM_BASE_STATION:3.5"
  Adds the SYNC_ON_UNIX_TIMESTAMP and SYNC_SHIFT_IN_MINUTES parameters, which allow to sync a base's sessions on the unix timestamp of the received GNSS time if any
  This allows for easy synchronisation with a "All-in-one" base, as it is the default option on it
  The SYNC_SHIFT_IN_MINUTES parameter allows for picking the time of day at which sessions are done if the period is a multiple of 24h
  Use low_power_mode_4 when sleeping instead of 0, bringing down sleep power consumption to ~0.1mA

#define FIRMWARE_VERSION        "GM_BASE_STATION:3.4"
  Add the ability to configure frequencies for each constellation in the .ini file, this is filtered at the ROVER level
  This allows to manually configure how much data is sent through radio, all rovers in one Geomon system use the same values
  This only works with UBX rovers V3.2+ and NVS rovers V2.2+, DO NOT CHANGE THE VALUES IF THE SYSTEM HAS A ROVER UNDER V2.2 OR IT WILL CRASH
  This only affects UBX rovers
  Disallow periods > 10 days
  Session duration of 0 does not start any session and does not communicate with any rover
  This is useful for keeping a redundant base and activating it if the original stops working

#define FIRMWARE_VERSION        "GM_BASE_STATION:3.3"
  Fixed and tested support for the NEO-F9P GNSS module (UBX Protocol)
  Added compatibility with new and old boards
  Base does not send a sleep command to all rovers anymore at the end of a session
  This removes the LEDs at the end of a session, but rovers still sleep
  Rovers now sleep because there is no sync signal sent, allowing them to re-sync and prepare for a new session every minute

#define FIRMWARE_VERSION        "GM_BASE_STATION:3.2"
  Added support for the MX25L25645G flash memory, allowing for 32MB or storage instead of 4MB

#define FIRMWARE_VERSION        "GM_BASE_STATION:3.1"
  Added support for the NEO-F9P GNSS module (UBX Protocol)

#define FIRMWARE_VERSION        "GM_BASE_STATION:3.0"
  VERY LARGE UPDATE to move BBB code to Debian 11
  Removed unused code
  Implemented rigorous documentation of functions
  Made comments more concise and clear (hopefully)
  Bugfixes
  The program flow is the same, and behaviour is largely unchanged
  From an outside view (almost) everything is the same
  Fully compatible with previous versions for all modules

#define FIRMWARE_VERSION        "GM_BASE_STATION:2.0"
  RM1 initialisation failed with its new release so this version corrects it
  MSP UART is configured during RM1 reset time to avoid it to see a RXD at '0' and its internal state corrupted.
  RM1 power is not set, max power by default is kept instead (max value changed from 0x3B to 0x2F)

#define FIRMWARE_VERSION        "GM_BASE_STATION:1.9"
  - A bug has been corrected in Normal mode
      BBB power up status is now correctly set when bbb_power_down
      So that BBB is no more shutdown in start session

#define FIRMWARE_VERSION        "GM_BASE_STATION:1.8"
  - Continuous mode, New parameters are asked to BBB 6 minutes before new session

  - Normal mode, BBB shutdown is done after a given time :
      if no CSTATE_RECEIVED_BBB_TREATMENT_END with a dedicated timeout
      if no CSTATE_RECEIVED_BBB_PARAMETERS_END in next start session

#define FIRMWARE_VERSION        "GM_BASE_STATION:1.7"
  - Continuous mode, RM1 data sent to BBB is not ack by BBB and nothing is awaited
                     Commands sent to BBB have a timeout of 2s
                     New parameters are asked to BBB 4 minutes before new session

#define FIRMWARE_VERSION        "GM_BASE_STATION:1.6"
  - Continuous mode, every command sent to BBB has response timeout of 200ms but in case of timeout, continue normally

#define FIRMWARE_VERSION        "GM_BASE_STATION:1.5"
  - Continuous mode, data sent to BBB has a response timeout of 200ms (against 5s for other commands) in this case if timeout triggers it doesn't trig a trap

#define FIRMWARE_VERSION        "GM_BASE_STATION:1.4"
  - RM1 UART RX buffer 4096 bytes
  - Watchdog 21s
  - Timeout of 100ms for BBB frame completion since 1st byte reception

#define FIRMWARE_VERSION        "GM_BASE_STATION:1.3"
  - REDACTED frequency on RF_CHANNEL == 0x0C and
  - REDACTED frequency on RF_CHANNEL == 0x0D and

#define FIRMWARE_VERSION        "GM_BASE_STATION:1.2"
  - SessionStartTime is implemented
  - Switching from Normal (default) to Continuous timing corrected (First start session after BBB_WAKING_TIME from power up)

#define FIRMWARE_VERSION        "GM_BASE_STATION:1.1"
  - Continuous mode bbb_send_set_time is only achieved before new session (avoid bug when changing from normal mode)

#define FIRMWARE_VERSION        "GM_BASE_STATION:1.0"
  - Non continuous V3 and continuous mode with correct switching
  - Gets time information from BINR raw data frame 0xF5 and communicates it to BBB
  - Monitors Voltage and get in low power mode if needed
  - Information frame is sent to BBB

#define FIRMWARE_VERSION        "GM_BASE_STATION:0.06"
  Non continuous V3
  - ISM command to reset a GPS (0..15 for one or 255 for all)

#define FIRMWARE_VERSION        "GM_BASE_STATION:0.05"
  Non continuous V3
    - GPS station are put in sleep mode
    - Flash to BBB transfer made frame by frame
    - ISM frames sequence number initialized with random (ATT. not good seed..)

#define FIRMWARE_VERSION        "GM_BASE_STATION:0.04"
  Non continuous version
  RV-3049-C2 corrected period, minute was lasting 62s, now 60s!

#define FIRMWARE_VERSION        "GM_BASE_STATION:0.03"
  configNumber received in bbb_frame_interpret and sent in ism_send_start_session

#define FIRMWARE_VERSION        "GM_BASE_STATION:0.02"
  bbb_uart.c, TX_BUFFER_SIZE increased to 2048

*/

#define RF_CHANNEL_SWITCH_TEST_MODE 0x0F

#define ISM_BASE_STATION_ADDRESS 128

// Each time V_BATTERY_100mV measure is taken
// If (V_BATTERY_100mV >= BATTERY_LEVEL_THRESHOLD_LOW_100mV) then session is started
// Else low battery sleep mode is entered (all external power supplies are shutdown)

// In low battery sleep mode, each LOW_BATT_SLEEP_TIME_MINUTE a V_BATTERY_100mV measure is taken
// If (V_BATTERY_100mV > BATTERY_LEVEL_THRESHOLD_HIGH_100mV) then low battery sleep mode is exited
// Else low battery sleep mode is kept
#define BATTERY_LEVEL_THRESHOLD_LOW_100mV  110 // 11.0V  
#define BATTERY_LEVEL_THRESHOLD_HIGH_100mV 125 // 12.5V

#define MCLK 16000000

//#define SMCLK_EQUALS_MCLK_DIV_1
#define SMCLK_EQUALS_MCLK_DIV_2 // => SMCLK = 16MHz/2 = 8MHz
//#define SMCLK_EQUALS_MCLK_DIV_4 
//#define SMCLK_EQUALS_MCLK_DIV_8 

#ifdef SMCLK_EQUALS_MCLK_DIV_1 
#define SMCLK (MCLK)
#endif

#ifdef SMCLK_EQUALS_MCLK_DIV_2 
#define SMCLK ((MCLK)/2)
#endif

#ifdef SMCLK_EQUALS_MCLK_DIV_4 
#define SMCLK ((MCLK)/4)
#endif

#ifdef SMCLK_EQUALS_MCLK_DIV_8 
#define SMCLK ((MCLK)/8)
#endif

#define WAIT_US(x) __delay_cycles((x)*((MCLK)/1000000))
#define WAIT_MS(x) __delay_cycles((x)*((MCLK)/1000))


extern int isNewBoard;


/**
 * Clears watchdog timer
 */
void watchdog_clear(void);


#endif // __PROJECT_H__
