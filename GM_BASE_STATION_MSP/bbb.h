/***********************************************************************************
Author      :     Laurent Folladore
Date        :     23.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     bbb.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     BeagleBone Black

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#ifndef __BBB_H__
#define __BBB_H__

#include <stdbool.h>
#include <stdint.h>


#define BBB_AWAKE_TIMEOUT_S  60

#define BBB_WAKING_TIME_MINUTES 4  // Time spent waking up, collecting and communicating parameters


extern uint8_t cmdSetStationName[16];
extern uint8_t cmdSetSessionNumber[4];
extern uint8_t cmdSetTime[6];
extern uint8_t cmdSetInfo[5];

extern const uint8_t cmdPrepareNewSession[];
extern const uint8_t cmdGetFtpParameters[];
extern const uint8_t cmdStartTreatment[];


/**
 * Powers down the BBB
 * If it was awake, sends a shutdown command
 * Clears all pins used by the BBB
 */
void bbb_power_down(void);


/**
 * Powers down the BBB
 * Does not send a shutdown command
 * Waits a shorter amount of time than bbb_power_down
 */
void bbb_power_down_fast(void);


/**
 * Powers up the BBB
 */
void bbb_power_up(void);


/**
 * Sends a command to the BBB
 * @param pCmd the command to send to the BBB
 * @param pResult the pointer to write the BBB's answer to
 * @param maxResultSize how many bytes can at most be written in pResult
 * @return true if success, false otherwise
 */
bool bbb_send_command(const uint8_t* pCmd, uint8_t* pResult, uint8_t maxResultSize);


/**
 * Sends the BBB_SHUTDOWN command to the BBB
 * This exists in order to be able to send a shutdown command
 * without trapping in the process, allowing to send a shutdown
 * command when trapped for the BBB to elegantly exit instead of 
 * risking corruption
 */
void bbb_send_shutdown();


/**
 * Initializes the BBB frame
 */
void bbb_frame_init(void);


/**
 * Fills the BBB frame until full or an error occurs
 */
void bbb_frame_fill(void);


#endif // __BBB_H__
