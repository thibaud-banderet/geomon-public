/*******************************************************************************
Author      :     Folladore Laurent
Date        :     11.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     rm1_uart.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Interface for driving UART for RM1

Project     :     GEOMON

Copyright   :     MIS-DC
*******************************************************************************/

#include "rm1_uart.h"

#include "project.h"
#include "util.h"

#include <io430.h>
#include <stdbool.h>
#include <string.h>


// DEFINITION for UCA1
// Control bits
#define CTL0_bit             UCA1CTL0_bit
#define CTL1_bit             UCA1CTL1_bit
#define BR0                  UCA1BR0
#define BR1                  UCA1BR1
#define MCTL                 UCA1MCTL
#define STAT_bit             UCA1STAT_bit

// Transmission buffers
#define RXBUF                UCA1RXBUF
#define TXBUF                UCA1TXBUF

// Interrupts control
#define RXIE                 UC1IE_bit.UCA1RXIE
#define TXIE                 UC1IE_bit.UCA1TXIE
#define RXIFG                UC1IFG_bit.UCA1RXIFG
#define TXIFG                UC1IFG_bit.UCA1TXIFG

// Hardware pin control
#define TXSEL                P3SEL_bit.P6
#define TXDIR                P3DIR_bit.P6
#define RXSEL                P3SEL_bit.P7
#define RXDIR                P3DIR_bit.P7

#define CLOCK_SEL0           1
#define CLOCK_SEL1           1 // SEL0 = SEL1 = 1 => SMCLK


#if SMCLK == 1000000
// Only valid for SMCLK = 1MHz, see Tables 15-4 and 15-5 of MSP430x2xx Family User's Guide
// BRCLK = 1MHz                                                          
//                                                                       
//        UCBRx  UCBRSx  UCBRFx  UCOS16                                  
//   9600   104       1       0       0                                  
//  19200    52       0       0       0                                  
//  38400    26       0       0       0                                  
//  57600     1       7       0       1                                  
// 115200     8       6       0       0 
//
// UCBRx = (tableBR1 << 8) + tableBR0
// MCTL = (UCBRFx << 4) + (UCBRSx << 1) + UCOS16
//
//                                         9600  19200 38400 57600 115200
static const unsigned char tableBR0[]  = { 104,   52,   26,    1,    8};
static const unsigned char tableBR1[]  = {   0,    0,    0,    0,    0};
static const unsigned char tableMCTL[] = {0x02, 0x00, 0x00, 0x0F, 0x0C};

#elif SMCLK == 8000000
// Only valid for SMCLK = 8MHz, see Tables 15-4 and 15-5 of MSP430x2xx Family User's Guide
// BRCLK = 1MHz                                                          
//                                                                       
//        UCBRx  UCBRSx  UCBRFx  UCOS16                                  
//   9600    52       0       1       1                                  
//  19200    26       0       1       1                                  
//  38400    13       0       0       1                                  
//  57600     8       0      11       1                                  
// 115200     4       5       3       1 
//
// UCBRx = (tableBR1 << 8) + tableBR0
// MCTL = (UCBRFx << 4) + (UCBRSx << 1) + UCOS16
//
//                                         9600  19200 38400 57600 115200
static const unsigned char tableBR0[]  = {  52,   26,   13,    8,    4};
static const unsigned char tableBR1[]  = {   0,    0,    0,    0,    0};
static const unsigned char tableMCTL[] = {0x11, 0x11, 0x01, 0xB1, 0x3B};
#endif


static uart_callback_t dataReceiveCallback = NULL;
static uart_callback_t txBufferNotFullCallback = NULL;
static uart_callback_t txBufferEmptyCallback = NULL;
static uart_callback_t rxBufferOverflowCallback = NULL;

#define RX_BUFFER_SIZE 4096 // power of 2 better (make sure variables types reach that number)
#define TX_BUFFER_SIZE 512  // power of 2 better (make sure variables types reach that number)

static uint8_t rxBuffer[RX_BUFFER_SIZE];
static uint16_t rxBufferReadIndex = 0;
static uint16_t rxBufferWriteIndex = 0;
volatile static uint16_t rxBufferFillCount = 0;

