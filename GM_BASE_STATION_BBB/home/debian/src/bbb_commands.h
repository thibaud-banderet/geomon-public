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
  IND_LOG                          = 0xAA, // Used locally on BBB to log information about received data and NVS/UBX frame collection in rx_log
  IND_EVENT_AWAKE                  = 0x41, // From BBB: Indicates BBB is awake
  IND_PARAMETER                    = 0xD5, // From BBB: Indicates the value of a parameter
  IND_PARAMETERS_END               = 0xD7, // From BBB: Indicates there is no more parameter values to send
  IND_TREATMENT_END                = 0xD9, // From BBB: Indicates it has ended its treatment
  IND_ERROR                        = 0x03, // From BBB: Indicates it encountered an error, usually followed by a TRAP
} bbb_commands_t;


// Parameters sent to MSP
typedef enum {
  PARAM_WAKEUP_PERIOD_IN_MINUTES = 1,
  PARAM_SESSION_DURATION_IN_MINUTES = 4,
  PARAM_CONSTELLATIONS = 5, // New parameter, will not work on older BASE MSP versions
  PARAM_MULTICAST_TX_COUNT = 7,
  PARAM_CONFIG_NUMBER = 9,
  PARAM_RESET_GPS = 10,
  PARAM_BBB_TREAT_MAX_IN_MINUTES = 12,
  PARAM_RESET_BASE = 13, // New parameter, will not work on older BASE MSP versions
} parameters_t;


// Error codes sent to MSP
typedef enum {
  ERR_NO_ERROR            = 0x00, // No error
  ERR_INVALID_SIZE        = 0x02, // The CMD expects another frame size
  ERR_INVALID_INDEX       = 0x03, // A CMD's argument used as index to select a parameter is out of range
  ERR_INVALID_ARGUMENT    = 0x04, // A CMD's argument to set a parameter is out of range
  ERR_TIMEOUT             = 0x05, // A timeout occurred (announced data size not received in time)
  ERR_CONTEXT             = 0x06, // The current context doesn't allow the requested CMD execution
  ERR_INVALID_COMMAND     = 0x07, // The CMD is not defined
} error_t;


// Codes used for logging in the rx_log
typedef enum {
  INFO_NEW_FRAME_DETECTED_FRAG0_WRITE_TO_BUFFER   = 0x00,  // The rx fragment is FRAG0, it is written to buffer
  INFO_SAME_FRAME_FOLLOWING_FRAG_WRITE_TO_BUFFER  = 0x01,  // The rx fragment continues frame in buffer

  INFO_GPS_ID_TOO_BIG                             = 0x70,  // The rx fragment GPS ID is too big
  INFO_BAD_FRAME_SESSION                          = 0x71,  // The rx fragment SESSION number is false
  INFO_BUFFER_BAD_GPS_DISCARDED                   = 0x72,  // The buffer to write to file was not NVS ok or UBX ok and is discarded
  INFO_NEW_FRAME_DETECTED_FRAG_MISS_DISCARDED     = 0x73,  // The rx fragment is of a new frame but not frag0, it is discarded
  INFO_SAME_FRAME_MISSING_FRAG_DETECTED_DISCARDED = 0x74,  // The rx fragment is of same frame but is a fragment miss, (should soon be followed by INFO_BUFFER_BAD_GPS_DISCARDED)

  INFO_BUFFER_NVS_OK_WRITTEN_TO_FILE              = 0x80,  // A complete NVS frame has been read and is written to file
  INFO_BUFFER_UBX_OK_WRITTEN_TO_FILE              = 0x81,  // A complete UBX frame has been read and is written to file

  INFO_BEGIN                                      = 0xFF,  // Written at the start and end of log file
} gps_info_t;


#endif // __BBB_COMMANDS_H__
