/***********************************************************************************
Author      :     Laurent Folladore
Date        :     09.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     nv08c_csm.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     GPS NVS NV08C-CSM

Project     :     GEOMON

Copyright   :     HEIG-VD
************************************************************************************/

#include "nv08c_csm.h"

#include "frame.h"
#include "io.h"
#include "nv08c_csm_pin_definition.h"
#include "nvs_uart.h"
#include "project.h"
#include "timer.h"
#include "util.h"

#include <io430.h>
#include <string.h>


#define NVS_START_CHAR 0x10
#define NVS_STOP0_CHAR 0x10
#define NVS_STOP1_CHAR 0x03

#define NVS_FRAME_NUMBER_MAX 65534           // Value 65535 is reserved at GM_BASE_STATION side for invalid/unused frame
#define NVS_RESPONSE_TIMEOUT_MS 100
#define NVS_POWER_UP_TIME_MS 400             // Datasheet says 140ms after reset but measure of TX2 shows it is ready after ~350ms, 400ms to be more confident
#define NVS_REQUEST_TREATMENT_TIME_MS 60     // Doesnt include response output


typedef enum {
  NVS_WAIT_START_CHAR,
  NVS_WAIT_STOP0_CHAR,
  NVS_WAIT_STOP1_CHAR,
  NVS_WAIT_STOP0_CHAR_NEW_FRAGMENT,
  NVS_WAIT_STOP1_CHAR_NEW_FRAGMENT
} nvs_frame_state_t;


typedef struct {
  uint8_t index;
  uint8_t fragment;
  nvs_frame_state_t state;
  uint16_t number;
  uint16_t session;
} nvs_frame_t;


static nvs_frame_t nvsFrame;

static const uint8_t nvsTestCommReq[] = {0x10, 0x1B, 0x10, 0x03};                            // Request for firmware version
static const uint8_t nvsTestCommResp[] = {0x10, 0x70};                                       // Beginning of expected response

// No response expected to this request
static const uint8_t nvsRequest0[] = {0x10, 0x0E, 0x10, 0x03};                               // Deactivate any message output

static const uint8_t nvsRequest1[] = {0x10, 0xB2, 0x04, 0x00, 0x10, 0x03};                   // Check Sum disabled, altitude above the ellipsoid, geodetic coordinates
static const uint8_t nvsResponse1[] = {0x10, 0xC2, 0x04, 0x00, 0x10, 0x03};

static const uint8_t nvsRequest2[] = {0x10, 0x0D, 0x01, 0x00, 0x10, 0x03};                   // Change to coordinate system 00 = WGS-84
static const uint8_t nvsResponse2[] = {0x10, 0x51};

static const uint8_t nvsRequest3[] = {0x10, 0x0D, 0x02, 0x00, 0x10, 0x03};                   // Selection of Satellite Navigation System(s) for operation 00 = GPS, GLONASS
static const uint8_t nvsResponse3[] = {0x10, 0x51};

static uint8_t nvsRequest4[] = {0x10, 0x0D, 0x03, 0x00, 0x00, 0xC8, 0x00, 0x10, 0x03};       // Minimum elevation angle at 00 degrees, minimum SNR level � at 00 dB-Hz, the minimum RMS error for coordinates at 200 m (C800):
static const uint8_t nvsResponse4[] = {0x10, 0x51};

static uint8_t nvsRequest5[] = {0x10, 0x0D, 0x04, 0x00, 0x00, 0x00, 0x00, 0x10, 0x03};       // Solution Filtering Parameter Setting 00000000 = Filtration off
static const uint8_t nvsResponse5[] = {0x10, 0x51};

static uint8_t nvsRequest6[] = {0x10, 0xF4, 0x64, 0x10, 0x03};                               // Request for Raw Data Output @ interval (0x64 = 100 => 10seconds) (0xC8 = 200 => 20seconds)


void nvs_frame_init(void) {
  nvsFrame.index = 0;
  nvsFrame.fragment = 0;
  nvsFrame.state = NVS_WAIT_START_CHAR;
  nvsFrame.number = 0;
  nvsFrame.session = 0;
}


