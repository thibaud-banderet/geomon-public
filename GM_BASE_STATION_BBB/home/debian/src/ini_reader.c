/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     05.12.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     ini_reader.c

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 object      :     Reads the ini config file
 
 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#include "ini_reader.h"

#include "ini.h"
#include "util.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define MATCH(s, n) strcmp(section, s) == 0 && strcmp(name, n) == 0
#define INI_READ_STRING(dest, src) {if (strlen(src) > sizeof(dest) - 1) {result = 0;} else {strncpy(dest, src, sizeof(dest));}}


static general_t* pGeneral;
static measure_t* pMeasure;
static ism_t* pIsm;
static ftp_t* pFtp;
static gps_reference_t* pGpsReference;
static rtklib_t* pRtklib;
static debug_t* pDebug;

static FILE* pFileIniErr = NULL;


static int ini_read_uint8_t(uint8_t* pDest, const char* src) {
  uint8_t dest;
  long int temp;
  temp = strtol(src, NULL, 10);
  dest = (uint8_t)temp;

  if (dest == temp) {
    *pDest = dest;
    return true;
  }
  return false;
}


static int ini_read_uint16_t(uint16_t* pDest, const char* src) {
  uint16_t dest;
  long int temp;
  temp = strtol(src, NULL, 10);
  dest = (uint16_t)temp;

  if (dest == temp) {
    *pDest = dest;
    return true;
  }
  return false;
}


static int ini_read_uint64_t(uint64_t* pDest, const char* src) {
  uint64_t dest;
  unsigned long long int temp;
  temp = strtoull(src, NULL, 10);
  dest = (uint64_t)temp;

  if (dest == temp) {
    *pDest = dest;
    return true;
  }
  return false;
}


void ini_reader_use_default(void) {
  pGeneral->wakeupPeriodInMinutes = GENERAL_WAKEUP_PERIOD_IN_MINUTES_DEFAULT;
  pGeneral->unixEpochTime = BUILD_UNIX_EPOCH_TIME;

  pMeasure->sessionDurationInMinutes = MEASURE_SESSION_DURATION_IN_MINUTES_DEFAULT;
  pMeasure->constellations = MEASURE_CONSTELLATIONS_DEFAULT;
  pMeasure->syncOnUnixTimestamp = MEASURE_SYNC_ON_UNIX_TIMESTAMP_DEFAULT;
  pMeasure->syncShiftInMinutes = MEASURE_SYNC_SHIFT_IN_MINUTES_DEFAULT;

  pIsm->multicastTxCount = ISM_MULTICAST_TX_COUNT;

  strncpy(pFtp->baseUrl, FTP_BASE_URL_DEFAULT, sizeof(pFtp->baseUrl));
  pFtp->port = FTP_PORT_DEFAULT;
  strncpy(pFtp->userPwd, FTP_USERPWD_DEFAULT, sizeof(pFtp->userPwd));
  pFtp->connectionTimeoutSeconds = FTP_CONNECTION_TIMEOUT_SECONDS_DEFAULT;
  pFtp->updated = false;

  pGpsReference->gpsModule = GPS_REFERENCE_GPS_MODULE_DEFAULT;
  strncpy(pGpsReference->latitude, GPS_REFERENCE_LATITUDE_DEFAULT, sizeof(pGpsReference->latitude));
  strncpy(pGpsReference->longitude, GPS_REFERENCE_LONGITUDE_DEFAULT, sizeof(pGpsReference->longitude));
  strncpy(pGpsReference->altitude, GPS_REFERENCE_ALTITUDE_DEFAULT, sizeof(pGpsReference->altitude));

  pRtklib->treatmentMaxInMinutes = RTKLIB_TREATMENT_MAX_IN_MINUTES_DEFAULT;

  pDebug->logFileEnable = DEBUG_LOG_FILE_ENABLED_DEFAULT;
  pDebug->storeBinrToSD = DEBUG_STORE_BINR_TO_SD_DEFAULT;
  pDebug->storeBinrToFtp = DEBUG_STORE_BINR_TO_FTP_DEFAULT;
  pDebug->storeScreenlogToFtp = DEBUG_STORE_SCREENLOG_TO_FTP_DEFAULT;
  pDebug->convbinTimeoutInSeconds = DEBUG_CONVBIN_TIMEOUT_IN_SECONDS_DEFAULT;
  pDebug->rnx2rtkpTimeoutInMinutes = DEBUG_RNX2RTKP_TIMEOUT_IN_MINUTES_DEFAULT;
  pDebug->uploadTimeoutInSeconds = DEBUG_UPLOAD_TIMEOUT_IN_SECONDS_DEFAULT;

  pDebug->resetGPS = DEBUG_RESET_GPS_DEFAULT;
  pDebug->resetBase = DEBUG_RESET_BASE_DEFAULT;
}


