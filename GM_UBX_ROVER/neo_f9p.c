/***********************************************************************************
Author      :     Banderet Thibaud
Date        :     30.10.2024
Filename    :     neo_f9p.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     GPS ublox NEO-F9P
Reference   :     u-blox F9 HPG L1L5 1.40 Interface Description

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#include "neo_f9p.h"

#include "frame.h"
#include "io.h"
#include "neo_f9p_pin_definition.h"
#include "ubx_uart.h"
#include "project.h"
#include "timer.h"
#include "util.h"

#include <io430.h>
#include <string.h>


// Constellation IDs as per the UBX protocol
#define GPS 0
#define GALILEO 2
#define GLONASS 6
// How many satellites there are per constellation
#define N_SAT_GPS 32
#define N_SAT_GALILEO 30
#define N_SAT_GLONASS 24
// How many unique relevant types there are per constellation per ephemeris
#define N_TYPES_GPS 3
#define N_TYPES_GALILEO 4
#define N_TYPES_GLONASS 4
// How many RAWX messages to receive before resetting SFRBX received matrices to renew ephemerides
// This needs to be divisible by 3 so each constellation can be renewed at different times to avoid buffer overflows
#define EPHEMERIDES_VALIDITY_RAWX 120

#define UBX_START0_CHAR 0xb5
#define UBX_START1_CHAR 0x62

#define UBX_FRAME_NUMBER_MAX 65534            // Value 65535 is reserved at GM_BASE_STATION side for invalid/unused frame
#define UBX_RESPONSE_TIMEOUT_MS 1000
#define UBX_POWER_UP_TIME_MS 1500             // No given value by the datasheet, testing shows 1.5s is enough
#define UBX_GNSS_SUBSYSTEM_RESET_TIME_MS 500  // Keys from the CFG-SIGNAL family trigger a GNSS subsystem reset, which needs 0.5s of waiting after receiving the ack


typedef enum {
  UBX_WAIT_START0_CHAR,
  UBX_WAIT_START1_CHAR,
  UBX_WAIT_LENGTH,
  UBX_NEW_FRAGMENT,
  UBX_WAIT_END_OF_FRAME
} ubx_frame_state_t;


typedef struct {
  uint8_t index;
  uint8_t fragment;
  ubx_frame_state_t state;
  uint16_t length;
  uint16_t number;
  uint16_t session;
} ubx_frame_t;

static uint8_t postFilterBuffer[UBX_POST_FILTER_BUFFER_SIZE] = {0};
static uint16_t postFilterBufferReadIndex = 0;
static uint16_t postFilterBufferWriteIndex = 0;
static uint16_t postFilterBufferFillCount = 0;

static uint8_t receivedRawX = 0;
static uint8_t receivedSfrbxGps[N_SAT_GPS] = {0};
static uint8_t receivedSfrbxGalileo[N_SAT_GALILEO] = {0};
static uint8_t receivedSfrbxGlonass[N_SAT_GLONASS] = {0};
static ubx_frame_t ubxFrame = {0};

static uint8_t ubxRequest0[] = {
  0xb5, 0x62, 0x06, 0x8a, 0x46, 0x00, 0x00, 0x01, 0x00, 0x00,   // UBX-CFG-VALSET : Sets the following CFG keys to their values, values are reset on reset :
  0x01, 0x00, 0x21, 0x30, 0x10, 0x27,                           // CFG-RATE-MEAS                    : 10000ms | Rate of measure
  0xa5, 0x02, 0x91, 0x20, 0x01,                                 // CFG-MSGOUT-UBX_RXM_RAWX_UART1    : 1       | Enable UBX RAWX messages (1 every measure)
  0x32, 0x02, 0x91, 0x20, 0x01,                                 // CFG-MSGOUT-UBX_RXM_SFRBX_UART1   : 1       | Enable UBX SFRBX messages (1 means all SFRBX messages received are sent)
  0x2a, 0x00, 0x91, 0x20, 0x06,                                 // CFG-MSGOUT-UBX_NAV_POSLLH_UART1  : 6       | Enable NAV POSLLH messages (1 every 6 measures so 1 per minute)
  0x1f, 0x00, 0x31, 0x10, 0x01,                                 // CFG-SIGNAL-GPS_ENA               : 1       | Enable GPS signals (default L1C/A)
  0x04, 0x00, 0x31, 0x10, 0x00,                                 // CFG-SIGNAL-GPS_L5_ENA            : 0       | Disable GPS L5 signals (disabled by default)
  0x20, 0x00, 0x31, 0x10, 0x00,                                 // CFG-SIGNAL-SBAS_ENA              : 0       | Disable SBAS signals
  0x21, 0x00, 0x31, 0x10, 0x01,                                 // CFG-SIGNAL-GAL_ENA               : 1       | Enable Galileo signals (default E1B/C, E5a)
  0x22, 0x00, 0x31, 0x10, 0x00,                                 // CFG-SIGNAL-BDS_ENA               : 0       | Disable BDS signals
  0x24, 0x00, 0x31, 0x10, 0x00,                                 // CFG-SIGNAL-QZSS_ENA              : 0       | Disable QZSS signals
  0x25, 0x00, 0x31, 0x10, 0x01,                                 // CFG-SIGNAL-GLO_ENA               : 1       | Enable GLONASS signals (default L1OF)
  0x26, 0x00, 0x31, 0x10, 0x00,                                 // CFG-SIGNAL-NAVIC_ENA             : 0       | Disable NAVIC signals
  0x21, 0x00, 0x11, 0x20, 0x02,                                 // CFG-NAVSPG-DYNMODEL              : 2       | Set the mode to stationary, this affects how much smoothing of coordinates there is
  0x00, 0x00                                                    // Checksum is calculated dynamically based on constellations
};

static const uint8_t ubxResponse0[] = {0xb5, 0x62, 0x05, 0x01, 0x02, 0x00, 0x06, 0x8a, 0x98, 0xc1};

void ubx_frame_init(void) {
  ubxFrame.index = 0;
  ubxFrame.fragment = 0;
  ubxFrame.state = UBX_WAIT_START0_CHAR;
  ubxFrame.length = 0;
  ubxFrame.number = 0;
  ubxFrame.session = 0;
}


static void ubx_frame_check_valid(void) {
  ASSERT((frame.data[FRAME_TYPE_INDEX] == FT_UBX), 0x8B);
  ASSERT(frame.data[FRAME_GPS_ID_INDEX] == get_my_gps_id(), 0x8C);  
}


// A lot of this method deals with GPS, GALILEO and GLONASS data words
// The information was taken from their respective ICDs (Interface Control Documents)
// Other useful sources are u-blox F9P HPG L1L5 1.40 and NEO-F9P Integration Manual
static int ubx_filter_sfrbx(void) {
  // Handle data fields from sfrbx
  uint8_t frequency = frame.data[UBX_DATA_INDEX + 8];
  // Ignore L5 messages as L1 contains enough information for sfrbx data

  // Expected length is always the same for each constellation (see NEO-F9P integration manual)
  uint16_t length = frame.data[UBX_DATA_INDEX + 4] + (frame.data[UBX_DATA_INDEX + 5] << 8);
  uint8_t constellation = frame.data[UBX_DATA_INDEX + 6];
  // Original starts at 1 so we remove 1
  uint8_t satellite = frame.data[UBX_DATA_INDEX + 7] - 1;
  // Handle data words specific to each constellation
  switch (constellation) {
    case GPS:
    {
      if (frequency > 2) {
        return 0;
      }
      if (length != 48 || satellite >= N_SAT_GPS) {
        return 0;
      }
      // Subframe goes from 1 to 5, we only want 1 2 3
      uint8_t subframe = frame.data[UBX_DATA_INDEX + 19] & 7; // & 0b00000111
      if (subframe > N_TYPES_GPS) {
        return 0;
      }
      if (receivedSfrbxGps[satellite] & (1 << subframe)) {
        return 0;
      }
      // Make sure we start with subframe 1 to avoid mixing cycles (cycle order is 1 2 3)
      else {
        if (
          (subframe == 1 && receivedSfrbxGps[satellite] == 0) ||
          (subframe != 1 && receivedSfrbxGps[satellite] & (1 << 1))
        ) {
          receivedSfrbxGps[satellite] |= (1 << subframe);
        }
        else {
          return 0; 
        }
      } 
      break;
    }
    case GALILEO:
    {
      if (frequency < 3 || frequency > 3) {
        return 0;
      }
      if (length != 40 || satellite >= N_SAT_GALILEO) {
        return 0;
      }
      // Page goes from 0 to 63 (not all numbers), we only want 1 2 3 4
      uint8_t page = (frame.data[UBX_DATA_INDEX + 17] & 252) >> 2; // & 0b11111100
      if (page > (N_TYPES_GALILEO)) {
        return 0;
      }
      if (receivedSfrbxGalileo[satellite] & (1 << page)) {
        return 0;
      }
      // Make sure we start with page 1 to avoid mixing cycles (cycle order is 1 2 3 4)
      else {
        if (
          (page == 1 && receivedSfrbxGalileo[satellite] == 0) ||
          (page != 1 && receivedSfrbxGalileo[satellite] & (1 << 1))
        ) {
          receivedSfrbxGalileo[satellite] |= (1 << page);
        }
        else {
          return 0; 
        }
      }
      break;
    }
    case GLONASS:
    {
      if (frequency > 2) {
        return 0;
      }
      if (length != 24 || satellite >= N_SAT_GLONASS) {
        return 0;
      }
      uint8_t glo_frame = frame.data[UBX_DATA_INDEX + 26];
      uint8_t string = (frame.data[UBX_DATA_INDEX + 17] & 120) >> 3; // & 0b01111000
      // Frame can be any of 1, 2, 3, or 4 as they are all the same
      // We just want a single one to avoid overfilling the BASE's flash
      if (glo_frame < 1 || glo_frame > N_TYPES_GLONASS || string > 4) {
        return 0;
      }
      if (receivedSfrbxGlonass[satellite] & (1 << string)) {
        return 0;
      }
      // Make sure we start with string 1 to avoid mixing cycles (cycle order is 1 2 3 4)
      else {
        if (
          (string == 1 && receivedSfrbxGlonass[satellite] == 0) ||
          (string != 1 && receivedSfrbxGlonass[satellite] & (1 << 1))
        ) {
          receivedSfrbxGlonass[satellite] |= (1 << string);
        }
        else {
          return 0; 
        }
      }
      break;
    }
    default:
      return 0;
  }
  return 1;
}

    
void ubx_frame_fill(void) {
  // Read data to constitute UBX frame
  // UBX frames begin with 0xb5 and 0x62 and end with a checksum
  // If a frame is too big, it is fragmented into parts 
  ASSERT((frame.state == FS_FILLING), 0x8D);
  ASSERT((frame.data[FRAME_TYPE_INDEX] == FT_UBX), 0x8E);

  // Timeout case
  if (timer_has_t1_timeout_occured()) {
    timer_clear_t1_timeout_occured();
    // Currently constituted frame is discarded
    ubxFrame.index = 0;
    ubxFrame.state = UBX_WAIT_START0_CHAR;
    ubxFrame.length = 0;
    frame_init(get_my_gps_id());
    return;
  }
   
  while (ubx_uart_get_read_available() && (frame.state == FS_FILLING)) {
    // Timeout case
    if (timer_has_t1_timeout_occured()) {
      timer_clear_t1_timeout_occured();
      // Currently constituted frame is discarded
      ubxFrame.index = 0;
      ubxFrame.state = UBX_WAIT_START0_CHAR;
      ubxFrame.length = 0;
      frame_init(get_my_gps_id());
      return;
    }

    switch(ubxFrame.state) {
    case UBX_WAIT_START0_CHAR: 
      ubxFrame.index = UBX_DATA_INDEX;
      ubxFrame.length = 0;
      ASSERT(ubx_uart_read(&frame.data[UBX_DATA_INDEX], 1) == 1, 0x8F);

      if (frame.data[UBX_DATA_INDEX] == UBX_START0_CHAR) {
        ubxFrame.index = UBX_DATA_INDEX + 1;
        ubxFrame.state = UBX_WAIT_START1_CHAR;
      }
      break;
      
    case UBX_WAIT_START1_CHAR:
      ASSERT(ubx_uart_read(&frame.data[UBX_DATA_INDEX + 1], 1) == 1, 0x90);

      // Start of frame found, read until we get to the length field
      if (frame.data[UBX_DATA_INDEX + 1] == UBX_START1_CHAR) {
        ubxFrame.fragment = 0;
        ubxFrame.index = UBX_DATA_INDEX + 2;
        ubxFrame.state = UBX_WAIT_LENGTH;
        
        frame.data[UBX_SESSION_MSB_INDEX] = ubxFrame.session >> 8;
        frame.data[UBX_SESSION_LSB_INDEX] = ubxFrame.session;        
        frame.data[UBX_FRAME_NUM_MSB_INDEX] = ubxFrame.number >> 8;
        frame.data[UBX_FRAME_NUM_LSB_INDEX] = ubxFrame.number;
        
      // Only reset the state if we do not find a double 0xb5
      // If we do, don't do anything, act like it's the first 0xb5 again
      } else if (frame.data[UBX_DATA_INDEX + 1] != UBX_START0_CHAR) {
        ubxFrame.state = UBX_WAIT_START0_CHAR;
      }
      break;

    case UBX_WAIT_LENGTH:
      ASSERT(ubx_uart_read(&frame.data[ubxFrame.index], 1) == 1, 0x91);
      ubxFrame.index++;

      // Length field is contained at indexes 4 and 5
      if (ubxFrame.index == UBX_DATA_INDEX + 6) {
        ubxFrame.length = frame.data[UBX_DATA_INDEX + 4] + (frame.data[UBX_DATA_INDEX + 5] << 8);
        ubxFrame.state = UBX_WAIT_END_OF_FRAME;
      }
      break;

    case UBX_WAIT_END_OF_FRAME:
      ASSERT(ubx_uart_read(&frame.data[ubxFrame.index], 1) == 1, 0x92);
      ubxFrame.index++;

      // Full frame is Start1Char Start2Char ClassID MessageID LengthLSB LengthMSB Payload[length] Checksum[2]
      // Take into account past fragments, each fragment is DATA_SIZE_MAX + 1 bytes with 8 bytes that are not part of the UBX frame -> DATA_SIZE_MAX - 7 = 106 bytes
      if ((ubxFrame.index + ubxFrame.fragment*(DATA_SIZE_MAX - 7)) == (UBX_DATA_INDEX + 6 + ubxFrame.length + 2)) {
        ubxFrame.state = UBX_WAIT_START0_CHAR;
        frame.size = ubxFrame.index;
        frame.state = FS_FILLED;
       
        frame.data[UBX_FRAGMENT_INDEX] = ubxFrame.fragment;
        frame.action.byte = 0;

        // Filter UBX-RXM-SFRBX messages to avoid overloading the BASE's flash
        // SFRBX messages are always short enough to be a single fragment
        if (frame.data[UBX_DATA_INDEX + 2] == 0x02 && frame.data[UBX_DATA_INDEX + 3] == 0x13 && ubxFrame.fragment == 0) {
          if (ubx_filter_sfrbx()) {
            frame.action.flag.sendToIsm = true;
            frame.action.flag.decode = true;
          }
          else {
            frame.action.flag.sendToIsm = false;
            frame.action.flag.decode = false;
          }
        }
        else {
          // Count RAWX messages for ephemerides renewal (only count when you see 0x02 0x15 and fragment index is 0)
          if (frame.data[UBX_DATA_INDEX + 2] == 0x02 && frame.data[UBX_DATA_INDEX + 3] == 0x15 && ubxFrame.fragment == 0) {
            // Renew ephemerides (not all at once to avoid overflowing buffers)
            if (++receivedRawX == ((get_my_gps_id() % 3) + 1)*EPHEMERIDES_VALIDITY_RAWX/3) {
              memset(receivedSfrbxGalileo, 0, sizeof(receivedSfrbxGalileo));
            }
            if (receivedRawX == (((get_my_gps_id() + 1) % 3) + 1)*EPHEMERIDES_VALIDITY_RAWX/3) {
              memset(receivedSfrbxGlonass, 0, sizeof(receivedSfrbxGlonass));
            }
            if (receivedRawX == (((get_my_gps_id() + 2) % 3) + 1)*EPHEMERIDES_VALIDITY_RAWX/3) {
              memset(receivedSfrbxGps, 0, sizeof(receivedSfrbxGps));
            }
            if (receivedRawX == EPHEMERIDES_VALIDITY_RAWX) {
              receivedRawX = 0;
            }
          }
          frame.action.flag.sendToIsm = true;
          frame.action.flag.decode = true;
        }

        if (frame.action.flag.decode) {
          if (++ubxFrame.number > UBX_FRAME_NUMBER_MAX) {
            ubxFrame.number = 0;
          }
        }

        ubx_frame_check_valid();
        ubxFrame.index = UBX_DATA_INDEX;
      }
      break;

    case UBX_NEW_FRAGMENT:
      // First read since end of previous fragment
      ubxFrame.index = UBX_DATA_INDEX;
      
      frame.data[UBX_SESSION_MSB_INDEX] = ubxFrame.session >> 8;
      frame.data[UBX_SESSION_LSB_INDEX] = ubxFrame.session;        
      frame.data[UBX_FRAME_NUM_MSB_INDEX] = ubxFrame.number >> 8;
      frame.data[UBX_FRAME_NUM_LSB_INDEX] = ubxFrame.number;
      
      ubxFrame.state = UBX_WAIT_END_OF_FRAME;
      break;
    }
  
    if ((ubxFrame.index > DATA_SIZE_MAX-1)) {
      // Count RAWX messages for ephemerides renewal (only count when you see 0x02 0x15 and fragment index is 0)
      if (frame.data[UBX_DATA_INDEX + 2] == 0x02 && frame.data[UBX_DATA_INDEX + 3] == 0x15 && ubxFrame.fragment == 0) {
        // Renew ephemerides (not all at once to avoid overflowing buffers)
        if (++receivedRawX == ((get_my_gps_id() % 3) + 1)*EPHEMERIDES_VALIDITY_RAWX/3) {
          memset(receivedSfrbxGalileo, 0, sizeof(receivedSfrbxGalileo));
        }
        if (receivedRawX == (((get_my_gps_id() + 1) % 3) + 1)*EPHEMERIDES_VALIDITY_RAWX/3) {
          memset(receivedSfrbxGlonass, 0, sizeof(receivedSfrbxGlonass));
        }
        if (receivedRawX == (((get_my_gps_id() + 2) % 3) + 1)*EPHEMERIDES_VALIDITY_RAWX/3) {
          memset(receivedSfrbxGps, 0, sizeof(receivedSfrbxGps));
        }
        if (receivedRawX == EPHEMERIDES_VALIDITY_RAWX) {
          receivedRawX = 0;
        }
      }
      frame.size = DATA_SIZE_MAX;
      frame.state = FS_FILLED;
      frame.data[UBX_FRAGMENT_INDEX] = ubxFrame.fragment;
      frame.action.byte = 0;
      // Do not decode frame if it's not a full message, 0x01 0x02 (POSLLH) is never more than 1 fragment
      frame.action.flag.sendToIsm = true;
      frame.action.flag.decode = false;
      ubxFrame.fragment++;
      
      // State used to continue at next fragment beginning
      ASSERT(ubxFrame.state == UBX_WAIT_END_OF_FRAME, 0x93);
      ubxFrame.state = UBX_NEW_FRAGMENT;

      ubx_frame_check_valid();
    }
  }
}
 

static bool ubx_send_request(const uint8_t* pRequest, uint8_t requestSize, const uint8_t* pExpectedResponse, uint8_t expectedResponseSize) {
  ASSERT(ubx_uart_write(pRequest, requestSize) == requestSize, 0x94);
  ubx_uart_flush_rx_buffer();

  if (pExpectedResponse && expectedResponseSize) {
    ASSERT((frame.state == FS_FREE), 0x95);
    frame.data[FRAME_TYPE_INDEX] = FT_UBX;
    frame.state = FS_FILLING;
    timer_start_t1(UBX_RESPONSE_TIMEOUT_MS, NULL);
    while(frame.state == FS_FILLING) {
      ubx_frame_fill();
    }
    timer_stop_t1();
    
    // Timeout case
    if (frame.state != FS_FILLED) {
      frame_init(get_my_gps_id());
      return false;
    } 

    if (memcmp(&frame.data[UBX_DATA_INDEX], pExpectedResponse, expectedResponseSize) != 0) {
      frame_init(get_my_gps_id());
      return false;
    }
    frame_init(get_my_gps_id());
  }

  return true;
}


void ubx_set_session_number(uint16_t session) {
  ubxFrame.session = session;
  
  if ((frame.state != FS_FREE) && 
      (frame.data[FRAME_TYPE_INDEX] == FT_UBX)) {
    frame.data[UBX_SESSION_MSB_INDEX] = ubxFrame.session >> 8;
    frame.data[UBX_SESSION_LSB_INDEX] = ubxFrame.session;
  } 
}


// Recalculates the checksum of a UBX_CFG_VALSET request
static void calculate_checksum(uint8_t* data, uint16_t size) {
  uint8_t checksum_a = 0;
  uint8_t checksum_b = 0;
  for (uint16_t i = 2; i < size - 2; i++) {
    checksum_a += data[i];
    checksum_b += checksum_a;
  }
  uint8_t checksum[2] = {checksum_a, checksum_b};
  memcpy(&ubxRequest0[size-2], checksum, 2);
  return ;
}


bool ubx_start_session(uint16_t session, uint8_t constellations) {
  // Reset received RAWX and received SFRBX matrices
  receivedRawX = 0;
  memset(receivedSfrbxGps, 1, sizeof(receivedSfrbxGps));
  memset(receivedSfrbxGalileo, 1, sizeof(receivedSfrbxGalileo));
  memset(receivedSfrbxGlonass, 1, sizeof(receivedSfrbxGlonass));

  switch (get_my_gps_id() % 3) {
  case 0:
    memset(receivedSfrbxGps, 0, sizeof(receivedSfrbxGps));
    break;
  case 1:
    memset(receivedSfrbxGlonass, 0, sizeof(receivedSfrbxGlonass));
    break;
  case 2:
    memset(receivedSfrbxGalileo, 0, sizeof(receivedSfrbxGalileo));
    break;
  }
  
  // CFG-VALSET
  ubxRequest0[35] = (constellations & 1);
  ubxRequest0[40] = (constellations & 2) >> 1;
  ubxRequest0[50] = (constellations & 4) >> 2;
  ubxRequest0[65] = (constellations & 8) >> 3;
  calculate_checksum(ubxRequest0, sizeof(ubxRequest0));
  if (!ubx_send_request(ubxRequest0, sizeof(ubxRequest0), ubxResponse0, sizeof(ubxResponse0)) ) {
    return false;
  }
  
  WAIT_MS(UBX_GNSS_SUBSYSTEM_RESET_TIME_MS);
      
  // Flush rx buffer
  ubx_uart_flush_rx_buffer();
  ubx_frame_init();
  frame_init(get_my_gps_id());
  
  ubxFrame.session = session;
  ubxFrame.number = 0;
  
  return true;
}


static void ubx_data_receive_callback(void) {
  __no_operation();
}


static void ubx_tx_buffer_not_full_callback(void) {
  __no_operation();
}


static void ubx_tx_buffer_empty_callback(void) {
  __no_operation();
}


static void ubx_rx_buffer_overflow_callback(void) {
  TRAP(0x0F);
}


void ubx_power_down(void) {
  // All UBX lines are set as input with pull-down to avoid writing to them/to use no power
  
  ubx_uart_uninit();
  
  // Put output lines as input to avoid writing to them/to use no power
  CLR_UBX_nRESET_DIR();
  CLR_UBX_nSAFEBOOT_DIR();
  CLR_UBX_TX_DIR();  
  
  // Pull-down
  CLR_UBX_EXTINT_OUT();  
  CLR_UBX_PPS_OUT();      
  CLR_UBX_nRESET_OUT();   
  CLR_UBX_nSAFEBOOT_OUT();
  CLR_UBX_RX_OUT();
  CLR_UBX_TX_OUT();

  // Activate pull resistor
  SET_UBX_EXTINT_REN();  
  SET_UBX_PPS_REN();      
  SET_UBX_nRESET_REN();   
  SET_UBX_nSAFEBOOT_REN();
  SET_UBX_RX_REN();
  SET_UBX_TX_REN();

  UBX_SUPPLY_OFF();
  
  ubx_uart_flush_rx_buffer();
  ubx_uart_flush_tx_buffer();
}


void ubx_power_up(void) {
  UBX_SUPPLY_ON();
  
  // Deactivate pull resistor
  CLR_UBX_EXTINT_REN();  
  CLR_UBX_PPS_REN();      
  CLR_UBX_nRESET_REN();   
  CLR_UBX_nSAFEBOOT_REN();
  CLR_UBX_RX_REN();
  CLR_UBX_TX_REN();
  
  // Set directions and values (except uart which is done in uart_init)
  CLR_UBX_EXTINT_DIR();
  CLR_UBX_PPS_DIR();
  SET_UBX_nRESET_OUT();
  SET_UBX_nRESET_DIR();
  SET_UBX_nSAFEBOOT_OUT();
  SET_UBX_nSAFEBOOT_DIR();  

  ubx_uart_init(ubx_data_receive_callback,
                ubx_tx_buffer_not_full_callback,
                ubx_tx_buffer_empty_callback,
                ubx_rx_buffer_overflow_callback,
                UART_38400, PARITY_NONE, STOP_BITS_1); 

  // Avoid buffer overflow while we wait for uart to be ready
  for (uint8_t i = 0; i < UBX_POWER_UP_TIME_MS/100; i++) {
    WAIT_MS(100);
    ubx_uart_flush_rx_buffer();
  }

  // This forces the NEO-F9P to reset all GNSS data, effectively starting from 0 every session
  // This has to be done as turning off the supply does not fully turn off the NEO-F9P
  uint8_t coldStart[] = {0xb5, 0x62, 0x06, 0x04, 0x04, 0x00, 0xff, 0xff, 0x02, 0x00, 0x0e, 0x61};

  uint8_t turnOffDefaultMessages[] = {0xb5, 0x62, 0x06, 0x8a, 0x22, 0x00, 0x00, 0x01, 0x00, 0x00, 
    0xbb, 0x00, 0x91, 0x20, 0x00, 
    0xca, 0x00, 0x91, 0x20, 0x00, 
    0xc0, 0x00, 0x91, 0x20, 0x00, 
    0xc5, 0x00, 0x91, 0x20, 0x00, 
    0xac, 0x00, 0x91, 0x20, 0x00, 
    0xb1, 0x00, 0x91, 0x20, 0x00, 
    0x40, 0xa8};

  ubx_uart_write(&coldStart[0], sizeof(coldStart));
  ubx_uart_flush_rx_buffer();

  // Remove default messages instantly to avoid rx buffer overflow and unnecessary message sending
  ubx_uart_write(&turnOffDefaultMessages[0], sizeof(turnOffDefaultMessages));
  ubx_uart_flush_rx_buffer();
}


uint16_t ubx_extract_frame(uint8_t* pDest, const uint8_t* pSource, uint16_t maxSize) {
  uint16_t destIndex = 0;
  
  if (*pSource != UBX_START0_CHAR) {
    return 0;
  }
  pSource++;
  if (*pSource != UBX_START1_CHAR) {
    return 0;
  }
  pSource++;

  // Payload length = length + 2 for message and class IDs + 2 for length fields (we ignore checksum)
  uint16_t length = pSource[0] + (pSource[1] << 8) + 2 + 2;

  while((destIndex < length) && (destIndex < maxSize)) {
    pDest[destIndex++] = *pSource;
    pSource++;
  }
  return destIndex;  
}


uint16_t ubx_post_filter_get_read_available() {
  return postFilterBufferFillCount;
}


uint8_t ubx_post_filter_get_frame(uint8_t* dest) {
  uint16_t readCountToBound;
  uint16_t readCountFromBound;  

  if (postFilterBufferFillCount == 0) {
    return 0;
  }

  uint8_t size = postFilterBuffer[postFilterBufferReadIndex] + 1;
  ASSERT(size <= DATA_SIZE_MAX + 1, 0x96);

  readCountToBound = MIN(UBX_POST_FILTER_BUFFER_SIZE - postFilterBufferReadIndex, size);
  readCountFromBound = size - readCountToBound;
  
  memcpy(dest, &postFilterBuffer[postFilterBufferReadIndex], readCountToBound);
  if (readCountFromBound) {
    memcpy(&dest[readCountToBound], postFilterBuffer, readCountFromBound);
  }
  postFilterBufferReadIndex = (postFilterBufferReadIndex + size) % UBX_POST_FILTER_BUFFER_SIZE;
  
  postFilterBufferFillCount -= size;

  return size;
}

void ubx_store_for_sending(uint8_t* data, uint8_t size) {
  if (postFilterBufferFillCount + size + 1 > UBX_POST_FILTER_BUFFER_SIZE) {
    return;
  }

  // First write the size byte
  postFilterBuffer[postFilterBufferWriteIndex] = size;
  postFilterBufferWriteIndex = (postFilterBufferWriteIndex + 1) % UBX_POST_FILTER_BUFFER_SIZE;
  postFilterBufferFillCount += 1;

  // Then write the frame itself
  uint16_t writeCountToBound;
  uint16_t writeCountFromBound;
    
  writeCountToBound = MIN(UBX_POST_FILTER_BUFFER_SIZE - postFilterBufferWriteIndex, size);           
  writeCountFromBound = size - writeCountToBound;
  memcpy(&postFilterBuffer[postFilterBufferWriteIndex], data, writeCountToBound);
  if (writeCountFromBound) {
    memcpy(postFilterBuffer, &data[writeCountToBound], writeCountFromBound);
  }
  postFilterBufferWriteIndex = (postFilterBufferWriteIndex + size) % UBX_POST_FILTER_BUFFER_SIZE;
    
  postFilterBufferFillCount += size;
  
  return;
}