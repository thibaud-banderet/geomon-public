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

#include <io430.h>
#include <stdint.h>


#define FIRMWARE_VERSION        "GM_GPS:3.3"
#define FIRMWARE_VERSION_NUMBER 0x33


/*
!! ALL VERSIONS STARTING FROM 3.0 ARE FOR THE NEW BOARD, DO NOT MIX THEM !!

#define FIRMWARE_VERSION        "GM_GPS:3.3"
  Use L5 for Galileo SFRBX messages as they have better signal quality
  Cleanup commands sent to the NEO-F9P

#define FIRMWARE_VERSION        "GM_GPS:3.2"
  Add the ability to configure frequencies for each constellation in the .ini file, this is filtered at the ROVER level
  This allows to manually configure how much data is sent through radio, all rovers in one Geomon system use the same values
  START_SESSION can now be either 7 or 8 bytes, eventually once all old rovers have been removed/replaced we can force it to be 8
  NVS rovers V2.2+ work with size 8 too
  Fix more issues with large amounts of data
  Guard against infinite sessions (duration 0)

#define FIRMWARE_VERSION        "GM_GPS:3.1"
  Fix issues occuring when dealing with large amounts of GNSS data

#define FIRMWARE_VERSION        "GM_GPS:3.0"
  Change from using NV08C-CSM GNSS module to NEO-F9P
  This version and the following versions are not compatible with older BASE and BBB versions 
  The first compatible versions are BASE v3.3 and BBB v2.06
  !! THIS VERSION AND ALL FOLLOWING VERSIONS USE THE NEW ROVERS WITH DIFFERENT BOARDS !!
  Versions 3.0 and above are only compatible with the new board
  Versions 2.9 and below are only compatible with the old board

#define FIRMWARE_VERSION        "GM_GPS:2.1"
  A Rover can now wake up for a session without being reset after the base is reset
  Concretely instead of fully sleeping until the next planned session, the Rover now 
  only sleeps when no sync signal is coming from the base, and wakes up every 3min to check
  whether the base is sending signals again or not

#define FIRMWARE_VERSION        "GM_GPS:2.0"
  VERY LARGE UPDATE to move BBB code to Debian 11
  Removed unused code
  Implemented rigorous documentation of functions
  Made comments more concise and clear (hopefully)
  Bugfixes
  The program flow is the same, and behaviour is largely unchanged
  From an outside view (almost) everything is the same
  Fully compatible with previous versions for all modules
  
#define FIRMWARE_VERSION        "GM_GPS:1.9"
  RM1 initialisation failed with its new release so this version corrects it
  MSP UART is configured during RM1 reset time to avoid it to see a RXD at '0' and its internal state corrupted.
  RM1 power is not set, max power by default is kept instead (max value changed from 0x3B to 0x2F)

#define FIRMWARE_VERSION        "GM_GPS:1.8"
  RM1 GPIO1 is configured to SYNC_OUT (no more TX_ACK_OUT) and SYNC_OUT rising edges are counted in an interrupt.
  When no RM1 sync is received during a complete supervision interval (~27s), sleep mode is entered.
  To exit a sleep mode entered due to lack of sync, each minute, sync is listened to during 3.5s (>2x1.728s sync interval).
  It is exited if sync has been received
    
  BATT_TYPE2_LOW values have been revised.  

#define FIRMWARE_VERSION        "GM_GPS:1.7"
  REDACTED frequency on RF_CHANNEL == 0x0C and
  REDACTED frequency on RF_CHANNEL == 0x0D and
    
  uint16_t myUniqueId stored @ 1000 (infoD)


#define FIRMWARE_VERSION        "GM_GPS:1.6"
  ISM Reset Command implemented

#define FIRMWARE_VERSION        "GM_GPS:1.5"
  Detection of ISM Tx lasting over 1 battery supervision check (~5min) to detect a freeze and reset GPS

#define FIRMWARE_VERSION        "GM_GPS:1.4"
  Sleep mode consumption reduced (DCO from 8 downto 1MHz and pin configuration improved)
  

#define FIRMWARE_VERSION        "GM_GPS:1.3"
  TRAPs triggers reset

#define FIRMWARE_VERSION        "GM_GPS:1.2"
  ConfigNumber is received in startSession ISM commands
  If state inactive or new configNumber NVS is configured

#define FIRMWARE_VERSION        "GM_GPS:1.1"
  NVS data for Ionosphere and UTC Time scale are no more disabled
  NVS profile for 10, 20, 30 and 60s EPOCH
  NVS test mode added (RF_CHANNEL=0x0F, MODE=0x07)

#define FIRMWARE_VERSION        "GM_GPS:1.0"
  Voltage supervision is achieved each ~5 minute which can trigger sleep mode
  Session number is correctly updated for current and further NVS frame when a START_SESSION is received by ISM
  Corrected BUG : when start session is applied, NVS frame and frame are resetted when rx nvs buffer flushed

#define FIRMWARE_VERSION        "GM_GPS:0.9"
  NVS frame decoding bug corrected. Frame with 10 10 03 previously detected as end where 03 is data...
  Statistic counters is resetted on profile/session change

#define FIRMWARE_VERSION        "GM_GPS:0.8"
  Differentiate Counter of NVS and INFO Data

#define FIRMWARE_VERSION        "GM_GPS:0.7"
  NVS dropped frame counter is now incremented
  Counter of rxStartSessionCount implemented and sent in IND_INFO frame
  Counter of txFrameCount implemented and sent in IND_INFO frame

#define FIRMWARE_VERSION        "GM_GPS:0.6"
  To avoid NVS_RX_BUFFER_OVERFLOW, and non data storage on SDCard, a threshold has been set.
  When NVS_RX_BUFFER reaches this threshold, even if RM TX is not possible, NVS data is exploited into frames to allow its storage.
  After that, if TX is still not possible, the frame is dropped

  For dev and dbg purpose, statistic data is also sent in rxInfoFrame

#define FIRMWARE_VERSION        "GM_GPS:0.5"
  Battery type detection at startup by measuring VBat
  For Dev, TRAP(0x18) of RM1 Timeout detection has been removed to test if other TRAP trigs after

#define FIRMWARE_VERSION        "GM_GPS:0.4"
  NVS frame desync detection (case of start char miss) corrected
  NVS RX buffer changed 2048 -> 4096
  RM1 RX buffer changed 1024 -> 512

#define FIRMWARE_VERSION        "GM_GPS:0.3"
  Verbose TRAP number for RM1 errors
  TRAP put system in low power mode (GPS, RM1 SD Card)
  NVS frame desync detection (case of start char miss)
  

#define FIRMWARE_VERSION        "GM_GPS:0.2"
  Corrected NVS fragmentation

#define FIRMWARE_VERSION        "GM_GPS:0.1"
  Trap if gps id is not correct before sending

*/


