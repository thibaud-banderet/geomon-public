/***********************************************************************************
Author      :     Banderet Thibaud
Date        :     30.10.2024
Filename    :     neo_f9p.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     GPS ublox NEO-F9P

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#ifndef __NEO_F9P_H__
#define __NEO_F9P_H__

#include <stdbool.h>
#include <stdint.h>


#define UBX_POST_FILTER_BUFFER_SIZE 5500  // power of 2 better (make sure all relevant variables use the right type (uintX_t))

#define COORDINATE_SIZE 32    // Content described below

/* Coordinate content
Offset	Description	            TYPE 
0       0x01                    UBX-NAV-POSLLH Class ID
1       0x02                    UBX-NAV-POSLLH Message ID
2       Length of payload       U2
4       Time of week [ms]       U4 
8       Longitude [deg*1e-7]    I4
12      Latitude [deg*1e-7]     I4
16      Height (ellips.) [mm]   I4  
20      Height (sea level) [mm] I4
24      Horizontal acc. [mm]    U4
28      Vertical acc. [mm]      U4
*/


/**
 * Sets the session number
 * @param session the new session number
 */
void ubx_set_session_number(uint16_t session);


/**
 * Starts a session of NEO-F9P GPS data gathering
 * and sending said data to the Base
 * @param session the session number
 * @param constellations the frequencies to use for each constellation (0b00001111 in order : GLO L1, GAL L1+L5, GPS L5, GPS L1)
 * @return true if successful, false otherwise
 */
bool ubx_start_session(uint16_t session, uint8_t constellations);


/**
 * Powers up the NEO-F9P GPS
 */
void ubx_power_up(void);


/**
 * Powers down the NEO-F9P GPS
 */
void ubx_power_down(void);


/**
 * Extracts data of UBX frame without heading 0xb5 0x62
 * @param pDest where to write the extracted frame
 * @param pSource where to read the frame from
 * @param maxSize maximum data to extract
 * @return how much data was extracted
 */
uint16_t ubx_extract_frame(uint8_t* pDest, const uint8_t* pSource, uint16_t maxSize);


/**
 * Initializes a frame to receive UBX data
 * This COMPLETELY resets the UBX frame (session parameters too)
 */
void ubx_frame_init(void);


/**
 * Reads data from the NEO-F9P GPS to fill up a UBX frame
 */
void ubx_frame_fill(void);


/**
 * Gets the number of bytes available to be read in the post filter buffer
 * Since frames are stored frame by frame (not byte by byte), if this is bigger then 1, it has a frame
 * @return the number of bytes available to be read in the post filter buffer
 */
uint16_t ubx_post_filter_get_read_available();


/**
 * Writes a UBX frame from the post filter buffer into dest
 * This also removes the frame from the buffer
 * @param dest where the frame should be written
 * @return the number of bytes written into dest
 */
uint8_t ubx_post_filter_get_frame(uint8_t* dest);


/**
 * Stores a UBX frame into the post filter buffer
 * This buffer allows for only storing frames that will be sent
 * Instead of storing all frames and overflowing buffers
 * @param data the data to be written
 * @param size the number of bytes to be written
 */
void ubx_store_for_sending(uint8_t* data, uint8_t size);


#endif // __NEO_F9P_H__
