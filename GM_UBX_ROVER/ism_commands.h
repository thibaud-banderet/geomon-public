/*******************************************************************************
Author      :     Folladore Laurent
Date        :     24.09.2014
Modified by :     Banderet Thibaud
Date        :     2024
Filename    :     ism_commands.h

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     Definition of commands used by ISM

Project     :     CTI_YLX

Copyright   :     MIS-DC
*******************************************************************************/

#ifndef __ISM_COMMANDS_H__
#define __ISM_COMMANDS_H__


typedef enum {
  GET_FIRMWARE_VERSION = 0x11,
  GET_INFORMATION      = 0x15,
  STOP_SESSION         = 0x83,
  START_SESSION        = 0x85,
  SLEEP                = 0x87,
  
  SOFT_RESET           = 0xDD,

  IND_UBX_PART_FRAME   = 0x31,
  
  RESERVED_REQ         = 0xF0,   // Reserved for frame type "received request from RM1"
} ism_commands_t;


#endif // __ISM_COMMANDS_H__
