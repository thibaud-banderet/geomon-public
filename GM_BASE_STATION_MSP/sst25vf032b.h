/***********************************************************************************
Author      :     Laurent Folladore
Date        :     09.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     sst25vf032b.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     SST memory chip

Project     :     GEOMON

Copyright   :     HEIG-VD


NOTE : this code is essentially based on https://code.google.com/p/sst25vf032b-driver/

************************************************************************************/

#ifndef __SST25VF032B_H__
#define __SST25VF032B_H__


#include <stdint.h>


#define SST_AAI_WORD_PROGRAM			0xAD

#define SST_FLASH_SIZE_BYTES 4194304 // 4MB


/**
 * Reads len bytes from address addr and writes to buf
 * The read instruction supports up to 25MHz read
 * @param buf buffer to receive data
 * @param addr valid address in range 0x0 - 0x3fffff
 * @param len number of bytes to read
 */
void sst_read(uint8_t* buf, uint32_t addr, uint16_t len);


/**
 * Clears all bits in the device to 0xff
 */
void sst_chip_erase(void);


/**
 * Clears BP2, BP1 and BP0
 */
void sst_clear_write_protection(void);


/**
 * Programs consecutive addresses of 2 bytes of data into
 * the device : 1st data byte will be programmed into the initial
 * address [A23-A1] and with A0 = 0
 * The 2nd data byte will be programmed into the initial
 * address [A23-A1] and with A0 = 1
 * This is used to start the AAI process, it should be followed by Auto_Add_IncB
 * This assumes the address being programmed is already erased and not block protected
 * With the AAI program, data count has to be 2 bytes multiple and address 16bits aligned
 * To allow any case of programmation byte program is used to complement cases
 *    
 *   Starting address        Byte count      Action
 *   EVEN                    EVEN            AAI Prog
 *   ODD                     EVEN            1st byte Prog + AAI Prog + last byte Prog
 *   EVEN                    ODD             AAI Prog + last byte Prog
 *   ODD                     ODD             1st byte Prog + AAI Prog
 * @param buf buffer with the data to write
 * @param addr address to write to
 * @param len how many bytes to write
 */
void sst_write(const uint8_t* buf, uint32_t addr, uint16_t len);


#endif // __SST25VF032B_H__
