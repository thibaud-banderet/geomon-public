/*******************************************************************************
Author      :     Brunner Nicolas
Date        :     25.03.2013
Filename    :     rm1_commands.h

uC          :     stm32
C compiler  :     GCC

Object      :     List of the host commands

Project     :     CTI_YLX

Copyright   :     MIS-DC
*******************************************************************************/

#ifndef __RM1_COMMANDS_H__
#define __RM1_COMMANDS_H__


// G means GENERATE_TDMA_RESTART: Y(ES) N(O) (used only for SET commands)
// R means NEED_TDMA_RUNNING:     Y(ES) N(O) (used only for GET commands)
                                                 // G  R
#define CMD_GET_FIRMWARE_VERSION          0x11   //    N
                                                 //

#define CMD_GET_TEMPERATURE               0x17

                                                 //
#define CMD_SET_TIMESLOT_COUNT            0x20   // Y
#define CMD_GET_TIMESLOT_COUNT            0x21   //    N
                                                 //
#define CMD_SET_TIMESLOT_DURATION         0x22   // Y

#define CMD_GET_TIMESLOT_MIN_DURATION     0x25   //    Y
                                                 //
#define CMD_GET_PROTOCOL_STATE            0x27   //    N

#define CMD_SET_FREQUENCY                 0x2C   // Y
#define CMD_GET_FREQUENCY                 0x2D   //    N
                                                 //
#define CMD_SET_TIMESLOT_TYPE             0x3C   // Y
#define CMD_GET_TIMESLOT_TYPE             0x3D   //    N
                                                 //
#define CMD_CLEAR_TIMESLOT_MAX_VALUES     0x3E   // N
#define CMD_GET_TIMESLOT_MAX_VALUES       0x3F   //    N


#define CMD_GET_TIMESLOT_COUNT_MAX        0x2F   //    N
                                                 //
#define CMD_GET_LAST_RX_SYNC_INFO         0x31   //    Y
                                                 //
#define CMD_GET_LAST_TX_FRAME_INFO        0x33   //    Y
#define CMD_GET_LAST_RX_FRAME_INFO        0x37   //    Y
                                                 //
#define CMD_SET_PATTERN                   0x40   // Y
#define CMD_GET_PATTERN                   0x41   //    N
                                                 //
#define CMD_SET_ADDRESS                   0x44   // N
#define CMD_GET_ADDRESS                   0x45   //    N
                                                 //
#define CMD_SET_DEST_ADDRESS              0x4A   // N
#define CMD_GET_DEST_ADDRESS              0x4B   //    N
                                                 //
#define CMD_SET_GROUP                     0x4C   // N
#define CMD_GET_GROUP                     0x4D   //    N
                                                 //
#define CMD_SET_DEST_GROUP                0x4E   // N
#define CMD_GET_DEST_GROUP                0x4F   //    N
                                                 //
#define CMD_SET_ACK_MODE                  0x50   // Y
#define CMD_GET_ACK_MODE                  0x51   //    N

#define CMD_SET_RELAY                     0x52   // N
#define CMD_GET_RELAY                     0x53   //    ?

#define CMD_SET_ANTENNA_SELECTION         0x66   // N
#define CMD_GET_ANTENNA_SELECTION         0x67   //    N

//////////  F A C T O R Y  //////////////////////////////

#define CMD_UNLOCK_FACTORY_CMD            0x90

#define CMD_GET_RF_TEST_BER               0x93

#define CMD_SET_RF_TEST_MODE              0x96   // Y
#define CMD_GET_RF_TEST_MODE              0x97

#define CMD_GET_RSSI                      0x99

#define CMD_SET_FREQUENCY_CORRECTION      0x9A
#define CMD_GET_FREQUENCY_CORRECTION      0x9B

#define CMD_SET_RSSI_CALIBRATION          0x9C   // Y
#define CMD_GET_RSSI_CALIBRATION          0x9D

#define CMD_SAVE_FACTORY_PARAMETERS       0x9E

//////////////////////////////////////////////////////////

#define CMD_SET_SYNC_RX                   0xA0   // Y
                                                 //
#define CMD_SET_SYNC_RX_MODE              0xA2   // Y
#define CMD_GET_SYNC_RX_MODE              0xA3   //    N
                                                 //
#define CMD_SET_SYNC_RX_TIMESLOT          0xA4   // Y
#define CMD_GET_SYNC_RX_TIMESLOT          0xA5   //    N
                                                 //
#define CMD_SET_SYNC_RX_PERIOD            0xA6   // Y
#define CMD_GET_SYNC_RX_PERIOD            0xA7   //    N
                                                 //
#define CMD_SET_SYNC_RX_LISTEN_PERIOD     0xA8   // Y
#define CMD_GET_SYNC_RX_LISTEN_PERIOD     0xA9   //    N
                                                 //
#define CMD_SET_SYNC_RX_MISS_MAX          0xAA   // Y
#define CMD_GET_SYNC_RX_MISS_MAX          0xAB   //    N
                                                 //