void ini_reader_set_destination(general_t* pGeneralNew, measure_t* pMeasureNew, ism_t* pIsmNew, ftp_t* pFtpNew, gps_reference_t* pGpsReferenceNew, rtklib_t* pRtklibNew, debug_t* pDebugNew) {
  pGeneral = pGeneralNew;
  pMeasure = pMeasureNew;
  pIsm = pIsmNew;
  pFtp = pFtpNew;
  pGpsReference = pGpsReferenceNew;
  pRtklib = pRtklibNew;
  pDebug = pDebugNew;
}


int ini_reader(void* user, const char* section, const char* name, const char* value) {
  FILE* pFileIniErr;

  int result = 1;
  int unused = 0;

  pFileIniErr = user;

  dev_printf("Section: %s\n", section);
  dev_printf("Name: %s\n", name);
  dev_printf("Value: %s\n", value);
  
  if (MATCH("GENERAL", "WAKEUP_PERIOD_IN_MINUTES")) {
    if (value) {
      result = ini_read_uint16_t(&pGeneral->wakeupPeriodInMinutes, value);
      // Disallow > 10 days period
      if (pGeneral->wakeupPeriodInMinutes > 10*24*60) {
        result = 0;
      }
    } else {
      result = 0;
    }

  } else if (MATCH("GENERAL", "UNIX_EPOCH_TIME")) {
    if (value) {
      result = ini_read_uint64_t(&pGeneral->unixEpochTime, value);
    } else {
      result = 0;
    }

  } else if (MATCH("MEASURE", "SESSION_DURATION_IN_MINUTES")) {
    if (value) {
      result = ini_read_uint8_t(&pMeasure->sessionDurationInMinutes, value);
    } else {
      result = 0;
    }

  } else if (MATCH("MEASURE", "SYNC_ON_UNIX_TIMESTAMP")) {
    result = ini_read_uint8_t(&pMeasure->syncOnUnixTimestamp, value);

  } else if (MATCH("MEASURE", "SYNC_SHIFT_IN_MINUTES")) {
    result = ini_read_uint16_t(&pMeasure->syncShiftInMinutes, value);

  } else if (MATCH("MEASURE", "GPS_FREQUENCIES")) {
    if (value) {
      uint8_t temp_value = 1;
      result = ini_read_uint8_t(&temp_value, value);
      if (result == 1) {
        if (temp_value != 0 && temp_value != 1 && temp_value != 3) {
          result = 0;
        } else {
          pMeasure->constellations = (pMeasure->constellations & 0b00011100) | temp_value;
        }
      }
    } else {
      result = 0;
    }

  } else if (MATCH("MEASURE", "GAL_FREQUENCIES")) {
    if (value) {
      uint8_t temp_value = 1;
      result = ini_read_uint8_t(&temp_value, value);
      if (result == 1) {
        if (temp_value != 0 && temp_value != 1) {
          result = 0;
        } else {
          pMeasure->constellations = (pMeasure->constellations & 0b00001011) | (temp_value << 2);
        }
      }
    } else {
      result = 0;
    }

  } else if (MATCH("MEASURE", "GLO_FREQUENCIES")) {
    if (value) {
      uint8_t temp_value = 1;
      result = ini_read_uint8_t(&temp_value, value);
      if (result == 1) {
        if (temp_value != 0 && temp_value != 1) {
          result = 0;
        } else {
          pMeasure->constellations = (pMeasure->constellations & 0b00000111) | (temp_value << 3);
        }
      }
    } else {
      result = 0;
    }

  } else if (MATCH("ISM", "MULTICAST_TX_COUNT")) {
    result = ini_read_uint8_t(&pIsm->multicastTxCount, value);

  } else if (MATCH("FTP", "BASE_URL")) {
    uint8_t size;
    char baseUrl[256];

    INI_READ_STRING(baseUrl, value);

    dev_printf("Was %s\n", baseUrl);

    if ((strstr(baseUrl, "ftp://") != baseUrl) &&
        (strlen("ftp://") + strlen(baseUrl) + 1 <= sizeof(pFtp->baseUrl))) {
      strcpy(pFtp->baseUrl, "ftp://");
    } else {
      strcpy(pFtp->baseUrl, "");
    }
    strcat(pFtp->baseUrl, baseUrl);

    size = strlen(pFtp->baseUrl);
    if ((size < sizeof(pFtp->baseUrl) - 2) &&
        (pFtp->baseUrl[size - 1] != '/')) {
      pFtp->baseUrl[size] = '/';
      pFtp->baseUrl[size + 1] = 0;
    }

    pFtp->updated = true;
  } else if (MATCH("FTP", "PORT")) {
    result = ini_read_uint16_t(&pFtp->port, value);
    pFtp->updated = result;
  } else if (MATCH("FTP", "USERPWD")) {
    INI_READ_STRING(pFtp->userPwd, value);
    pFtp->updated = true;
  } else if (MATCH("FTP", "CONNECTION_TIMEOUT_SECONDS")) {
    result = ini_read_uint8_t(&pFtp->connectionTimeoutSeconds, value);
    pFtp->updated = result;

  } else if (MATCH("GPS_REFERENCE", "GPS_MODULE")) {
    result = ini_read_uint8_t(&pGpsReference->gpsModule, value);
  } else if (MATCH("GPS_REFERENCE", "LATITUDE")) {
    INI_READ_STRING(pGpsReference->latitude, value);
  } else if (MATCH("GPS_REFERENCE", "LONGITUDE")) {
    INI_READ_STRING(pGpsReference->longitude, value);
  } else if (MATCH("GPS_REFERENCE", "ALTITUDE")) {
    INI_READ_STRING(pGpsReference->altitude, value);

  } else if (MATCH("RTKLIB", "TREATMENT_MAX_IN_MINUTES")) {
    result = ini_read_uint8_t(&pRtklib->treatmentMaxInMinutes, value);

  } else if (MATCH("DEBUG", "LOG_FILE_ENABLE")) {
    result = ini_read_uint8_t(&pDebug->logFileEnable, value);
  } else if (MATCH("DEBUG", "NON_CONTINUOUS_STORE_BINR_TO_SD")) {
    result = ini_read_uint8_t(&pDebug->storeBinrToSD, value);
  } else if (MATCH("DEBUG", "NON_CONTINUOUS_STORE_BINR_TO_FTP")) {
    result = ini_read_uint8_t(&pDebug->storeBinrToFtp, value);
  } else if (MATCH("DEBUG", "STORE_SCREENLOG_TO_FTP")) {
    result = ini_read_uint8_t(&pDebug->storeScreenlogToFtp, value);
  } else if (MATCH("DEBUG", "CONVBIN_TIMEOUT_IN_SECONDS")) {
    result = ini_read_uint8_t(&pDebug->convbinTimeoutInSeconds, value);
  } else if (MATCH("DEBUG", "RNX2RTKP_TIMEOUT_IN_MINUTES")) {
    result = ini_read_uint8_t(&pDebug->rnx2rtkpTimeoutInMinutes, value);
  } else if (MATCH("DEBUG", "UPLOAD_TIMEOUT_IN_SECONDS")) {
    result = ini_read_uint8_t(&pDebug->uploadTimeoutInSeconds, value);
  } else if (MATCH("DEBUG", "RESET_GPS")) {
    result = ini_read_uint8_t(&pDebug->resetGPS, value);
  } else if (MATCH("DEBUG", "RESET_BASE")) {
    result = ini_read_uint8_t(&pDebug->resetBase, value);
  } else {
    unused = 1;
  }

  if (result) {
    if (unused) {
      // Do not return a failure, unused parameters cause no issues
      // and allow for backwards compatibility when removing parameters
      dev_printf("Unused parameter, ignoring and continuing\n");
    }
  } else {
    if (pFileIniErr) {
      fprintf(pFileIniErr, "FAILED: %s, %s = %s\n", section, name, value);
    }
    dev_printf("Read failed\n");
  }

  dev_printf("-------------------------\n");

  return result;
}


bool ini_reader_parse(char* configFilename, char* errorFilename) {
  int lineError;
  pFileIniErr = fopen(errorFilename, "w");

  general_t oldGeneral = *pGeneral;
  measure_t oldMeasure = *pMeasure;
  ism_t oldIsm = *pIsm;
  ftp_t oldFtp = *pFtp;
  gps_reference_t oldGpsReference = *pGpsReference;
  rtklib_t oldRtklib = *pRtklib;
  debug_t oldDebug = *pDebug;

  lineError = ini_parse(configFilename, ini_reader, pFileIniErr);
  if (lineError) {
    *pGeneral = oldGeneral;
    *pMeasure = oldMeasure;
    *pIsm = oldIsm;
    *pFtp = oldFtp;
    *pGpsReference = oldGpsReference;
    *pRtklib = oldRtklib;
    *pDebug = oldDebug;
    dev_printf("Error at line %d, no value is changed\n", lineError);
  }

  fclose(pFileIniErr);

  return lineError == 0;
}