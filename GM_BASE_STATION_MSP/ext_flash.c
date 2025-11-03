/***********************************************************************************
Author      :     Folladore Laurent
Date        :     22.10.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     ext_flash.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     External Flash

Project     :     GEOMON

Copyright   :     MIS-DC
************************************************************************************/

#include "ext_flash.h"

#include "flash_pin_definition.h"
#include "mx25l25645g.h"
#include "sst25vf032b.h"
#include "util.h"

#include <io430.h>


typedef struct {
  uint32_t size_bytes;
  void (*read)(uint8_t* buf, uint32_t addr, uint16_t len);
  void (*write)(const uint8_t* buf, uint32_t addr, uint16_t len);
  void (*chip_erase)(void);
} flash_t;


static uint32_t writeAddr;
static uint32_t readAddr;
static flash_t flash = {0};


uint8_t spi_send_byte(uint8_t byte) {
  while (!(IFG & TXIFG));
  TXBUF = byte;
  while (!(IFG & RXIFG));
  return RXBUF;
}


void flash_read_jedec_id(uint8_t* pId) {
  CLR_FLASH_nCS_OUT();
  spi_send_byte(FLASH_READ_JEDEC_ID);
  *pId++ = spi_send_byte(FLASH_NOP);
  *pId++ = spi_send_byte(FLASH_NOP);
  *pId = spi_send_byte(FLASH_NOP);
  SET_FLASH_nCS_OUT();
}


void ext_flash_dev(uint32_t writeAddrNew, uint32_t readAddrNew) {
  writeAddr = writeAddrNew;
  readAddr = readAddrNew;
}


void flash_pin_init(void) {
  // set output states
  SET_FLASH_nCS_OUT();
  SET_FLASH_SCLK_OUT()
  SET_FLASH_nHOLD_OUT();
  SET_FLASH_nWP_OUT();
  CLR_FLASH_MOSI_OUT();
  
  // set directions for outputs
  SET_FLASH_nCS_DIR();
  SET_FLASH_MOSI_DIR();
  SET_FLASH_SCLK_DIR();
  SET_FLASH_nHOLD_DIR();
  SET_FLASH_nWP_DIR();
  
  // set SPI mode
  SET_FLASH_MOSI_SEL();
  SET_FLASH_MISO_SEL();
  SET_FLASH_SCLK_SEL();
  
  CTL1 |= UCSWRST;                         // Initialize USCI state machine
  #pragma diag_suppress=Pa089              // Warning[Pa089]: enumerated type mixed with another enumerated type
  CTL0 = UCCKPL + UCMSB + UCMST + UCSYNC;  // SPI, Master, 8-bit, MSB first, UCCKPH = 0 UCCKPL = 1
  #pragma diag_default=Pa089
  
  CTL1 = UCSSEL_2;                         // SMCLK
  BR0 = 1;                                 // BRCLK = SMCLK/1
  BR1 = 0;                                 //
  CTL1 &= ~UCSWRST;                        // Initialize USCI state machine
  
  // Wait flash warm-up (10ms)
	WAIT_MS(10);
}


bool ext_flash_init(void) {
  uint8_t jedec[3];
  writeAddr = 0;
  readAddr = 0;
     
  flash_pin_init();
  flash_read_jedec_id(jedec);

  // JEDEC identifies MX25L25645G
  if ((jedec[0] == 0xC2) && (jedec[1] == 0x20) && (jedec[2] == 0x19)) {
    flash.size_bytes = MX25_FLASH_SIZE_BYTES;
    flash.read = mx25_read;
    flash.write = mx25_write;
    flash.chip_erase = mx25_chip_erase;
    mx25_clear_write_protection();
    mx25_enable_4_byte_address();
    return 1;
  } 
  // JEDEC identifies SST25VF032B 
  else if ((jedec[0] == 0xBF) && (jedec[1] == 0x25) && (jedec[2] == 0x4A)) {
    flash.size_bytes = SST_FLASH_SIZE_BYTES;
    flash.read = sst_read;
    flash.write = sst_write;
    flash.chip_erase = sst_chip_erase;
    sst_clear_write_protection();
    return 1;
  }
  else {
    return 0;
  }
}


void ext_flash_erase(void) {
  writeAddr = 0;
  readAddr = 0;  
  flash.chip_erase();
}


uint16_t ext_flash_read(uint8_t* data, uint16_t size) {
  uint16_t readCount;
  readCount = MIN(writeAddr - readAddr, size);
  flash.read(data, readAddr, readCount);
  readAddr += readCount;
  return readCount;  
}


uint16_t ext_flash_write(const uint8_t* data, uint16_t size) {
  uint16_t writeCount;
  writeCount = MIN(flash.size_bytes - writeAddr, size);
  
  flash.write(data, writeAddr, writeCount);
  
  writeAddr += writeCount;
  return writeCount;
}


uint32_t ext_flash_get_read_available(void) {
  return writeAddr - readAddr;
}


uint32_t ext_flash_get_write_available(void) {
  return flash.size_bytes - writeAddr;
}
