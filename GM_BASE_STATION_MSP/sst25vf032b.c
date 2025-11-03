/***********************************************************************************
Author      :     Laurent Folladore
Date        :     09.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     sst25vf032b.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     SST memory chip

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#include "sst25vf032b.h"

#include "ext_flash.h"
#include "flash_pin_definition.h"
#include "util.h"

#include <io430.h>


void sst_read(uint8_t* buf, uint32_t addr, uint16_t len) {
  if (len) {
    CLR_FLASH_nCS_OUT();
    spi_send_byte(FLASH_READ);
    spi_send_byte((addr & 0xff0000) >> 16);
    spi_send_byte((addr & 0x00ff00) >> 8);
    spi_send_byte(addr & 0x0000ff);
    while(len-- > 0) {
      *buf++ = spi_send_byte(0);
    }
    SET_FLASH_nCS_OUT();
  }
}


static uint8_t sst_read_status_register(void) {
  CLR_FLASH_nCS_OUT();
  spi_send_byte(FLASH_READ_STATUS_REG);
  uint8_t res = spi_send_byte(0);
  SET_FLASH_nCS_OUT();
  return res;
}


static void sst_write_enable(void) {
  CLR_FLASH_nCS_OUT();
  spi_send_byte(FLASH_WRITE_ENABLE);
  SET_FLASH_nCS_OUT();  
}


static void sst_write_disable(void) {
  CLR_FLASH_nCS_OUT();
  spi_send_byte(FLASH_WRITE_DISABLE);
  SET_FLASH_nCS_OUT();  
}


static void sst_byte_program(uint8_t byte, uint32_t addr) {
  sst_write_enable();
 
  CLR_FLASH_nCS_OUT();
  spi_send_byte(FLASH_PROGRAM);
  spi_send_byte((addr & 0xff0000) >> 16);
  spi_send_byte((addr & 0x00ff00) >> 8);
  spi_send_byte(addr & 0x0000ff);
  spi_send_byte(byte);
  SET_FLASH_nCS_OUT();
  
  // Poll
  while((sst_read_status_register() & 0x01) == 1);  
  
  sst_write_disable();
}


void sst_clear_write_protection(void) {
  uint8_t temp = sst_read_status_register();
  temp &= 0xe3;
  sst_write_enable();
  CLR_FLASH_nCS_OUT();
  spi_send_byte(FLASH_WRITE_STATUS_REG);
  spi_send_byte(temp);
  SET_FLASH_nCS_OUT();
  sst_write_disable();
}


void sst_chip_erase(void) {
  sst_write_enable();
  
  CLR_FLASH_nCS_OUT();
  spi_send_byte(FLASH_CHIP_ERASE);
  SET_FLASH_nCS_OUT();
  
  // Poll
  while((sst_read_status_register() & 0x01) == 1);
  sst_write_disable();
}


// Waits until device is no longer busy for AAI mode.	
static void wait_busy_aai(void) {
  // Poll until not busy
  while ((sst_read_status_register() & 0x43) == 0x43);
}


static void sst_aai_soft_eow(const uint8_t* buf, uint32_t addr, uint16_t len) {
  uint16_t left = len;
  
  ASSERT((addr & 0x01) == 0, 0x95); // addr has to be EVEN
  ASSERT((len & 0x01) == 0, 0x96); // len has to be EVEN  
  
  sst_write_enable();
  CLR_FLASH_nCS_OUT();
  spi_send_byte(SST_AAI_WORD_PROGRAM);
  spi_send_byte((addr & 0xff0000) >> 16);
  spi_send_byte((addr & 0x00ff00) >> 8);
  spi_send_byte(addr & 0x0000ff);
  spi_send_byte(*buf++);	//D0
  spi_send_byte(*buf++);	//D1
  
  left -= 2;
  SET_FLASH_nCS_OUT();
  wait_busy_aai();
    
  while(left > 1) {
    CLR_FLASH_nCS_OUT();
    spi_send_byte(SST_AAI_WORD_PROGRAM);
    spi_send_byte(*buf++);	//D0
    spi_send_byte(*buf++);	//D1
    left -= 2;
    SET_FLASH_nCS_OUT();
    wait_busy_aai();
  }

  sst_write_disable();
}


void sst_write(const uint8_t* buf, uint32_t addr, uint16_t len) {
  uint16_t left = len;
  
  if (left == 0) {
    return;
  }
  
  // If addr is ODD, byte prog is used for 1st byte
  if (addr & 0x01) {
    sst_byte_program(*buf++, addr++);
    left--;
  }
  
  ASSERT((addr & 0x01) == 0, 0x97);
 
  if (left > 1) {
    uint16_t writeCount;
    // Write an EVEN count of bytes
    writeCount = left&0xFFFE;    
    sst_aai_soft_eow(buf, addr, writeCount);
    buf += writeCount;
    addr += writeCount;
    left -= writeCount;
  }
  
  if (left) {
    ASSERT(left == 1, 0x98);
    sst_byte_program(*buf, addr);
  }
}