static uint8_t txBuffer[TX_BUFFER_SIZE];
static uint16_t txBufferReadIndex = 0;
static uint16_t txBufferWriteIndex = 0;
volatile static uint16_t txBufferFillCount = 0;
static bool txBufferFull = false;


void rm1_uart_uninit(void) {
  CTL1_bit.UCSWRST = 1;
  RXIE = 0;
  TXIE = 0;  
  
  TXSEL = 0;
  TXDIR = 0;
  RXSEL = 0;
  RXDIR = 0;  
}


static void set_baudrate(baudrate_t baudrate) {
  CTL1_bit.UCSWRST = 1;
   
  BR0 = tableBR0[baudrate];
  BR1 = tableBR1[baudrate];
  MCTL = tableMCTL[baudrate];
  
  CTL1_bit.UCSWRST = 0;  
}


void rm1_uart_init(uart_callback_t dataReceiveCallbackNew, 
               uart_callback_t txBufferNotFullCallbackNew, 
               uart_callback_t txBufferEmptyCallbackNew,
               uart_callback_t rxBufferOverflowCallbackNew,
               baudrate_t baudrate, parity_t parity, stop_bits_t stopBits) {
    
  dataReceiveCallback = dataReceiveCallbackNew;
  txBufferNotFullCallback = txBufferNotFullCallbackNew;
  txBufferEmptyCallback = txBufferEmptyCallbackNew;
  rxBufferOverflowCallback = rxBufferOverflowCallbackNew;
  
  // pins configuration
  TXSEL = 1;
  TXDIR = 1;
  RXSEL = 1;
  RXDIR = 0;

  // 1) Set SWRST (BIS.B #SWRST,&UxCTL)
  CTL1_bit.UCSWRST = 1;
    
  // 2) Initialize all USART registers with SWRST = 1 (including UxCTL)
  CTL0_bit.UCSYNC = 0;  // Sync-Mode  0:UART-Mode / 1:SPI-Mode
  CTL0_bit.UCMODE0 = 0; // Async. Mode: USCI Mode 0
  CTL0_bit.UCMODE1 = 0; // Async. Mode: USCI Mode 1
  if (stopBits == STOP_BITS_1) {
    CTL0_bit.UCSPB = 0;   // Async. Mode: Stop Bits  0:one / 1: two
  } else {
    CTL0_bit.UCSPB = 1;   // Async. Mode: Stop Bits  0:one / 1: two    
  }
  CTL0_bit.UC7BIT = 0;  // Async. Mode: Data Bits  0:8-bits / 1:7-bits
  CTL0_bit.UCMSB = 0;   // Async. Mode: MSB first  0:LSB / 1:MSB
  
  if (parity == PARITY_NONE) {
    CTL0_bit.UCPAR = 0;   // Async. Mode: Parity     0:odd / 1:even
    CTL0_bit.UCPEN = 0;   // Async. Mode: Parity enable
  } else if (parity == PARITY_EVEN) {
    CTL0_bit.UCPAR = 1;   // Async. Mode: Parity     0:odd / 1:even
    CTL0_bit.UCPEN = 1;   // Async. Mode: Parity enable
  } else if (parity == PARITY_ODD) {  
    CTL0_bit.UCPAR = 0;   // Async. Mode: Parity     0:odd / 1:even
    CTL0_bit.UCPEN = 1;   // Async. Mode: Parity enable
  }
    
  CTL1_bit.UCBRKIE = 0; // Break interrupt enable
  CTL1_bit.UCRXEIE = 0; // RX Error interrupt enable
  CTL1_bit.UCSSEL0 = CLOCK_SEL0; // USCI 0 Clock Source Select 0
  CTL1_bit.UCSSEL1 = CLOCK_SEL1; // USCI 0 Clock Source Select 1
  
  set_baudrate(baudrate);
  
  // 3) Clear SWRST via software (BIC.B #SWRST,&UxCTL)
  CTL1_bit.UCSWRST = 0;
  
  // 4) Enable interrupts
  RXIE = 1;
}


void rm1_uart_enable_rx_irq(bool enable) {
  if (enable) {
    RXIE = 1;
  } else {
    RXIE = 0;
  }
}