static void nvs_frame_check_valid(void) {
  ASSERT((frame.data[FRAME_TYPE_INDEX] == FT_NVS), 0x8B);
  ASSERT(frame.data[FRAME_GPS_ID_INDEX] == get_my_gps_id(), 0x8C);  
}

    
void nvs_frame_fill(void) {
  // Read data to constitute NVS frame
  // NVS frames begin with 0x10 and end with 0x10 0x03
  // If a frame is too big, it is fragmented into parts 
  ASSERT((frame.state == FS_FILLING), 0x8D);
  ASSERT((frame.data[FRAME_TYPE_INDEX] == FT_NVS), 0x8E);
   
  while (nvs_uart_get_read_available() && (frame.state != FS_FILLED)) {
    switch(nvsFrame.state) {
    case NVS_WAIT_STOP0_CHAR_NEW_FRAGMENT:
    case NVS_WAIT_STOP1_CHAR_NEW_FRAGMENT:
      // First read since end of previous fragment
      nvsFrame.index = NVS_DATA_INDEX;
      
      frame.data[NVS_SESSION_MSB_INDEX] = nvsFrame.session >> 8;
      frame.data[NVS_SESSION_LSB_INDEX] = nvsFrame.session;        
      frame.data[NVS_FRAME_NUM_MSB_INDEX] = nvsFrame.number >> 8;
      frame.data[NVS_FRAME_NUM_LSB_INDEX] = nvsFrame.number;
      
      // Next iteration in state before last fragment end
      if (nvsFrame.state == NVS_WAIT_STOP0_CHAR_NEW_FRAGMENT) {
        nvsFrame.state = NVS_WAIT_STOP0_CHAR;
      } else {
        nvsFrame.state = NVS_WAIT_STOP1_CHAR;
      }
      break;
      
    case NVS_WAIT_START_CHAR:
      ASSERT(nvs_uart_read(&frame.data[NVS_DATA_INDEX], 1) == 1, 0x8F);
      ASSERT(frame.data[NVS_DATA_INDEX] == NVS_START_CHAR, 0x90);
      nvsFrame.fragment = 0;
      nvsFrame.index = NVS_DATA_INDEX + 1;
      nvsFrame.state = NVS_WAIT_STOP0_CHAR;
      
      frame.data[NVS_SESSION_MSB_INDEX] = nvsFrame.session >> 8;
      frame.data[NVS_SESSION_LSB_INDEX] = nvsFrame.session;        
      frame.data[NVS_FRAME_NUM_MSB_INDEX] = nvsFrame.number >> 8;
      frame.data[NVS_FRAME_NUM_LSB_INDEX] = nvsFrame.number;
      break;
      
    case NVS_WAIT_STOP0_CHAR:
      ASSERT(nvsFrame.index >= NVS_DATA_INDEX, 0x91);
      ASSERT(nvsFrame.index < DATA_SIZE_MAX, 0x92);
      ASSERT(nvs_uart_read(&frame.data[nvsFrame.index], 1) == 1, 0x93);

      if (frame.data[nvsFrame.index] == NVS_STOP0_CHAR) {
        nvsFrame.state = NVS_WAIT_STOP1_CHAR;
      }
      
      // Frame desync. detection (for example if real initial 0x10 missed)
      // second char cannot be 0x10 or 0x03 so if it is just reset the filling
      if (((nvsFrame.index == NVS_DATA_INDEX + 1) && (nvsFrame.fragment == 0)) &&
          ((frame.data[NVS_DATA_INDEX + 1] == NVS_STOP0_CHAR) || (frame.data[NVS_DATA_INDEX + 1] == NVS_STOP1_CHAR))) {
        nvsFrame.index = 0;
        nvsFrame.state = NVS_WAIT_START_CHAR;
      }
      nvsFrame.index++;
      break;
      
    case NVS_WAIT_STOP1_CHAR:
      ASSERT(nvsFrame.index >= NVS_DATA_INDEX, 0x94);
      ASSERT(nvsFrame.index < DATA_SIZE_MAX, 0x95);
      ASSERT(nvs_uart_read(&frame.data[nvsFrame.index], 1) == 1, 0x96);

      if (frame.data[nvsFrame.index] == NVS_STOP1_CHAR) {
        nvsFrame.state = NVS_WAIT_START_CHAR;
        frame.size = nvsFrame.index + 1;
        frame.state = FS_FILLED;
       
        frame.data[NVS_FRAGMENT_INDEX] = nvsFrame.fragment;
        if (++nvsFrame.number > NVS_FRAME_NUMBER_MAX) {
          nvsFrame.number = 0;
        }
        frame.action.byte = 0;
        frame.action.flag.sendToIsm = true;
        frame.action.flag.decode = true;
        frame.action.flag.store = true;
  
        nvs_frame_check_valid();
      } else if (frame.data[nvsFrame.index] == NVS_STOP0_CHAR) {
        nvsFrame.state = NVS_WAIT_STOP0_CHAR;
      } else {
        TRAP(0x0F);
      }
      nvsFrame.index++;    
      break;
    }
    
    if ((nvsFrame.state != NVS_WAIT_START_CHAR) &&
        (nvsFrame.index > DATA_SIZE_MAX-1)) {
      frame.size = DATA_SIZE_MAX;
      frame.state = FS_FILLED;
      frame.data[NVS_FRAGMENT_INDEX] = nvsFrame.fragment;
      frame.action.byte = 0;
      frame.action.flag.sendToIsm = true;
      frame.action.flag.store = true;
      nvsFrame.fragment++;
      
      // State used to continue at next fragment beginning
      if (nvsFrame.state == NVS_WAIT_STOP0_CHAR) {
        nvsFrame.state = NVS_WAIT_STOP0_CHAR_NEW_FRAGMENT;
      } else if (nvsFrame.state == NVS_WAIT_STOP1_CHAR) {
        nvsFrame.state = NVS_WAIT_STOP1_CHAR_NEW_FRAGMENT;
      } else {
        TRAP(0x10);
      }

      nvs_frame_check_valid();
    }
  }
}
 

