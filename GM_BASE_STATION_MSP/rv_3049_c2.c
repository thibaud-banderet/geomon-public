/***********************************************************************************
Author      :     Michel Demierre
Date        :     07.08.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     rv_3049_c2.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     RTC RV-3049-C2

Project     :     GEOMON

Copyright   :     Motilis Medica SA
************************************************************************************/

#include "rv_3049_c2.h"

#include "project.h"
#include "rv_3049_c2_pin_definition.h"
#include "util.h"

#include <io430.h>
#include <stdbool.h>


// Register address (first byte transmitted is the Command Byte, which includes address) :
#define WRITE_Control_1         0x00
#define READ_Control_1          0x80
#define WRITE_Control_INT       0x01
#define READ_Control_INT        0x81
#define WRITE_Control_INT_Flag  0x02
#define READ_Control_INT_Flag   0x82
#define WRITE_Control_Status    0x03
#define READ_Control_Status     0x83
#define WRITE_Control_Reset     0x04
#define READ_Control_Reset      0x84

#define WRITE_CLOCK             0x08
#define READ_CLOCK              0x88      // SECONDS -> MINUTES -> HOURS -> DAYS -> Weekdays -> MONTHS -> YEARS
#define WRITE_ALARM             0x10
#define READ_ALARM              0x90      // SECONDS -> MINUTES -> HOURS -> DAYS -> Weekdays -> MONTHS -> YEARS
#define WRITE_TIMER             0x18
#define READ_TIMER              0x98      //Timer, with 32 Hz clock , Timer Low byte -> Timer High byte   

#define READ_TEMPERATURE        0xA0

#define WRITE_EEPROM_USER       0x28
#define READ_EEPROM_USER        0xA8

#define WRITE_EEPROM_CONTROL    0x30
#define READ_EEPROM_CONTROL     0xB0

#define WRITE_RAM               0x38
#define READ_RAM                0xB8

/////////////////////////
// CONTROL1 parameters //
/////////////////////////
#define CTRL1_MAP_nINT_ON_CLKOUT     (0 << 7)
#define CTRL1_MAP_CLKOUT_ON_CLKOUT   (1 << 7)
#define CTRL1_TIMER_32HZ             (0 << 5)
#define CTRL1_TIMER_8HZ              (1 << 5)
#define CTRL1_TIMER_1HZ              (2 << 5)
#define CTRL1_TIMER_0_5HZ            (3 << 5)
#define CTRL1_SELF_RECOVERY_ENABLE   (1 << 4)
#define CTRL1_SELF_RECOVERY_DISABLE  (0 << 4)
#define CTRL1_EEPROM_REFRESH_ENABLE  (1 << 3)
#define CTRL1_EEPROM_REFRESH_DISABLE (0 << 3)
#define CTRL1_TIMER_AUTORELOAD_ON    (1 << 2)
#define CTRL1_TIMER_AUTORELOAD_OFF   (0 << 2)
#define CTRL1_TIMER_ENABLE           (1 << 1)
#define CTRL1_TIMER_DISABLE          (0 << 1)
#define CTRL1_WATCH_ENABLE           (1 << 0)
#define CTRL1_WATCH_DISABLE          (0 << 0)

////////////////////////////
// CONTROL_INT parameters //
////////////////////////////
#define CTRL_INT_SELF_RECOVERY_ENABLE  (1 << 4)
#define CTRL_INT_SELF_RECOVERY_DISABLE (0 << 4)
#define CTRL_INT_LOW_VOLTAGE2_ENABLE   (1 << 3)
#define CTRL_INT_LOW_VOLTAGE2_DISABLE  (0 << 3)
#define CTRL_INT_LOW_VOLTAGE1_ENABLE   (1 << 2)
#define CTRL_INT_LOW_VOLTAGE1_DISABLE  (0 << 2)
#define CTRL_INT_TIMER_ENABLE          (1 << 1)
#define CTRL_INT_TIMER_DISABLE         (0 << 1)
#define CTRL_INT_ALARM_ENABLE          (1 << 0)
#define CTRL_INT_ALARM_DISABLE         (0 << 0)