uint16_t rm1_uart_read(uint8_t* data, uint16_t size) {
  __istate_t s;
  uint16_t effectiveRead;
  uint16_t readCountToBound;
  uint16_t readCountFromBound;  
  
  if (rxBufferFillCount) {
    effectiveRead = MIN(rxBufferFillCount, size);
    readCountToBound = MIN(RX_BUFFER_SIZE - rxBufferReadIndex, effectiveRead);
    readCountFromBound = effectiveRead - readCountToBound;
   
    memcpy(data, &rxBuffer[rxBufferReadIndex], readCountToBound);
    if (readCountFromBound) {
      memcpy(&data[readCountToBound], rxBuffer, readCountFromBound);
    }
    rxBufferReadIndex = (rxBufferReadIndex + effectiveRead) % RX_BUFFER_SIZE;
    
    s = __get_interrupt_state();
    __disable_interrupt();
    rxBufferFillCount -= effectiveRead;
    __set_interrupt_state(s);    
  } else {
    effectiveRead = 0;
  }
  
  return effectiveRead;
}


uint16_t rm1_uart_write(const uint8_t* data, uint16_t size) {
  __istate_t s;  
  uint16_t effectiveWrite;
  uint16_t writeCountToBound;
  uint16_t writeCountFromBound;
    
  if (txBufferFillCount < TX_BUFFER_SIZE) {
    effectiveWrite = MIN(TX_BUFFER_SIZE - txBufferFillCount, size);
    txBufferFull = (effectiveWrite < size);
    writeCountToBound = MIN(TX_BUFFER_SIZE - txBufferWriteIndex, effectiveWrite);           
    writeCountFromBound = effectiveWrite - writeCountToBound;
    
    memcpy(&txBuffer[txBufferWriteIndex], data, writeCountToBound);
    if (writeCountFromBound) {
      memcpy(txBuffer, &data[writeCountToBound], writeCountFromBound);
    }
    txBufferWriteIndex = (txBufferWriteIndex + effectiveWrite) % TX_BUFFER_SIZE;
    
    s = __get_interrupt_state();
    __disable_interrupt();    
    txBufferFillCount += effectiveWrite;
    __set_interrupt_state(s);    
    TXIE = 1;
  } else {
    effectiveWrite = 0;    
  }
  
  return effectiveWrite;  
}


uint16_t rm1_uart_get_read_available(void) {
  return rxBufferFillCount;
}


__monitor void rm1_uart_flush_rx_buffer(void) {
  rxBufferReadIndex = 0;
  rxBufferWriteIndex = 0;
  rxBufferFillCount = 0;  
}


__monitor void rm1_uart_flush_tx_buffer(void) {
  txBufferReadIndex = 0;
  txBufferWriteIndex = 0;
  txBufferFillCount = 0;
  TXIE = 0;
}


uint16_t rm1_uart_get_write_available(void) {
  return TX_BUFFER_SIZE - txBufferFillCount;
}


void rm1_uart_rx_isr(void) {
  if (rxBufferFillCount < RX_BUFFER_SIZE) {
    rxBuffer[rxBufferWriteIndex] = RXBUF;
    #pragma diag_suppress=Pa084 // Warning[Pa084]: pointless integer comparison, the result is always false
    if (++rxBufferWriteIndex > RX_BUFFER_SIZE - 1) {
      rxBufferWriteIndex = 0;
    }
    #pragma diag_default=Pa084
    rxBufferFillCount++;
    
    if (dataReceiveCallback) {
      dataReceiveCallback();
    }
  } else {
    RXBUF;
    if (rxBufferOverflowCallback) {
      rxBufferOverflowCallback();
    }
  }
}


void rm1_uart_tx_isr(void) {
  if (txBufferFillCount != 0) {
    TXBUF = txBuffer[txBufferReadIndex];
    #pragma diag_suppress=Pa084 // Warning[Pa084]: pointless integer comparison, the result is always false    
    if (++txBufferReadIndex > TX_BUFFER_SIZE - 1) {
      txBufferReadIndex = 0;
    }
    #pragma diag_default=Pa084
    txBufferFillCount--;
    if (txBufferFull) {
      txBufferFull = false;
      if (txBufferNotFullCallback) {
        txBufferNotFullCallback();
      }
    }
  } else {
    TXIE = 0;
    if (txBufferEmptyCallback) {
      txBufferEmptyCallback();
    }
  }
}