static bool nvs_send_request(const uint8_t* pRequest, uint8_t requestSize, const uint8_t* pExpectedResponse, uint8_t expectedResponseSize) {
  ASSERT(nvs_uart_write(pRequest, requestSize) == requestSize, 0x97);

  if (pExpectedResponse && expectedResponseSize) {
    ASSERT((frame.state == FS_FREE), 0x98);
    frame.data[FRAME_TYPE_INDEX] = FT_NVS;
    frame.state = FS_FILLING;
    timer_start_t1(NVS_RESPONSE_TIMEOUT_MS, NULL);
    while(frame.state == FS_FILLING) {
      nvs_frame_fill();
    }
    timer_stop_t1();
    
    // Timeout case
    if (frame.state != FS_FILLED) {
      frame_init(get_my_gps_id());
      return false;
    } 

    if (memcmp(&frame.data[NVS_DATA_INDEX], pExpectedResponse, expectedResponseSize) != 0) {
      frame_init(get_my_gps_id());
      return false;
    }
    frame_init(get_my_gps_id());
  }

  return true;
}


void nvs_set_session_number(uint16_t session) {
  nvsFrame.session = session;
  
  if ((frame.state != FS_FREE) && 
      (frame.data[FRAME_TYPE_INDEX] == FT_NVS)) {
    frame.data[NVS_SESSION_MSB_INDEX] = nvsFrame.session >> 8;
    frame.data[NVS_SESSION_LSB_INDEX] = nvsFrame.session;
  } 
}


bool nvs_test_communication(void) {
  if (!nvs_send_request(nvsTestCommReq, sizeof(nvsTestCommReq), nvsTestCommResp, sizeof(nvsTestCommResp))) {
    return false;
  }
  return true;
}


