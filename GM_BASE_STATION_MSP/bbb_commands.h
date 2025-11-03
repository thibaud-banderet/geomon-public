/*******************************************************************************
Author      :     Folladore Laurent
Date        :     24.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     bbb_commands.h

Object      :     Definition of commands used between GM_BASE_STATION and BBB

Project     :     GEOMON

Copyright   :     MIS-DC
*******************************************************************************/

#ifndef __BBB_COMMANDS_H__
#define __BBB_COMMANDS_H__


// Command codes used between BBB and MSP
typedef enum {
  BBB_GET_FTP_PARAMETERS           = 0xD4, // From MSP: Ask BBB to download parameters from FTP (requires a station name)
  BBB_SET_STATION_NAME             = 0x20, // From MSP: Ask BBB to set station name
  BBB_SET_SESSION_NUMBER           = 0x22, // From MSP: Ask BBB to set session number
  BBB_SET_TIME                     = 0x24, // From MSP: Ask BBB to set clock time
  BBB_PREPARE_NEW_SESSION          = 0x26, // From MSP: Ask BBB to prepare for a new session
  BBB_SHUTDOWN                     = 0x40, // From MSP: Ask BBB to shutdown
  BBB_START_TREATMENT              = 0x70, // From MSP: Ask BBB to start processing GPS data
  IND_NVS_PART                     = 0x30, // From MSP: NVS Frame (from a Rover NV08C-CSM GPS) to be treated during treatment (number corresponds to IND_NVS_PART_FRAME in ISM commands)
  IND_UBX_PART                     = 0x31, // From MSP: UBX Frame (from a Rover NEO-F9P GPS) to be treated during treatment (number corresponds to IND_UBX_PART_FRAME in ISM commands)
  IND_INFORMATION                  = 0x15, // From MSP: GPS Information Frame (from Base or a Rover) to be stored in RxInfo file (number corresponds to GET_INFORMATION in ISM commands)
  IND_LOG                          = 0xAA, // Used locally on BBB to log information about received data and NVS/UBX frame collection in rxNVS_log
  IND_EVENT_AWAKE                  = 0x41, // From BBB: Indicates BBB is awake
  IND_PARAMETER                    = 0xD5, // From BBB: Indicates the value of a parameter
  IND_PARAMETERS_END               = 0xD7, // From BBB: Indicates there is no more parameter values to send
  IND_TREATMENT_END                = 0xD9, // From BBB: Indicates it has ended its treatment
  IND_ERROR                        = 0x03, // From BBB: Indicates it encountered an error, usually followed by a TRAP
} bbb_commands_t;


typedef enum {
  PARAM_WAKEUP_PERIOD_IN_MINUTES = 1,
  PARAM_SESSION_DURATION_IN_MINUTES = 4,
  PARAM_CONSTELLATIONS = 5,
  PARAM_MULTICAST_TX_COUNT = 7,
  PARAM_CONFIG_NUMBER = 9,
  PARAM_RESET_GPS = 10,
  PARAM_BBB_TREAT_MAX_IN_MINUTES = 12,
  PARAM_RESET_BASE = 13, // New parameter, will not work on older BASE MSP versions
} parameters_t;


#endif // __BBB_COMMANDS_H__
