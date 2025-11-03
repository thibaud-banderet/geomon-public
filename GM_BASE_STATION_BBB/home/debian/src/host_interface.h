/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     11.08.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     host_interface.h

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Host interface (GM_BASE_STATION) communication

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#ifndef __HOST_INTERFACE_H__
#define __HOST_INTERFACE_H__

#include <stdbool.h>
#include <stdint.h>


#define BUFFER_SIZE 256

typedef struct {
  uint8_t data[BUFFER_SIZE];
  uint16_t size;
} buffer_t;


typedef void (*host_interface_callback_t)(buffer_t*);


/**
 * Initializes the host interface
 */
bool host_interface_init(void);


/**
 * Sets the function to be called when a read buffer becomes available
 * @param callback the function to be used as callback
 */
void host_interface_set_data_received_callback(host_interface_callback_t callback);


/**
 * Sets the rx buffer
 * @param buffer the rx buffer to be used
 */
void host_interface_set_rx_buffer(buffer_t* buffer);


/**
 * Gets a write buffer
 * @return a write buffer or NULL if no buffer is available
 */
buffer_t* host_interface_get_write_buffer(void);


/**
 * Sends a write buffer to the MSP
 * This also "frees" the buffer in the sense that
 * it cannot be used anymore after the call
 * @param buffer the write buffer to be sent
 */
void host_interface_send_write_buffer(buffer_t* buffer);


/**
 * Uninitializes the host interface
 */
void host_interface_uninit(void);


/**
 * Tries to read a frame or part of one from the BASE
 * Calls a callback whenever a frame is completed
 */
void host_interface_get_frame(void);


#endif // __HOST_INTERFACE_H__