/////////////////////////////
// CONTROL_FLAG parameters //
/////////////////////////////
#define CTRL_FLAG_SELF_RECOVERY_SET  (1 << 4)
#define CTRL_FLAG_SELF_RECOVERY_CLR  (0 << 4)
#define CTRL_FLAG_LOW_VOLTAGE2_SET   (1 << 3)
#define CTRL_FLAG_LOW_VOLTAGE2_CLR   (0 << 3)
#define CTRL_FLAG_LOW_VOLTAGE1_SET   (1 << 2)
#define CTRL_FLAG_LOW_VOLTAGE1_CLR   (0 << 2)
#define CTRL_FLAG_TIMER_SET          (1 << 1)
#define CTRL_FLAG_TIMER_CLR          (0 << 1)
#define CTRL_FLAG_ALARM_SET          (1 << 0)
#define CTRL_FLAG_ALARM_CLR          (0 << 0)

// Commands
#define EEPROM_CONTROL          0x10    // Enables 1.5 kOhms trickle charge resistor, CLKOUT directly from XT, no thermometer
#define CONTROL_RESET           0x10    // Software reset
#define CONTROL_STATUS          0x00    // clear SR and PON flags
#define CONTROL_1_SELF_RECOVERY 0x19    // 0b00011001 Enable self recovery, Enable EEPROM refresh, Disable countdown, Enable Watch
#define CONTROL_INT_FLAG        0x00    // Clear all flags

#define CONTROL_1_STOP_TIMER   (CTRL1_MAP_CLKOUT_ON_CLKOUT + CTRL1_TIMER_0_5HZ + CTRL1_SELF_RECOVERY_ENABLE + CTRL1_EEPROM_REFRESH_ENABLE + CTRL1_TIMER_AUTORELOAD_OFF + CTRL1_TIMER_DISABLE + CTRL1_WATCH_ENABLE)
#define CONTROL_1_START_TIMER  (CTRL1_MAP_CLKOUT_ON_CLKOUT + CTRL1_TIMER_0_5HZ + CTRL1_SELF_RECOVERY_ENABLE + CTRL1_EEPROM_REFRESH_ENABLE + CTRL1_TIMER_AUTORELOAD_ON + CTRL1_TIMER_ENABLE + CTRL1_WATCH_ENABLE)


static rtc_callback_t softTimer1Callback;
static rtc_callback_t softTimer2Callback;

static uint16_t softTimer1Minute;
static uint16_t softTimer2Minute;

static volatile uint16_t softTimerMinute;


static uint8_t command_to_rtc(uint8_t byte) {
  TXBUF = byte;
  __delay_cycles(0);
  while (!(RXIFG_TEST));
  return RXBUF;
}


void rtc_port_init(void) {
  CLR_RTC_CS_OUT();   // Deselect RTC

  SET_RTC_CS_DIR();
  SET_RTC_MOSI_DIR();
  CLR_RTC_MISO_DIR();
  SET_RTC_SCLK_DIR();
  
  SET_RTC_MOSI_SEL(); // SPI special functions 
  SET_RTC_MISO_SEL();
  SET_RTC_SCLK_SEL();
  
  CLR_RTC_nINT_DIR();
  SET_RTC_nINT_OUT(); // Choose pull-up
  SET_RTC_nINT_REN(); // Activates pull resistor
}


