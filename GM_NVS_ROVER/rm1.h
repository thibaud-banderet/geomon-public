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


/**
 * Initializes the RM1
 * Can be called without powering up RM1
 * No need to call again after powering up
 */
void rm1_init(void);


/**
 * Initializes the RM1 frame
 */
void rm1_frame_init(void);


/**
 * Powers down the RM1
 */
void rm1_power_down(void);


/**
 * Powers up the RM1
 */
void rm1_power_up(void);


/**
 * Configures the RM1 with parameters
 * @param profile the index of the RM1 profile to use
 * @param address the address for RM1, the Rover's GPS ID is used
 * @return true if successful, false otherwise
 */
bool rm1_configure(uint8_t profile, uint8_t address);


/**
 * Sends data to the RM1
 * @param pData the data to be sent
 * @param size the size of the data
 * @return true if successful, false otherwise
 */
bool rm1_send_data(uint8_t* pData, uint8_t size);


/**
 * Sends data prefixed by its size to the RM1
 * @param pData the data to be sent
 * @param size the size of the data
 * @return true if successful, false otherwise
 */
bool rm1_send_data_prefixed_with_size(uint8_t* pData, uint8_t size);


/**
 * Checks whether an RM1 tranmission is pending
 * @return true if there is a pending RM1 transmission, false otherwise
 */
bool rm1_is_tx_pending(void);


/**
 * Reads data to fill up an RM1 frame
 */
void rm1_frame_fill(void);


/**
 * Called when there is no more transmission pending
 */
void rm1_gpio0_isr(void);


/**
 * Called on SYNC_OUT
 */
void rm1_gpio1_isr(void);


/**
 * Clears the nReset pin for RM1
 */
void rm1_program_configure(void);


/**
 * Checks the RM1 transmission send sequence
 * @return 0 if nothing is being sent, otherwise the value that is being sent (1-255)
 */
uint16_t rm1_get_current_tx_send_sequence(void);


/**
 * Resets the sync count for RM1
 * @return the sync count value before resetting
 */
__monitor uint8_t rm1_reset_sync_count(void);


#endif // __RM1_H__
