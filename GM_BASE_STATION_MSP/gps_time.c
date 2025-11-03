/***********************************************************************************
Author      :     Banderet Thibaud
Date        :     31.10.2024
Filename    :     gps_time.c

uC          :     MSP430 family f2xx
C compiler  :     IAR Embedded Workbench

Object      :     GPS time

Project     :     GEOMON

Copyright   :     MIS-DC
************************************************************************************/

#include "gps_time.h"

#include <string.h>
#include <time.h>


// from ublox.c
static uint16_t u2(unsigned char* p) {
  uint16_t u; 
  memcpy(&u, p, 2); 
  return u;
}


// from ublox.c
static double r8(unsigned char* p) {
  double r; 
  memcpy(&r, p, 8); 
  return r;
}


// Converts week and tow in gps time from UNIX epoch [s]
static uint32_t gpst2time(int16_t week, double sec) {
    uint32_t time = 315964800; //  GMT: Sun, 06 Jan 1980 00:00:00 GMT

    time += 86400*7*week + sec;
    return time;
}


// modified version of "static int decode_xf5raw(raw_t* raw)" from rtklib nvs.c
static uint32_t decode_xf5raw(uint8_t* p) {
  double dTowUtc;
  double dTowGps;
  double gpsUtcTimescale;
  uint16_t week;

  dTowUtc = r8(p);
  week = u2(p + 8);
  gpsUtcTimescale = r8(p + 10);

  dTowGps = dTowUtc + gpsUtcTimescale;
  return gpst2time(week, dTowGps*0.001);
}


// modified version of "static int decode_rxmrawx(raw_t* raw)" from rtklib ublox.c
static uint32_t decode_rxmrawx(uint8_t* p) {
  double tow;
  uint16_t week;

  tow = r8(p);
  week = u2(p + 8);
  
  return gpst2time(week, tow);
}


uint32_t gps_time_get(uint8_t* data) {
  uint8_t decoded[27];
  uint8_t* pSrc;
  
  if ((data[0] == 0x10) && (data[1] == 0xF5)) {
    // Decode BINR frame by removing one of double 0x10 in data  
    pSrc = &data[2];
    for (uint8_t i = 0; i < sizeof(decoded); i++) {
      decoded[i] = *pSrc++;
      if (*pSrc == 0x10) {
        pSrc++;
      }
    }
    return decode_xf5raw(decoded);
  } else if ((data[0] == 0xb5) && (data[1] == 0x62) && (data[2] == 0x02) && (data[3] == 0x15)) {
    // Only decode time if we have at least five satellite measures, this is a way of avoiding (most if not all) invalid values
    if (data[17] >= 5) {
      return decode_rxmrawx(&data[6]);
    } else {
      return 0;
    }
  } else {
    return 0;
  }
}