/***********************************************************************************
Author      :     Folladore Laurent
Date        :     22.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     ext_flash.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     External Flash

Project     :     GEOMON

Copyright   :     MIS-DC
************************************************************************************/

#ifndef __EXT_FLASH_H__
#define __EXT_FLASH_H__


#include <stdbool.h>
#include <stdint.h>


// USART (SPI UCB1)
#define CTL0               UCB1CTL0
#define CTL1               UCB1CTL1
#define BR0                UCB1BR0
#define BR1                UCB1BR1
#define IFG                UC1IFG
#define TXIFG              UCB1TXIFG
#define RXIFG              UCB1RXIFG
#define RXBUF              UCB1RXBUF
#define TXBUF              UCB1TXBUF


// THESE COMMANDS ARE SHARED BETWEEN MX25 AND SST
// UNIQUE COMMANDS ARE DEFINED IN EACH MEMORY'S HEADER FILE
//ID commands
#define FLASH_READ_JEDEC_ID      0x9F    //RDID (Read Identification)

//Register commands
#define FLASH_WRITE_STATUS_REG    0x01    //WRSR (Write Status Register)
#define FLASH_READ_STATUS_REG     0x05    //RDSR (Read Status Register)

//READ commands
#define FLASH_READ                0x03    //READ (1 x I/O)

//Program commands
#define FLASH_WRITE_ENABLE        0x06    //WREN (Write Enable)
#define FLASH_WRITE_DISABLE       0x04    //WRDI (Write Disable)
#define FLASH_PROGRAM             0x02    //PP (page program) or byte program for SST

//Erase commands
#define FLASH_CHIP_ERASE          0x60    //CE (Chip Erase) hex code: 60 or C7

#define FLASH_NOP                 0x00    //NOP (No Operation)


/**
 * Sends a byte to the flash via SPI
 * This is only meant to be used in the flash memory functions
 */
uint8_t spi_send_byte(uint8_t byte);


/**
 * Initializes the flash
 * @return true if success, false otherwise
 */
bool ext_flash_init(void);


/**
 * Erases the flash entirely
 */
void ext_flash_erase(void);


/**
 * Reads a certain amount of data from the flash
 * @param data the pointer to read the data to
 * @param size how much data to read
 * @return how much data was read
 */
uint16_t ext_flash_read(uint8_t* data, uint16_t size);


/**
 * Writes a certain amount of data to the flash
 * @param data the point to the data to be written
 * @param size how much data to write
 * @return how much data was written
 */
uint16_t ext_flash_write(const uint8_t* data, uint16_t size);


/**
 * Checks how many bytes are available to read
 * @return the amount of bytes available to read
 */
uint32_t ext_flash_get_read_available(void);

/**
 * Checks how many bytes are available to write
 * @return the amount of bytes available to write
 */
uint32_t ext_flash_get_write_available(void);


/**
 * Changes the current write and read addresses of the flash
 * @param writeAddrNew new write address
 * @param readAddrNew new read address
 */
void ext_flash_dev(uint32_t writeAddrNew, uint32_t readAddrNew);


#endif // __EXT_FLASH_H__
