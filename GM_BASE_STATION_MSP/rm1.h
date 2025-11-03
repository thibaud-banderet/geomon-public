/***********************************************************************************
Author      :     Laurent Folladore
Date        :     09.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     rm1.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Y-Lynx RM1

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#ifndef __RM1_H__
#define __RM1_H__


#include <stdbool.h>
#include <stdint.h>


#define ROVER_WAKING_TIME_MINUTES 1 // Margin to ensure ROVER syncs and is ready for session


/**
 * Initializes the RM1
 * This includes calling rm1_power_down
 */
void rm1_init(void);


/**
 * Initializes the RM1 frame
 */
void rm1_frame_init(void);


/**
 * Powers the RM1 down
 */
void rm1_power_down(void);


/**
 * Powers the RM1 up
 */
void rm1_power_up(void);


/**
 * Configures the RM1 with a given profile and address
 * @param profile communication profile used, RF_CHANNEL rotary button
 * @param address address of this base, GPS_ID rotary button
 * @return true on success, false otherwise
 */
bool rm1_configure(uint8_t profile, uint8_t address);


/**
 * Sends data to the RM1, which is sent to rovers with ISM
 * @param pData the data to send
 * @param size size of the data to send
 * @return true on success, false otherwise
 */
bool rm1_send_data(uint8_t* pData, uint8_t size);


/**
 * Checks if there is a transmission pending for RM1, changes yellow LED accordingly
 * @return true if there is a transmission pending, false otherwise
 */
bool rm1_is_tx_pending(void);


/**
 * Fills the RM1 frame until full or an error occurs
 */
void rm1_frame_fill(void);


/**
 * Sets txPending to false
 */
void rm1_gpio0_isr(void);


/**
 * Enables RM1 receiver interrupts
 */
void rm1_enable_rx();


/**
 * Disables RM1 receiver interrupts
 */
void rm1_disable_rx();


/**
 * Clears the reset bit for RM1
 */
void rm1_program_configure(void);


#endif // __RM1_H__
