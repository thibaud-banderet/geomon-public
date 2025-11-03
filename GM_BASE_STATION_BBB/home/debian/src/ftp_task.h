/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     05.12.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     ftp_task.h

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Handles ftp communication

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#ifndef __FTP_TASK_H__
#define __FTP_TASK_H__

#include "gm_base_station_bbb.h"


typedef enum {
  FTP_ACTION_WRITE_FILES,
  FTP_ACTION_READ_EXE_FILE,
  FTP_ACTION_READ_ARCHIVE_FILE,
  FTP_ACTION_READ_CONFIG_FILE,
  FTP_ACTION_QUIT,
} ftp_task_action_t;


typedef enum {
  FTP_EVENT_NONE,
  FTP_EVENT_READ_EXE_FILE_SUCCEED,
  FTP_EVENT_READ_EXE_FILE_FAILED,
  FTP_EVENT_READ_ARCHIVE_FILE_SUCCEED,
  FTP_EVENT_READ_ARCHIVE_FILE_FAILED,
  FTP_EVENT_READ_CONFIG_FILE_SUCCEED,
  FTP_EVENT_READ_CONFIG_FILE_FAILED,
} ftp_task_event_t;


/**
 * Initializes the FTP task handler, also calls ftp_init()
 */
void ftp_task_init(void);


/**
 * Uninitializes the FTP task handler, also calls ftp_uninit() eventually
 */
void ftp_task_uninit(void);


/**
 * Starts the FTP task handler in a new thread
 */
void ftp_task_start(void);


/**
 * Reads the FTP task parameters into the arguments given
 * @param pGeneral where the general struct should be read
 * @param pMeasure where the measure struct should be read
 * @param pIsm where the ism struct should be read
 * @param pFtp where the ftp struct should be read
 * @param pGpsReference where the gpsReference struct should be read
 * @param pRtklib where the rtklib struct should be read
 * @param pDebug where the debug struct should be read
 */
void ftp_task_read_parameters(general_t* pGeneral, measure_t* pMeasure, ism_t* pIsm, ftp_t* pFtp, 
                            gps_reference_t* pGpsReference, rtklib_t* pRtklib, debug_t* pDebug);


/**
 * Writes the arguments into the FTP task parameters
 * @param pGeneral the general struct to read from
 * @param pMeasure the measure struct to read from
 * @param pIsm the ism struct to read from
 * @param pFtp the ftp struct to read from
 * @param pGpsReference the gpsReference struct to read from
 * @param pRtklib the rtklib struct to read from
 * @param pDebug the debug struct to read from
 */
void ftp_task_write_parameters(general_t* pGeneral, measure_t* pMeasure, ism_t* pIsm, ftp_t* pFtp, 
                            gps_reference_t* pGpsReference, rtklib_t* pRtklib, debug_t* pDebug);


/**
 * Configures FTP with the parameters, should be called whenever the FTP parameters change
 */
void ftp_task_configure(void);


/**
 * Sets the FTP task handler's current action
 * @param action the action to set to
 */
void ftp_task_set_action(ftp_task_action_t action);


/**
 * Gets the FTP task handler's current event
 * @return the current event
 */
ftp_task_event_t ftp_task_get_event(void);


/**
 * Sets the station name of this BBB, this is used for file paths on the FTP
 * @param stationName the name of the station
 */
void ftp_task_set_station_name(char* stationName);


/**
 * Tries to read a config file on the FTP server
 * @param currentSessionUtc the time prefix to add to the config file on FTP if it is read
 */
void ftp_task_read_config_file(char* currentSessionUtc);


/**
 * Tries to read an executable file on the FTP server
 * @param currentSessionUtc the time prefix to add to the executable file on FTP if it is read
 */
void ftp_task_read_exe_file(char* currentSessionUtc);


/**
 * Tries to read a script file on the FTP server
 * @param currentSessionUtc the time prefix to add to the script file on FTP if it is read
 */
void ftp_task_read_archive_file(char* currentSessionUtc);


#endif // __FTP_TASK_H__
