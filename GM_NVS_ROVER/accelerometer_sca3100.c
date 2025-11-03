/***********************************************************************************
Author      :     Michel Demierre and Fabrice Steffen
Date        :     1.06.2011
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     accelerometer_sca3100.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     3D Accelerometer SCA3100 (3D compass : MICROMAG3)

Project     :     UGPS2WELL

Copyright   :     HEIG-VD MIS-DC
************************************************************************************/
/*
  0x01 CTRL Control :
    6 PORST 1 means reset state.  This bit can not be set by SPI but it can be reset to 0 by writing a 0 over the SPI.
    5 PDOW Set chip to power down mode
    4 SLEEP Set chip to sleep mode.
    3 ST Set chip to self-test mode. Start continuous self-test calculation (STC).
    2 RW MST Memory self-test function is activated, when user sets bit to 1. This bit is reset to 0 when test is over. During memory self test, SPI access is prevented for 85us. Test is done automatically during start-up. Set other bits to zero
    1 ST_CFG Self-test configuration. Start gravitation based start-up self-test calculation (STS). This bit is set to 0 when test is over. duration=50ms
    0 MISO 0 = Set MISO line to normal state (0= High impedance state between SPI transfers, data out state during transfers, 1 = Set MISO like to a continuous high impedance)

  0x02 STATUS Status :
    2 ATEST Analog test mode status (1 : Test mode is active, 0 : Test mode is not active)
    1 CSMERR EEPROM Checksum Error. ST bit of SPI frame is also set if CSMERR is set.
    0 FRME SPI frame error. Bit is reset, when next correct SPI frame is received.

  0x16 INT_STATUS :
    6 SAT Saturation status of output data (1 : Over range detected, one or 2-3 of xyz axis is saturated, 0 : Data in range)
         // it has to be acknowledged in start-up sequence or after SW reset or after PORST stage.
    5 STS Status of gravitation based start-up self test (1 : Failure, 0 : No failure).
    4 STC Status of continuous self test (1 : Failure, 0 : No failure)

  0x3 Reset Register (RESET) :
    Writing 0C'hex, 05'hex, 0F'hex in this order resets component.

  0x0 Revision ID (REVID) :
    ASIC revision identification number, each ASIC version has different REVID-number.

  0x27 Component ID (ID) :
    Component identification number (unique identification number)

  Commands :
    First byte :
    - A5:A0 Register address
    - RB/W Read/Write selection, '0'=read
    - aPAR Odd parity for bits A5:A0, RB/W
    Second byte :
    - DI7:DI0 Input data for data write

  Values from SCA3100 :
  2's complement format
  1g=0x384 (900), FS=0x7FF (2047). Bits 0,1 not defined  ->  >>2 to obtain value (is ok for MSB?)
  Read always MSB prior to LSB !
*/

#include "accelerometer_sca3100.h"

#include "accelerometer_sca3100_pin_definition.h"
#include "io.h"
#include "project.h"
#include "util.h"

#include <stdbool.h>
#include <io430.h>


//Errors
#define ERROR_SAT          0x03   // 00000011
#define ERROR_ST           0x05   // 00000101
#define ERROR_PORST        0x09   // 00001001
#define ERROR_FRME         0x11   // 00010001
#define ERROR_PARITY       0x21   // 00100001
#define ERROR_FIXED_BITS   0x41   // 01000001
#define ERROR_ST_CFG       0x81   // 10000001

#define AXIS_X       0x00
#define AXIS_Y       0x01
#define AXIS_Z       0x02

// Registers bits :
// INT_STATUS
#define   STS                     5
#define   STC                     4
#define   SAT                     6

// CTRL :
#define   PORST                   6
#define   PDOW                    5
#define   SLEEP                   4
#define   ST                      3
#define   MST                     2
#define   ST_CFG                  1
#define   MISO                    0

// STATUS
#define   ATEST                   2
#define   CSMERR                  1
#define   FRME                    0