#define RF_CHANNEL_SWITCH_TEST_MODE 0x0F

#define ISM_BASE_STATION_ADDRESS 128

#define BATTERY_SUPERVISION_INTERVAL  2 // ~x*3.5s => 2*3.5s ~= 7s
#define RM1_TX_SUPERVISION_INTERVAL   1 // ~x*3.5s => 1*3.5s ~= 3.5s
#define RM1_SYNC_SUPERVISION_INTERVAL 2 // ~x*3.5s => 2*3.5s ~= 7s

// Each time V_BATTERY_100mV measure is taken
// If (V_BATTERY_100mV >= LOW_BATTERY_THRESHOLD_LOW_100mV) then session is started
// Else low battery sleep mode is entered (all external power supplies are shutdown)

// In low battery sleep mode, each LOW_BATT_SLEEP_TIME_MINUTE a V_BATTERY_100mV measure is taken
// If (V_BATTERY_100mV > LOW_BATTERY_THRESHOLD_HIGH_100mV) then low battery sleep mode is exited
// Else low battery sleep mode is kept
#define LOW_BATTERY_SLEEP_TIME_MINUTE      1
#define NO_SYNC_SLEEP_TIME_MINUTE          3

#define BATTERY_LEVEL_THRESHOLD_LOW_100mV  110 // 11.0V  
#define BATTERY_LEVEL_THRESHOLD_HIGH_100mV 125 // 12.5V

#define MCLK 8000000

//#define SMCLK_EQUALS_MCLK_DIV_1
//#define SMCLK_EQUALS_MCLK_DIV_2 // => SMCLK = 16MHz/2 = 8MHz
//#define SMCLK_EQUALS_MCLK_DIV_4 
#define SMCLK_EQUALS_MCLK_DIV_8 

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


/**
 * Gets the Rover's GPS ID
 * @return the GPS ID
 */
uint8_t get_my_gps_id(void);


/**
 * Puts the system in low power mode
 * Effectively powers down UBX, RM1 and accel
 */
void system_low_power(void);


#endif // __PROJECT_H__