bool nvs_start_session(uint16_t session) {
  // Deactivate any message output
  if (!nvs_send_request(nvsRequest0, sizeof(nvsRequest0), NULL, 0) ) {
    return false;
  }
  
  // Wait for potential end of pending message output
  // 1000 bytes @ 115200 11bits (with parity!) per byte => 11/115200*1000 = 95ms
  // + message treatment
  WAIT_MS(NVS_REQUEST_TREATMENT_TIME_MS + 95);
      
  // Flush rx buffer
  nvs_uart_flush_rx_buffer();
  nvs_frame_init();
  frame_init(get_my_gps_id());
  
  if (!nvs_send_request(nvsRequest1, sizeof(nvsRequest1), nvsResponse1, sizeof(nvsResponse1))) {
    return false;
  }
  
  if (!nvs_send_request(nvsRequest2, sizeof(nvsRequest2), nvsResponse2, sizeof(nvsResponse2))) {
    return false;
  }
  
  if (!nvs_send_request(nvsRequest3, sizeof(nvsRequest3), nvsResponse3, sizeof(nvsResponse3))) {
    return false;
  }
  
  if (!nvs_send_request(nvsRequest4, sizeof(nvsRequest4), nvsResponse4, sizeof(nvsResponse4))) {
    return false;
  }
  
  if (!nvs_send_request(nvsRequest5, sizeof(nvsRequest5), nvsResponse5, sizeof(nvsResponse5))) {
    return false;
  }      
  
  // Activate message output, doesn't test responses which may be discarded
  if (!nvs_send_request(nvsRequest6, sizeof(nvsRequest6), NULL, 0)) {
    return false;
  }
  
  WAIT_MS(NVS_REQUEST_TREATMENT_TIME_MS);
  nvsFrame.session = session;
  nvsFrame.number = 0;
  
  return true;
}


static void nvs_data_receive_callback(void) {
  __no_operation();
}


static void nvs_tx_buffer_not_full_callback(void) {
  __no_operation();
}


static void nvs_tx_buffer_empty_callback(void) {
  __no_operation();
}


static void nvs_rx_buffer_overflow_callback(void) {
  TRAP(0x11);
}


void nvs_power_down(void) {
  // All NVS lines are set as input with pull-down
  
  nvs_uart_uninit();
  
  // As input
  CLR_NVS_nRESET_DIR();
  CLR_NVS_TX_DIR();  
  
  // Pull-down
  CLR_NVS_ANTFLAG_OUT();  
  CLR_NVS_PPS_OUT();      
  CLR_NVS_nRESET_OUT();   
  CLR_NVS_SLEEPFLAG_OUT();
  CLR_NVS_RX_OUT();
  CLR_NVS_TX_OUT();

  // Activate pull resistor
  SET_NVS_ANTFLAG_REN();  
  SET_NVS_PPS_REN();      
  SET_NVS_nRESET_REN();   
  SET_NVS_SLEEPFLAG_REN();
  SET_NVS_RX_REN();
  SET_NVS_TX_REN();

  E_SUPPLY2_OFF();
  
  nvs_uart_flush_rx_buffer();
  nvs_uart_flush_tx_buffer();
}


void nvs_power_up(void) {
  E_SUPPLY2_ON();
  
  // Deactivate pull resistor
  CLR_NVS_ANTFLAG_REN();  
  CLR_NVS_PPS_REN();      
  CLR_NVS_nRESET_REN();   
  CLR_NVS_SLEEPFLAG_REN();
  CLR_NVS_RX_REN();
  CLR_NVS_TX_REN();
  
  // Set direction (excepted uart which is done in uart_init)
  CLR_NVS_ANTFLAG_DIR();
  CLR_NVS_PPS_DIR();
  SET_NVS_nRESET_OUT();
  SET_NVS_nRESET_DIR();
  CLR_NVS_SLEEPFLAG_DIR();  

  nvs_uart_init(nvs_data_receive_callback,
            nvs_tx_buffer_not_full_callback,
            nvs_tx_buffer_empty_callback,
            nvs_rx_buffer_overflow_callback,
            UART_115200, PARITY_ODD, STOP_BITS_1); 

  WAIT_MS(NVS_POWER_UP_TIME_MS);
}


uint16_t nvs_extract_frame(uint8_t* pDest, const uint8_t* pSource, uint16_t maxSize) {
  bool endOfFrame = false;
  uint16_t destIndex = 0;
  
  if (*pSource != NVS_START_CHAR) {
    return 0;
  }
  pSource++;
   
  while(!endOfFrame && (destIndex < maxSize)) {
    if (*pSource != NVS_STOP0_CHAR) {
      pDest[destIndex++] = *pSource;
    } else {
      pSource++;
      if (*pSource == NVS_STOP0_CHAR) {
        pDest[destIndex++] = NVS_STOP0_CHAR;
      } else if (*pSource == NVS_STOP1_CHAR) {
        endOfFrame = true;
      } else {
        return 0;
      }
    }
    pSource++;
  }
  return destIndex;  
}
