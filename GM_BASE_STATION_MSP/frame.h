/***********************************************************************************
Author      :     Folladore Laurent
Date        :     25.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     frame.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Frame

Project     :     GEOMON

Copyright   :     MIS-DC
************************************************************************************/

#ifndef __FRAME_H__
#define __FRAME_H__


#include "ism_commands.h"

#include <stdint.h>


#define DATA_SIZE_MAX 123 // = RM1 GET_FRAME_MAX_SIZE (return by 0x01 0xCB) 

// Indexes valid for all frame_type_t
#define FRAME_TYPE_INDEX        0
#define FRAME_GPS_ID_INDEX      1

// Indexes valid for FT_RM1
#define RM1_DATA_INDEX          2

// Indexes valid for FT_BBB
#define BBB_DATA_INDEX          2


typedef enum {
  FS_FREE,
  FS_FILLING,
  FS_FILLED,
} frame_state_t;


typedef enum {
  FT_ISM = RESERVED_REQ,          // Command received from ISM
  FT_NVS = IND_NVS_PART_FRAME,    // Part of, or full NVS frame
  FT_UBX = IND_UBX_PART_FRAME,    // Part of, or full UBX frame
  FT_INFO = GET_INFORMATION,      // General ROVER/BASE information, sent once per session
  FT_BBB                          // Frame received from BBB
} frame_type_t;


// This union makes it so that byte is non-zero anytime any flag is non-zero
// Each flag represents one bit of byte basically, clearing byte clears all flags
typedef union {
  uint8_t byte;
  struct {
    uint8_t fromBbbToInterpret:1;
    uint8_t fromIsmToStore:1;
    uint8_t reserved5:1;
    uint8_t reserved4:1;
    uint8_t reserved3:1;
    uint8_t reserved2:1;
    uint8_t reserved1:1;
    uint8_t reserved0:1;
  } flag;
} action_t;


typedef struct {
  frame_state_t state;
  action_t action;
  uint8_t size;
  uint8_t data[DATA_SIZE_MAX];
} frame_t;


extern frame_t frame;


/**
 * Initializes a frame
 */
void frame_init(void);


#endif // __FRAME_H__