// Write and read Data in user ram to test communication
static bool test_comm(void) {
  uint8_t writeData[3] = {0xA1, 0xA2, 0xA3};
  uint8_t readData[3];
    
  // Write 3 bytes in User RAM
  SET_RTC_CS_OUT();
  command_to_rtc(WRITE_RAM);
  command_to_rtc(writeData[0]);
  command_to_rtc(writeData[1]);
  command_to_rtc(writeData[2]);  
  CLR_RTC_CS_OUT();
 
  WAIT_US(1);
  
  // Read 3 bytes in User RAM and compare
  SET_RTC_CS_OUT();
  command_to_rtc(READ_RAM);
  readData[0] = command_to_rtc(0x00);
  readData[1] = command_to_rtc(0x00);
  readData[2] = command_to_rtc(0x00);
  CLR_RTC_CS_OUT();  
  
  if ((readData[0] == writeData[0]) && 
      (readData[1] == writeData[1]) && 
      (readData[2] == writeData[2])) {
    SET_RTC_CS_OUT();
    command_to_rtc(WRITE_RAM);
    command_to_rtc(0x00);
    command_to_rtc(0x00);
    command_to_rtc(0x00);  
    CLR_RTC_CS_OUT();
    
    return true;
  }
  return false;
}


static void rtc_start_minute_timer(void) {
  uint16_t timer;
  
  softTimerMinute = 0;
  timer = 30 - 1; // Timer is configured at 0.5Hz
    
  // Stop any previous timer
  SET_RTC_CS_OUT();    // CE device 
  command_to_rtc(WRITE_Control_1);
  command_to_rtc(CONTROL_1_STOP_TIMER);
  CLR_RTC_CS_OUT();
  
  WAIT_US(1);
  
  rtc_clear_int_flags();  

  // Configure timer interrupt
  SET_RTC_CS_OUT();    // CE device 
  command_to_rtc(WRITE_Control_INT);
  command_to_rtc(CTRL_INT_TIMER_ENABLE);
  CLR_RTC_CS_OUT(); 
  
  WAIT_US(1);  
  
  // Write timer
  SET_RTC_CS_OUT();    // CE device 
  command_to_rtc(WRITE_TIMER);
  command_to_rtc(timer);        // LSB
  command_to_rtc(timer >> 8);   // MSB
  CLR_RTC_CS_OUT();    
  
  WAIT_US(1);  
   
  // Start timer
  SET_RTC_CS_OUT();    // CE device 
  command_to_rtc(WRITE_Control_1);
  command_to_rtc(CONTROL_1_START_TIMER);
  CLR_RTC_CS_OUT();  

  // Wait for interruption
  SET_RTC_nINT_IES(); // Falling Edge
  CLR_RTC_nINT_IFG();
  SET_RTC_nINT_IE();
}