#define CMD_SET_SYNC_RX_TRACK_MAX         0xAC   // Y
#define CMD_GET_SYNC_RX_TRACK_MAX         0xAD   //    N
                                                 //
#define CMD_SET_SYNC_TX                   0xB0   // Y
                                                 //
#define CMD_SET_SYNC_TX_MODE              0xB2   // Y
#define CMD_GET_SYNC_TX_MODE              0xB3   //    N
                                                 //
#define CMD_SET_SYNC_TX_TIMESLOT          0xB4   // Y
#define CMD_GET_SYNC_TX_TIMESLOT          0xB5   //    N
                                                 //
#define CMD_SET_SYNC_TX_PERIOD            0xB6   // Y
#define CMD_GET_SYNC_TX_PERIOD            0xB7   //    N
                                                 //
#define CMD_SET_TX_RETRY_COUNT            0x5C   // Y
#define CMD_GET_TX_RETRY_COUNT            0x5D   //    N
                                                 //
#define CMD_SET_HOST_BAUDRATE             0xC4   // N
#define CMD_GET_HOST_BAUDRATE             0xC5   //    N
                                                 //
#define CMD_SET_TX_TIMESLOT               0xC6   // N
#define CMD_GET_TX_TIMESLOT               0xC7   //    N
                                                 //
#define CMD_SET_TX_RETRY_RESTRICTION      0xC8   // N
#define CMD_GET_TX_RETRY_RESTRICTION      0xC9   //    N
                                                 //
#define CMD_SET_HOST_UART_SETTINGS        0xCC   // N
#define CMD_GET_HOST_UART_SETTINGS        0xCD   //    N
                                                 //
#define CMD_GET_TIMESLOT_MAX_PLOAD        0xCF   //    N

#define CMD_SET_GPIO0_SIGNAL              0xE0   // N
#define CMD_GET_GPIO0_SIGNAL              0xE1   //    N
#define CMD_SET_GPIO1_SIGNAL              0xE2   // N
#define CMD_GET_GPIO1_SIGNAL              0xE3   //    N
#define CMD_SET_GPIO2_SIGNAL              0xE4   // N
#define CMD_GET_GPIO2_SIGNAL              0xE5   //    N
#define CMD_SET_GPIO3_SIGNAL              0xE6   // N
#define CMD_GET_GPIO3_SIGNAL              0xE7   //    N

#define CMD_SET_RF_POWER                  0x60   // N
#define CMD_GET_RF_POWER                  0x61   //    N
                                                 //
#define CMD_SET_FAKE                      0x01   //               Implemented for RMSK GUI purpose, needed to enable rx tx fields in timeslot's frequencies
#define CMD_GET_FAKE                      0x02   //
                                                 //
#define CMD_SET_HOST_DATA_MODE            0xD0   // N
#define CMD_GET_HOST_DATA_MODE            0xD1   //    N
                                                 //
#define CMD_SEND_DATA                     0xD2   //    Y
#define IND_RECEIVED_DATA                 0xD3   //
#define CMD_SEND_ECHO_DATA                0xD4   //    Y
                                                 //
#define CMD_SEND_RELAY_DATA               0xD6   //    Y
                                                 //
                                                 //
#define CMD_SAVE_PARAMETERS               0xF2   // Y
#define CMD_LOAD_PARAMETERS               0xF4   // Y
#define CMD_LOAD_DEFAULT_PARAMETERS       0xF6   // Y
                                                 //

#define CMD_EXECUTE_DEV                   0xFD   //
#define CMD_SET_DEBUG_DATA                0xFE   //
#define CMD_GET_DEBUG_DATA                0xFF   //
                                                 //
#define IND_ERROR                         0x03   //


typedef enum {
  RM1_ERR_NO_ERROR            = 0x00, // No error
  RM1_ERR_INVALID_SIZE        = 0x02, // The CMD expects an other frame size
  RM1_ERR_INVALID_INDEX       = 0x03, // A CMD's argument used as index to select a parameter is out of range
  RM1_ERR_INVALID_ARGUMENT    = 0x04, // A CMD's argument to set a parameter is out of range
  RM1_ERR_TIMEOUT             = 0x05, // A timeout occured (announced data size not received in time)
  RM1_ERR_CONTEXT             = 0x06, // The current context doesn't allow the requested CMD execution
  RM1_ERR_INVALID_COMMAND     = 0x07, // The CMD is not defined

  RM1_ERR_PROTOCOL_NOT_READY  = 0x10,
  RM1_ERR_NOT_TX_CHANNEL      = 0x11,
  RM1_ERR_NOT_SYNCHRONIZED    = 0x12,
  RM1_ERR_FRAME_TOO_BIG       = 0x13,
  RM1_ERR_NO_FREE_BUFFER      = 0x14,
  RM1_ERR_DUTY_CYCLE_REACHED  = 0x15,
  RM1_ERR_INVALID_DESTINATION = 0x16,
  RM1_ERR_NO_RX_SYNC_SOURCE   = 0x17,
  RM1_ERR_DATA_UNAVAILABLE    = 0x18,

} rm1_error_t;


#endif // __RM1_COMMANDS_H__
