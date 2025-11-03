/*******************************************************************************
Author      :     Brunner Nicolas
Date        :     22.10.2012
Modified by :     Folladore Laurent
Date        :     09.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     bbb_uart.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Interface for driving UART for BBB

Project     :     CTI_YLX

Copyright   :     MIS-DC
*******************************************************************************/

#ifndef __BBB_UART_H__
#define __BBB_UART_H__


#include "uart.h"

#include <stdint.h>


/**
 * Uninitializes the UART
 */
void bbb_uart_uninit(void);


/**
 * Initializes the UART
 * @param dataReceiveCallbackNew the callback to be called when data has been received
 * @param txBufferNotFullCallbackNew the callback to be called when the tx buffer is not full anymore
 * @param txBufferEmptyCallbackNew the callback to be called when the tx buffer is empty
 * @param rxBufferOverflowCallbackNew the callback to be called when the rx buffer overflows
 * @param baudrate the baudrate in bps
 * @param parity the parity
 * @param stopBits the number of stop bits
 * @param flowControl the flow control
 */
void bbb_uart_init(uart_callback_t dataReceiveCallbackNew,
               uart_callback_t txBufferNotFullCallbackNew,
               uart_callback_t txBufferEmptyCallbackNew,
               uart_callback_t rxBufferOverflowCallbackNew,               
               baudrate_t baudrate, parity_t parity, stop_bits_t stopBits);


/**
 * Reads data from the UART
 * @param data where the data should be read
 * @param size the number of bytes to be read
 * @return the number of bytes effectively read
 */
uint16_t bbb_uart_read(uint8_t* data, uint16_t size);


/**
 * Writes data to the UART
 * @param data the data to be written
 * @param size the number of bytes to be written
 * @return the number of bytes effectively written
 */
uint16_t bbb_uart_write(const uint8_t* data, uint16_t size);


/**
 * Get the number of bytes available to be read
 * @return the number of bytes available to be read
 */
uint16_t bbb_uart_get_read_available(void);


/**
 * ISR for BBB uart rx, to be called upon ISR execution
 */
void bbb_uart_rx_isr(void);

/**
 * ISR for BBB uart tx, to be called upon ISR execution
 */
void bbb_uart_tx_isr(void);


/**
 * Resets the rx buffer variables
 * DISCARDS REMAINING BYTES
 */
__monitor void bbb_uart_flush_rx_buffer(void);


/**
 * Resets the tx buffer variables
 * DISCARDS REMAINING BYTES
 */
__monitor void bbb_uart_flush_tx_buffer(void);


#endif // __BBB_UART_H__