// MISO
#define   MISO_FRME                14
#define   MISO_PORST               13
#define   MISO_ST                  12
#define   MISO_SAT                 11
#define   MISO_LOW                 10   // always 0
#define   MISO_HIGH                9    // always 1
#define   MISO_DPAR                8    // parity
#define   DO7                      7
#define   DO6                      6
#define   DO5                      5
#define   DO4                      4
#define   DO3                      3
#define   DO2                      2
#define   DO1                      1
#define   DO0                      0

// COMMANDS :
#define SCA3100_READ_Z_MSB        0x25    // 00100101
#define SCA3100_READ_Y_MSB        0x1C    // 00011100
#define SCA3100_READ_X_MSB        0x15    // 00010101
#define SCA3100_READ_Z_LSB        0x20    // 00100000
#define SCA3100_READ_Y_LSB        0x19    // 00011001
#define SCA3100_READ_X_LSB        0x10    // 00010000
#define SCA3100_TEMP_MSB          0x4C    // 01001100
#define SCA3100_TEMP_LSB          0x49    // 01001001

#define SCA3100_WRITE_CTRL        0x07    // 00000111
#define SCA3100_DATA_CLR_PORST    0x00    // 00000000
#define SCA3100_DATA_POWERDOWN    0x20    // 00100000
#define SCA3100_DATA_STC          0x08    // 00001000    //Continuous self-test
#define SCA3100_DATA_MEMORY_TEST  0x04    // 00000100
#define SCA3100_DATA_STS          0x02    // 00000010    //Start-up self-test
#define SCA3100_DATA_STS_STC      0x0A    // 00001010    //Start-up + continous self-test

#define SCA3100_READ_CTRL         0x04    // 00000100
#define SCA3100_READ_STATUS       0x08    // 00001000

#define SCA3100_READ_INT_STATUS   0x58    // 01011000

#define SCA3100_READ_REVID        0x01    // 00000001
#define SCA3100_READ_ID           0x9D    // 10011101

#define SCA3100_RESET             0x0E    // 00001110
#define SCA3100_DATA_0xC          0x0C    // 00001100
#define SCA3100_DATA_0x5          0x05    // 00000101
#define SCA3100_DATA_0xF          0x0F    // 00001111

#define SCA3100_DUMMY_BYTES       0x00    // 00000000

#define ST_CFG_LOOPMAX     0x50     // about 500ms for timeout during ST_CFG test

/*
  !!! Modif from previous hardware UGPS2 : Accero an compass SPI_A0 -> SPI_B1 !!!
  Note that FRAM FM25V10 and DSS AD9833 also uses the same SPI Bus

  CS_COMPASS (P1.7), RST_COMPASS (P1.5), DRDY_COMPASS (P1.6)
*/

static bool poweredUp = false;


static uint16_t command_to_sca3100_spi_wait_finish(const uint8_t byte1,const uint8_t byte2) {
  uint16_t result;
  CLR_SCA3100_nCS_OUT();        // select

  TXBUF = byte1;
  while (!(RXIFG_TEST));
  result = RXBUF<<8;
  
  TXBUF = byte2;
  while (!(RXIFG_TEST));  
  result |= RXBUF;
  
  SET_SCA3100_nCS_OUT();        // deselect
  return result;
}


static uint8_t parity_data(uint16_t data) {              // 1 if parity error
  return (!(((data >> DO7) ^ (data >> DO6) ^ (data >> DO5) ^ (data >> DO4) ^ (data >> DO3) ^ (data >> DO2) ^ (data >> DO1) ^ (data >> DO0) ^ (data >> MISO_DPAR))) & 0x01);
}


