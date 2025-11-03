/***********************************************************************************
Author      :     Banderet Thibaud
Date        :     19.11.2024
Filename    :     mx25l25645g.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     MX25 memory chip

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#include "mx25l25645g.h"

#include "ext_flash.h"
#include "flash_pin_definition.h"
#include "util.h"

#include <io430.h>


static uint8_t mx25_read_status_register(void) {
  CLR_FLASH_nCS_OUT();
  spi_send_byte(FLASH_READ_STATUS_REG);
  uint8_t res = spi_send_byte(FLASH_NOP);
  SET_FLASH_nCS_OUT();
  return res;
}


void mx25_read(uint8_t* buf, uint32_t addr, uint16_t len) {
  // Make sure no write is going on
  uint8_t current = mx25_read_status_register();
  while(current != 0) {
    current = mx25_read_status_register();
  }

  if (len) {
    CLR_FLASH_nCS_OUT();
    spi_send_byte(FLASH_READ);
    spi_send_byte((addr & 0xff000000) >> 24);
    spi_send_byte((addr & 0x00ff0000) >> 16);
    spi_send_byte((addr & 0x0000ff00) >> 8);
    spi_send_byte((addr & 0x000000ff));
    while(len-- > 0) {
      *buf++ = spi_send_byte(FLASH_NOP);
    }
    SET_FLASH_nCS_OUT();
  }
}


static void mx25_write_enable(void) {
  CLR_FLASH_nCS_OUT();
  spi_send_byte(FLASH_WRITE_ENABLE);
  SET_FLASH_nCS_OUT();  
}


static void mx25_page_program(const uint8_t* buf, uint32_t addr, uint16_t len) {
  if (len) {
    // Make sure no write is going on
    uint8_t current = mx25_read_status_register();
    while(current != 0) {
      current = mx25_read_status_register();
    }

    mx25_write_enable();
 
    CLR_FLASH_nCS_OUT();
    spi_send_byte(FLASH_PROGRAM);
    spi_send_byte((addr & 0xff000000) >> 24);
    spi_send_byte((addr & 0x00ff0000) >> 16);
    spi_send_byte((addr & 0x0000ff00) >> 8);
    spi_send_byte((addr & 0x000000ff));

    for (uint16_t i = 0; i < len; i++) {
      spi_send_byte(buf[i]);
    }
    SET_FLASH_nCS_OUT();
  }
}


void mx25_clear_write_protection(void) {
  // Make sure no write is going on
  uint8_t current = mx25_read_status_register();
  while(current != 0) {
    current = mx25_read_status_register();
  }

  mx25_write_enable();
  current = mx25_read_status_register();
  while(current & 2 == 0) {
    mx25_write_enable();
    current = mx25_read_status_register();
  }
  current &= 3; // =0b00000011 // Clear the SRWD, QE and BP0-BP3 bits

  CLR_FLASH_nCS_OUT();
  spi_send_byte(FLASH_WRITE_STATUS_REG);
  spi_send_byte(current);
  SET_FLASH_nCS_OUT();
}


void mx25_enable_4_byte_address(void) {
  // Make sure no write is going on
  uint8_t current = mx25_read_status_register();
  while(current != 0) {
    current = mx25_read_status_register();
  }

  CLR_FLASH_nCS_OUT();
  spi_send_byte(MX25_ENABLE_4_BYTE);
  SET_FLASH_nCS_OUT();
}


void mx25_chip_erase(void) {
  // Make sure no write is going on
  uint8_t current = mx25_read_status_register();
  while(current != 0) {
    current = mx25_read_status_register();
  }

  mx25_write_enable();
  current = mx25_read_status_register();
  while(current & 2 == 0) {
    mx25_write_enable();
    current = mx25_read_status_register();
  }
 
  CLR_FLASH_nCS_OUT();
  spi_send_byte(FLASH_CHIP_ERASE);
  SET_FLASH_nCS_OUT();
}


void mx25_write(const uint8_t* buf, uint32_t addr, uint16_t len) {
  uint8_t pageOffset = addr & 0x000000ff;
  while (len > 0) {
    uint16_t writeCount = MIN(MX25_PAGE_SIZE - pageOffset, len);
    mx25_page_program(buf, addr, writeCount);
    len -= writeCount;
    addr += writeCount;
    buf += writeCount;
    pageOffset = 0;
  }
}