uint8_t rtc_init(void) {
  uint8_t error = 0;
  
  //SPI
  /*
  RTC RV-3049-C2
  Data are sampled on the rising edge of the SCL clock and internally transferred on the falling edge of the SCL
  clock. In idle mode, SCL shall be LOW.
  */
  /*
  CPOL = 0
  CPHA = 0
  For CPHA = 0, data are read on the clock's rising edge (low->high transition) and data are changed on a falling edge (high->low clock transition).
  For CPHA = 1, data are read on the clock's falling edge and data are changed on a rising edge
  
  MSP430, which uses the name UCCKPL instead of CPOL, and its UCCKPH is the inverse of CPHA ->
  UCCKPL = 0
  UCCKPH = 1
  */
  // SPI init
  // MSP430 : USCI, UCKPH and UCKPL should be set low
  // MSB (bit and byte) is transmitted first.
  CTL1 = UCSWRST;
  #pragma diag_suppress=Pa089 // Warning[Pa089]: enumerated type mixed with another enumerated type  
  CTL0 = UCMSB | UCMST | UCSYNC | UCCKPH; // SPI, Master, 8-bit, MSB first, UCCKPH = 1
  #pragma diag_default=Pa089
  
  CTL1 |= SPI_CLOCK_SEL; 
  BR0 = 0x32; // SMCLK/50 = 160 kHz //XXXXXXX
  BR1 = 0x00;
  CTL1 &= ~UCSWRST;

  /*
  PON flag = 0
  SysR is set // system reset
  SR flag = 0
  CLK output = 0
  TIMER = 1
  Timer auto-reload = 1
  timer valeur n - 1
  */  
 
  
  /* 
  A Software Reset can be initiated when the System-Reset command SysR is set (bit 4 in Register Control_Reset).
  If a System-Reset is executed, the SR Flag (bit 4 in Register Control_Status) is set, needs to be cleared by writing 0.
  It is generally recommended to make a System Reset by Software after power-up.
  After the Reset is executed and registers are loaded with the Register Reset Values, PON is set
  (bit 5 in Register Control-Status), it needs to be cleared by writing 0.  
  Once the supply voltage reaches the oscillator start-up voltage, the oscillator-circuitry starts the
  32.768kHz tuning-fork Crystal typically within 500 ms.
  If the Thermometer is enabled by ThE = 1 (bit 1 in register EEPROM_Control), the temperature is
  measured and the frequency compensation value for time correction is calculated.
  The RV-3049-C2 becomes fully functional, the correct Time / Date informations need to be loaded into
  the corresponding registers and bit 5 PON in Register Control-Status needs to be cleared by writing 0.
  */
  WAIT_MS(10);
    
  ASSERT(test_comm(), 0x94);
    
  // Software system reset
  SET_RTC_CS_OUT();    // CE device
  command_to_rtc(WRITE_Control_Reset);
  command_to_rtc(CONTROL_RESET);
  CLR_RTC_CS_OUT(); 

  WAIT_MS(10);
  
  // Clear PON and SR
  SET_RTC_CS_OUT();    // CE device 
  command_to_rtc(WRITE_Control_Status);
  command_to_rtc(CONTROL_STATUS);
  CLR_RTC_CS_OUT();
 
  WAIT_US(1);  

  // Clear SRF flag  
  SET_RTC_CS_OUT();    // CE device 
  command_to_rtc(WRITE_Control_INT_Flag);
  command_to_rtc(CONTROL_INT_FLAG);   
  CLR_RTC_CS_OUT(); 

  WAIT_US(1);  
  
  // Self-Recovery System Reset (default value) + Watch Enable
  SET_RTC_CS_OUT();    // CE device 
  command_to_rtc(WRITE_Control_1);
  command_to_rtc(CONTROL_1_SELF_RECOVERY);
  CLR_RTC_CS_OUT(); 
  
  WAIT_US(1);  
  
  // Enables 1.5 kOhms trickle charge resistor
  SET_RTC_CS_OUT();    // CE device 
  command_to_rtc(WRITE_EEPROM_CONTROL);
  command_to_rtc(EEPROM_CONTROL);
  CLR_RTC_CS_OUT(); 
   
  rtc_start_minute_timer();
  
  return error;
}


void rtc_clear_int_flags(void) {
  // Clear all flags
  SET_RTC_CS_OUT();    // CE device 
  command_to_rtc(WRITE_Control_INT_Flag);
  command_to_rtc(0);
  CLR_RTC_CS_OUT();
}


// Called by interrupts.c
void rtc_nint_isr(void) {
  rtc_callback_t callback;
  
  rtc_clear_int_flags();
        
  softTimerMinute++;
  if (softTimer1Callback && (softTimerMinute == softTimer1Minute)) {
    callback = softTimer1Callback;
    softTimer1Callback = 0;
    callback();    
  }
  
  if (softTimer2Callback && (softTimerMinute == softTimer2Minute)) {
    callback = softTimer2Callback;
    softTimer2Callback = 0;
    callback();    
  }
}


void rtc_set_soft_timer1(uint16_t timeoutMinute, rtc_callback_t callback) {
  softTimer1Callback = callback;
  softTimer1Minute = softTimerMinute + timeoutMinute;
}


void rtc_set_soft_timer2(uint16_t timeoutMinute, rtc_callback_t callback) {
  softTimer2Callback = callback;
  softTimer2Minute = softTimerMinute + timeoutMinute;
}


void rtc_clr_soft_timer2(void) {
 softTimer2Callback = 0;
}
