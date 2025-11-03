/*******************************************************************************
Author      :     Brunner Nicolas
Date        :     22.10.2012
Modified by :     Folladore Laurent
Date        :     11.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     nvs_uart.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Interface for driving UART for NVS

Project     :     CTI_YLX

Copyright   :     MIS-DC
*******************************************************************************/

#ifndef __NVS_UART_H__
#define __NVS_UART_H__

#include "uart.h"

#include <stdint.h>


#define NVS_RX_BUFFER_SIZE 4096 // power of 2 better (to enlarge, change type of Index variables)
#define NVS_TX_BUFFER_SIZE 32   // power of 2 better (to enlarge, change type of Index variables)

#define NVS_RX_DROP_THRESHOLD  3096 // if NVS RX buffer reaches this size, consume it even if RF tx is not possible

#if NVS_RX_DROP_THRESHOLD > NVS_RX_BUFFER_SIZE
 #error NVS_RX_DROP_THRESHOLD Should be <= NVS_RX_BUFFER_SIZE to avoid overflow
#endif


/**
 * Uninitializes the NVS UART
 */
void nvs_uart_uninit(void);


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
void nvs_uart_init(uart_callback_t dataReceiveCallbackNew,
               uart_callback_t txBufferNotFullCallbackNew,
               uart_callback_t txBufferEmptyCallbackNew,
               uart_callback_t rxBufferOverflowCallbackNew,               
               baudrate_t baudrate, parity_t parity, stop_bits_t stopBits);


/**
 * Flushes the receiver buffer (values are lost)
 */
__monitor void nvs_uart_flush_rx_buffer(void);


/**
 * Flushes the transmitter buffer (values are lost)
 */
__monitor void nvs_uart_flush_tx_buffer(void);
 

/**
 * Reads data from the NVS UART
 * @param data where the data should be read
 * @param size the number of bytes to be read
 * @return the number of bytes effectively read
 */
uint16_t nvs_uart_read(uint8_t* data, uint16_t size);


/**
 * Write data to the NVS UART
 * @param data the data to be written
 * @param size the number of bytes to be written
 * @return the number of bytes effectively written
 */
uint16_t nvs_uart_write(const uint8_t* data, uint16_t size);


/**
 * Gets the number of bytes available to be read
 * @return the number of bytes available to be read
 */
uint16_t nvs_uart_get_read_available(void);


/**
 * ISR for NVS UART rx, called when there is data to be read
 */
void nvs_uart_rx_isr(void);


/**
 * ISR for NVS UART tx, called when there is data to be written
 */
void nvs_uart_tx_isr(void);


#endif // __NVS_UART_H__
