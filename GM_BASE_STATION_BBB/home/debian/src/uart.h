/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     11.08.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     uart.h

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Uart communication

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#ifndef __UART_H__
#define __UART_H__

#include <stdbool.h>
#include <stdint.h>


#define BAUDRATE        B115200
#define BAUDRATE_STR    "115200"
#define MODEMDEVICE     "/dev/ttyS1"


typedef void (*data_received_callback_t)(void);


/**
 * Opens the UART
 * @param callback the callback to be called when data has been received
 */
bool uart_open(data_received_callback_t callback);


/**
 * Closes the UART
 */
void uart_close(void);


/**
 * Reads data from the UART
 * @param data where the data should be read
 * @param size the number of bytes to read
 * @return the number of bytes effectively read
 */
uint16_t uart_read(uint8_t* data, uint16_t size);


/**
 * Writes data to the UART
 * @param data the data to be written
 * @param size the number of bytes to write
 * @return the number of bytes effectively written
 */
uint16_t uart_write(const uint8_t* data, uint16_t size);


/**
 * Waits for timeout and returns whether uart can be read
 * @param timeoutSec seconds part of the timeout
 * @param timeoutUsec nanoseconds part of the timeout
 * @return true if ready to be read
 */
bool uart_wait_ready(long timeoutSec, long timeoutUsec);


#endif // __UART_H__ 