void sca3100_read_acceleration(vector16_t* pAcceleration) {
  int16_t data16;
  int16_t value16;

  pAcceleration->x = 0;
  pAcceleration->y = 0;
  pAcceleration->z = 0;

  // X axis
  data16 = command_to_sca3100_spi_wait_finish(SCA3100_READ_X_MSB, SCA3100_DUMMY_BYTES);
  value16 = data16 << 8;
  data16 = command_to_sca3100_spi_wait_finish(SCA3100_READ_X_LSB, SCA3100_DUMMY_BYTES);
  value16 = value16 | (data16 & 0x00FF);
  value16 = value16 >> 2;
  pAcceleration->x = value16;

  // Y axis
  data16 = command_to_sca3100_spi_wait_finish(SCA3100_READ_Y_MSB, SCA3100_DUMMY_BYTES);
  value16 = data16 << 8;
  data16 = command_to_sca3100_spi_wait_finish(SCA3100_READ_Y_LSB, SCA3100_DUMMY_BYTES);
  value16 = value16 | (data16 & 0x00FF);
  value16 = value16 >> 2;
  pAcceleration->y = value16;

  // Z axis
  data16 = command_to_sca3100_spi_wait_finish(SCA3100_READ_Z_MSB, SCA3100_DUMMY_BYTES);
  value16 = data16 << 8;
  data16 = command_to_sca3100_spi_wait_finish(SCA3100_READ_Z_LSB, SCA3100_DUMMY_BYTES);
  value16 = value16 | (data16 & 0x00FF);
  value16 = value16 >> 2;
  pAcceleration->z = value16;
}


static void port_init(void) {
  // No Pull resistor       
  CLR_SCA3100_nCS_REN();    
  CLR_SCA3100_MOSI_REN();   
  CLR_SCA3100_MISO_REN();   
  CLR_SCA3100_SCLK_REN();   
                            
  // Output state           
  CLR_SCA3100_nCS_OUT();    
  CLR_SCA3100_MOSI_OUT();   
  CLR_SCA3100_MISO_OUT();   
  CLR_SCA3100_SCLK_OUT();   
                            
  // Function               
  CLR_SCA3100_nCS_SEL();    
  SET_SCA3100_MOSI_SEL();   
  SET_SCA3100_MISO_SEL();   
  SET_SCA3100_SCLK_SEL();   
                            
  // Direction              
  SET_SCA3100_nCS_DIR();    
  SET_SCA3100_MOSI_DIR();   
  CLR_SCA3100_MISO_DIR();   
  SET_SCA3100_SCLK_DIR();   
}


// Set all in input with pull-up => Power supply can be removed
static void port_uninit(void) {
  // Input                
  CLR_SCA3100_nCS_DIR();  
  CLR_SCA3100_MOSI_DIR(); 
  CLR_SCA3100_MISO_DIR(); 
  CLR_SCA3100_SCLK_DIR(); 
                          
  // GPIO                 
  CLR_SCA3100_nCS_SEL();  
  CLR_SCA3100_MOSI_SEL(); 
  CLR_SCA3100_MISO_SEL(); 
  CLR_SCA3100_SCLK_SEL(); 
                          
  // Pull-down            
  CLR_SCA3100_nCS_OUT();  
  CLR_SCA3100_MOSI_OUT(); 
  CLR_SCA3100_MISO_OUT(); 
  CLR_SCA3100_SCLK_OUT(); 
                          
  // Pull resistor        
  SET_SCA3100_nCS_REN();  
  SET_SCA3100_MOSI_REN(); 
  SET_SCA3100_MISO_REN(); 
  SET_SCA3100_SCLK_REN(); 
}


