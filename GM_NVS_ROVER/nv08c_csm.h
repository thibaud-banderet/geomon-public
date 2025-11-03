/***********************************************************************************
Author      :     Laurent Folladore
Date        :     09.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     nv08c_csm.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     GPS NVS NV08C-CSM

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#ifndef __NV08C_CSM_H__
#define __NV08C_CSM_H__

#include <stdbool.h>
#include <stdint.h>


#define COORDINATE_SIZE (49+1)    // First byte is 0xF6 then content as described

/* Coordinate content
Offset	Description	          TYPE 
   0      X [m]                   FP64 
   8      Y [m]                   FP64 
  16      Z [m]                   FP64 
  24      RMS error of X [m]      FP64 
  32      RMS error of X [m]      FP64 
  40      RMS error of X [m]      FP64 
  48      Static/kinematic mode   INT8U
*/


/**
 * Tests the UART channel with the NV08C-CSM GPS by sending a request
 * @return true if successful, false otherwise
 */
bool nvs_test_communication(void);


/**
 * Sets the session number
 * @param session the new session number
 */
void nvs_set_session_number(uint16_t session);


/**
 * Starts a session of NV08C-CSM GPS data gathering
 * and sending said data to the Base
 * @param session the session number
 * @return true if successful, false otherwise
 */
bool nvs_start_session(uint16_t session);


/**
 * Powers up the NV08C-CSM GPS
 */
void nvs_power_up(void);


/**
 * Powers down the NV08C-CSM GPS
 */
void nvs_power_down(void);


/**
 * Extracts data of NVS frame without heading 0x10 inner doubled 0x10 and footer 0x10 0x03
 * @param pDest where to write the extracted frame
 * @param pSource where to read the frame from
 * @param maxSize maximum data to extract
 * @return how much data was extracted
 */
uint16_t nvs_extract_frame(uint8_t* pDest, const uint8_t* pSource, uint16_t maxSize);


/**
 * Initializes a frame to receive NVS data
 * This COMPLETELY resets the NVS frame (session parameters too)
 */
void nvs_frame_init(void);


/**
 * Reads data from the NV08C-CSM GPS to fill up an NVS frame
 */
void nvs_frame_fill(void);


#endif // __NV08C_CSM_H__