static uint8_t init(void) {
  uint8_t nbrLoop = 0;
  uint8_t error = 0;
  int16_t data;

  ASSERT((poweredUp), 0x80);
  
  //SPI
  /*
    Each transmission starts with a falling edge on CSB and ends with the rising edge. During the
    transmission, commands and data are controlled by SCK and CSB according to the following rules:
    - commands and data are shifted MSB first LSB last
    - each output data/status-bits are shifted out on the falling edge of SCK (MISO line)
    - each bit is sampled on the rising edge of SCK (MOSI line)
    SCK Frequency max 8MHz

  shifted out on the falling edge of SCK, default level: SCK=0 -> UCKPH=1,UCKPL=0
    MSB (bit and byte) is transmitted first.
  */
  CTL1 |= UCSWRST;                         // Initialize USCI state machine
  #pragma diag_suppress=Pa089 // Warning[Pa089]: enumerated type mixed with another enumerated type
  CTL0 = UCCKPH + UCMSB + UCMST + UCSYNC;  // SPI, Master, 8-bit, MSB first, UCCKPH=1
  #pragma diag_default=Pa089   

#ifdef SMCLK_EQUALS_MCLK_DIV_8   
  // SMCLK = MCLK / 8 = 1MHz
  #if MCLK == 8000000
  #else
  #warning Adapt code to other MCLK
  #endif  
#else
  #warning Adapt code to other division
#endif  
    
  CTL1 = SPI_CLOCK_SEL;                    // Clock source
  BR0 = 1;                                 // BRCLK = SMCLK = 1MHz
  BR1 = 0;
  CTL1 &= ~UCSWRST;                        // Initialize USCI state machine

  //__delay_cycles(560000);    //Wait 35ms
  WAIT_MS(35);

  data = command_to_sca3100_spi_wait_finish(SCA3100_READ_INT_STATUS, SCA3100_DUMMY_BYTES);
  error = 0;
  if (!(data & (1 << MISO_HIGH)))      error |= ERROR_FIXED_BITS;
  if (data & (1 << MISO_LOW))          error |= ERROR_FIXED_BITS;
  if (data & (1 << MISO_ST))           error |= ERROR_ST;
  data = command_to_sca3100_spi_wait_finish(SCA3100_WRITE_CTRL, SCA3100_DATA_STS_STC); // Continuous + start-up self-test
  if (!(data & (1 << MISO_HIGH)))      error |= ERROR_FIXED_BITS;
  if (data & (1 << MISO_LOW))          error |= ERROR_FIXED_BITS;
  if (data & (1 << MISO_FRME))         error |= ERROR_FRME;      // Frame error for previous frame
  if (data & (1 << MISO_ST))        error |= ERROR_ST;
  if (data & (1 << MISO_SAT))          error |= ERROR_SAT;
  //__delay_cycles(162400);    //Wait 10ms
  WAIT_MS(10);
  
  do {
    data = command_to_sca3100_spi_wait_finish(SCA3100_READ_CTRL,SCA3100_DUMMY_BYTES);
    // test SRC is on
    if (data & (1 << ST_CFG)) {
      //__delay_cycles(162400);    //Wait 10ms
      WAIT_MS(10);
      nbrLoop++;
      if (nbrLoop == ST_CFG_LOOPMAX) {
        error |= ERROR_ST_CFG;
      } 
    }

//} while ((data && (1 << ST_CFG)) && (nbrLoop < ST_CFG_LOOPMAX));    // Test is self-test is finished
  } while (data & (1 << ST_CFG));

  if (!(data & (1 << ST)))           error |= ERROR_ST;
  if (data & (1 << ST_CFG))          error |= ERROR_ST_CFG;
  if (!(data & (1 << MISO_HIGH)))    error |= ERROR_FIXED_BITS;
  if (data & (1 << MISO_LOW))        error |= ERROR_FIXED_BITS;
  if (data & (1 << FRME))            error |= ERROR_FRME;      // Frame error for previous frame
  if (data & (1 << PORST))           error |= ERROR_PORST;
  if (!(data & (1 << ST)))           error |= ERROR_ST;
  if (data & (1 << SAT))             error |= ERROR_SAT;
  if (parity_data(data))          error |= ERROR_PARITY;

  return error;
}


static uint8_t sca3100_power_down(void) {
  uint8_t error = 0;
  if (poweredUp) {
    error |= command_to_sca3100_spi_wait_finish(SCA3100_WRITE_CTRL, SCA3100_DATA_POWERDOWN);
    poweredUp = 0;
  }
  port_uninit();
  return error;
}


static uint8_t sca3100_power_up(void) {
  uint8_t error = 0;
  port_init();
  poweredUp = 1;
  error |= init();
  return error;
}


// This also powers up the power supply
void accel_power_up(void) {
  // Change the Brown out detector value to 2.5V
  // On NVS rovers and older bases, turning on the 3V3 supply incurs a large voltage drop
  // to avoid browning out, we momentarily lower the threshold
  // We also lower the DCO as clocks cannot run at the typical speed with a lower voltage
  clock_set_dco_1_mhz();
  SVSCTL = 0x68; 
  ACCEL_SUPPLY_ON();
  WAIT_MS(10);
  SVSCTL = 0x98;
  clock_set_dco_8_mhz();
  sca3100_power_up();  
}


// This also powers down the power supply
void accel_power_down(void) {
  sca3100_power_down();
  ACCEL_SUPPLY_OFF();
}