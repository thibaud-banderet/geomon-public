/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     07.08.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     gm_base_station_bbb.c

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Main program

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#include "gm_base_station_bbb.h"

#include "bbb_commands.h"
#include "ftp.h"
#include "ftp_task.h"
#include "host_interface.h"
#include "ini_reader.h"
#include "util.h"
#include "sd.h"
#include "timer.h"

#include <ctype.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>


#define INFORMATION_FILENAME "rxInfo" // Contains all IND_INFORMATION frames
#define GPS_LOG_FILENAME "rx_log"  // Contains all IND_NVS_PART and IND_UBX_PART frames as well as interpretation information
#define RECEIVED_GPS_FILENAME "rxNVS" // Contains unwrapped NVS or UBX frames depending on the rover

#define SIZE_INDEX 0
#define CMD_INDEX  1
#define ARG_INDEX  2
#define IND_PARAM_UINT8_T(paramIndex, paramVal) {indParameter[SIZE_INDEX] = 3; indParameter[ARG_INDEX + 0] = (paramIndex); indParameter[ARG_INDEX + 1] = (paramVal); }
#define IND_PARAM_UINT16_T(paramIndex, paramVal) {indParameter[SIZE_INDEX] = 4; indParameter[ARG_INDEX + 0] = (paramIndex); indParameter[ARG_INDEX + 1] = (paramVal) >> 8; indParameter[ARG_INDEX + 2] = (uint8_t)(paramVal);}
#define IND_PARAM_UINT32_T(paramIndex, paramVal) {indParameter[SIZE_INDEX] = 6; indParameter[ARG_INDEX + 0] = (paramIndex); indParameter[ARG_INDEX + 1] = (paramVal) >> 24; indParameter[ARG_INDEX + 2] = (paramVal) >> 16; indParameter[ARG_INDEX + 3] = (paramVal) >> 8; indParameter[ARG_INDEX + 4] = (uint8_t)(paramVal);}

#define INI_WRITE_UINT8_T(x, y) fprintf(pFileIni, "%s=%u\n", (x), (y));
#define INI_WRITE_UINT16_T(x, y) fprintf(pFileIni, "%s=%u\n", (x), (y));
#define INI_WRITE_UINT32_T(x, y) fprintf(pFileIni, "%s=%lu\n", (x), (y));
#define INI_WRITE_UINT64_T(x, y) fprintf(pFileIni, "%s=%llu\n", (x), (y));
#define INI_WRITE_STRING(x, y) fprintf(pFileIni, "%s=%s\n", (x), (y));

#define FRAME_SIZE_INDEX         0
#define FRAME_CMD_INDEX          1
#define FRAME_GPS_ID_INDEX       2
#define FRAME_SESSION_MSB_INDEX  3
#define FRAME_SESSION_LSB_INDEX  4
#define FRAME_NUMBER_MSB_INDEX   5
#define FRAME_NUMBER_LSB_INDEX   6
#define FRAME_FRAG_INDEX         7
#define FRAME_GPS_INDEX          8


typedef enum {
  NVS = 0,
  UBX = 1,
} rx_type_t;


typedef struct {
  int file;
  rx_type_t type;
  uint8_t buffer[GPS_DATA_FRAME_MAX_COUNT];
  uint16_t writeIndex;
  uint16_t frameNumber;
  uint8_t fragmentNumber;
} rx_gps_t;


static rx_gps_t rxGps[GPS_MAX_COUNT] = {0};


typedef enum {
  GET_FTP_NONE,
  GET_FTP_EXE,
  GET_FTP_ARCHIVE,
  GET_FTP_CONFIG,
  GET_FTP_WAIT,
} get_from_ftp_t;


static bool isRtkReferencePresent = false;

// rx files
static int rxLogFile = 0;
static FILE* rxInfoFile = 0;

// Commands
static uint8_t indTreatmentEnd[] = { 0x03, IND_TREATMENT_END, 0x00, 0x00 };
static const uint8_t indEventAwake[] = { 0x01, IND_EVENT_AWAKE };
static const uint8_t indParametersEnd[] = { 0x01, IND_PARAMETERS_END };
static uint8_t indParameter[] = { 0x04, IND_PARAMETER, 0, 0, 0 };

static uint8_t myMac[6] = {0};
static char stationName[32] = "NO_NAME";
static uint16_t currentSession = 0;
static char currentSessionUtc[30] = "140101_000000_";

static uint32_t sdAvailableSize = 0;

static bool isTimeCorrect = false;

static uint8_t differedResponse = 0;

static uint8_t configNumber = 0;
static general_t general;
static measure_t measure;
static ism_t ism;
static ftp_t ftp;
static gps_reference_t gpsReference;
static rtklib_t rtklib;
static debug_t debug;

static buffer_t hostRxBuffer = {0};

static volatile bool quit = false;

static volatile get_from_ftp_t getFromFtp = GET_FTP_NONE;  


static void rx_log(gps_info_t info) {
  uint8_t cmd[] = { 0x07, IND_LOG, 0xFF, 0xFF, 0xFF, 0xFF, info, 0xFF };
  if (rxLogFile) {
    write(rxLogFile, cmd, cmd[0] + 1);
  }
}


static void rx_open_empty_files(void) {
  char filename[128];
  dev_printf("Creating rx files...\n");

  for (uint8_t i = 0; i < GPS_MAX_COUNT; i++) {
    sprintf(filename, "%s/%05d_%s_GPS%d", RECEIVED_ABS_PATH, currentSession, RECEIVED_GPS_FILENAME, i);
    rxGps[i].file = open(filename, O_WRONLY | O_CREAT | O_TRUNC);
  }

  if (debug.logFileEnable) {
    sprintf(filename, "%s/%05d_%s", RECEIVED_ABS_PATH, currentSession, GPS_LOG_FILENAME);
    rxLogFile = open(filename, O_WRONLY | O_CREAT | O_TRUNC);

    if (rxLogFile) {
      rx_log(INFO_BEGIN);
    }
  } else {
    rxLogFile = 0;
  }

  sprintf(filename, "%s/%05d_%s", RECEIVED_ABS_PATH, currentSession, INFORMATION_FILENAME);

  rxInfoFile = 0;
  rxInfoFile = fopen(filename, "w");
  dev_printf("Created rx files !\n");
}


static void rx_close_files(void) {
  dev_printf("Closing rx files...\n");

  for (uint8_t i = 0; i < GPS_MAX_COUNT; i++) {
    close(rxGps[i].file);
  }

  if (rxLogFile) {
    close(rxLogFile);
  }

  fclose(rxInfoFile);
  dev_printf("Closed rx files !\n");
}


static void rx_init(void) {
  for (uint8_t i = 0; i < GPS_MAX_COUNT; i++) {
    rxGps[i].writeIndex = 0;
    rxGps[i].frameNumber = -1;
    rxGps[i].fragmentNumber = 0;
  }
}


static bool rx_buffer_has_nvs_start(uint8_t gpsId) {
  // Second byte cannot be 0x10 or 0x03 either
  return ((rxGps[gpsId].writeIndex > 1) && (rxGps[gpsId].buffer[0] == 0x10) && (rxGps[gpsId].buffer[1] != 0x10) && (rxGps[gpsId].buffer[1] != 0x03));
}


static bool rx_buffer_has_nvs_stop(uint8_t gpsId) {
  if (!((rxGps[gpsId].writeIndex > 2) && (rxGps[gpsId].buffer[rxGps[gpsId].writeIndex - 2] == 0x10) && (rxGps[gpsId].buffer[rxGps[gpsId].writeIndex - 1] == 0x03))) {
    return 0;
  }
  // Handle cases where 0x10s happen right before 0x10 0x03
  uint16_t i = 3;
  while(rxGps[gpsId].buffer[rxGps[gpsId].writeIndex - i] == 0x10) {
    i++;
  }
  return (i % 2);
}


static bool rx_is_buffer_nvs_ok(uint8_t gpsId) {
  return rx_buffer_has_nvs_start(gpsId) && rx_buffer_has_nvs_stop(gpsId);
}


static bool rx_buffer_has_ubx_start(uint8_t gpsId) {
  return ((rxGps[gpsId].writeIndex > 1) && 
          (rxGps[gpsId].buffer[0] == 0xb5) && 
          (rxGps[gpsId].buffer[1] == 0x62));
}


// The UBX checksum is defined in the interface description
// It follows the Fletcher's checksum algorithm
static bool rx_buffer_is_ubx_checksum_ok(uint8_t gpsId) {
  if (rxGps[gpsId].writeIndex < 8) {
    return false;
  }

  uint8_t checksum_a = 0;
  uint8_t checksum_b = 0;
  for (uint16_t i = 2; i < rxGps[gpsId].writeIndex - 2; i++) {
    checksum_a += rxGps[gpsId].buffer[i];
    checksum_b += checksum_a;
  }
  return (checksum_a == rxGps[gpsId].buffer[rxGps[gpsId].writeIndex - 2]) && (checksum_b == rxGps[gpsId].buffer[rxGps[gpsId].writeIndex - 1]);
}


static bool rx_buffer_is_ubx_length_ok(uint8_t gpsId) {
  // The length in the UBX frame only accounts for payload length so we remove 8 from writeIndex
  return ((rxGps[gpsId].writeIndex >= 8) && ((rxGps[gpsId].writeIndex - 8) == (rxGps[gpsId].buffer[4] + (rxGps[gpsId].buffer[5] << 8))));
}


static bool rx_is_buffer_ubx_ok(uint8_t gpsId) {
  return rx_buffer_has_ubx_start(gpsId) && rx_buffer_is_ubx_checksum_ok(gpsId) && rx_buffer_is_ubx_length_ok(gpsId);
}


static void rx_write_buffer_to_file(uint8_t gpsId) {
  if (!rxGps[gpsId].writeIndex) {
    return;
  }

  if ((rxGps[gpsId].writeIndex > 3) &&
      (rxGps[gpsId].writeIndex < GPS_DATA_FRAME_MAX_COUNT)) {
    if (rx_is_buffer_nvs_ok(gpsId)) {
      rxGps[gpsId].type = NVS;
      dev_printf("Writing NVS frame of %d bytes to GPS%d file\n", rxGps[gpsId].writeIndex, gpsId);
      write(rxGps[gpsId].file, rxGps[gpsId].buffer, rxGps[gpsId].writeIndex);
      rxGps[gpsId].writeIndex = 0;
      rx_log(INFO_BUFFER_NVS_OK_WRITTEN_TO_FILE);
    } else if (rx_is_buffer_ubx_ok(gpsId)) {
      rxGps[gpsId].type = UBX;
      dev_printf("Writing UBX frame of %d bytes to GPS%d file\n", rxGps[gpsId].writeIndex, gpsId);
      write(rxGps[gpsId].file, rxGps[gpsId].buffer, rxGps[gpsId].writeIndex);
      rxGps[gpsId].writeIndex = 0;
      rx_log(INFO_BUFFER_UBX_OK_WRITTEN_TO_FILE);
    }
  } else {
    dev_printf("Detected incomplete GPS frame of %d bytes from GPS%d\n", rxGps[gpsId].writeIndex, gpsId);
    rx_log(INFO_BUFFER_BAD_GPS_DISCARDED);
    return;
  }
}


static void prepare_for_rtklib(void) {
  rx_close_files();
  sync();
  dev_printf("Preparing to run RTKLIB...\n");

  dir_files_delete_empty_files(RECEIVED_ABS_PATH);

  get_utc_string(currentSessionUtc);
  dir_files_rename_with_prefix(RECEIVED_ABS_PATH, currentSessionUtc);
  sync();

  // Move files rxInfo and log (if any) to make them being copied to store SD and store FTP
  dir_files_move_matching_files(CALCSTAT_ABS_PATH, RECEIVED_ABS_PATH, INFORMATION_FILENAME);
  dir_files_move_matching_files(CALCSTAT_ABS_PATH, RECEIVED_ABS_PATH, GPS_LOG_FILENAME);

  dir_files_move(CONVBIN_ABS_PATH, RECEIVED_ABS_PATH, true);
  sync();
  dev_printf("Ready to run RTKLIB on GNSS data !\n");
}


static void rx_decode(uint8_t* frame) {
  bool writeToBuffer = false;
  uint8_t frameSize = frame[FRAME_SIZE_INDEX] - 7;
  uint8_t gpsId = frame[FRAME_GPS_ID_INDEX];
  uint16_t frameSession = (frame[FRAME_SESSION_MSB_INDEX] << 8) + frame[FRAME_SESSION_LSB_INDEX];
  uint16_t frameNumber = (frame[FRAME_NUMBER_MSB_INDEX] << 8) + frame[FRAME_NUMBER_LSB_INDEX];
  uint8_t fragment = frame[FRAME_FRAG_INDEX];

  dev_printf("Decoding rx frame for GPS ID = %d, Session = %d\n"
  "Frame Number = %d, Fragment Number = %d, Size = %d\n", gpsId, frameSession, frameNumber, fragment, frameSize);

  if (rxLogFile) {
    write(rxLogFile, frame, frame[FRAME_SIZE_INDEX] + 1);
  }

  if (gpsId > GPS_MAX_COUNT) {
    dev_printf("Data discarded: GPS ID > GPS_MAX_COUNT (%d > %d)\n", gpsId, GPS_MAX_COUNT);
    rx_log(INFO_GPS_ID_TOO_BIG);
    return;
  } 
  else if (frameSession != currentSession) {
    dev_printf("Data discarded: Frame session different from current (%d != %d)\n", frameSession,  currentSession);
    rx_log(INFO_BAD_FRAME_SESSION);
    return;
  }

  // Default behaviour is to store each fragment in rxGps[].buffer
  // When the frameNumber changes, data already stored in rxGps[].buffer is verified conform (begins with 0x10 and ends with 0x03 0x10) and stored in file.
  // Then current frame is tested and if ok, stored in rxGps[].buffer
  if (rxGps[gpsId].frameNumber != frameNumber) {
    if (fragment == 0) {
      rxGps[gpsId].frameNumber = frameNumber;
      rxGps[gpsId].fragmentNumber = 0;
      rxGps[gpsId].writeIndex = 0;
      writeToBuffer = true;

      rx_log(INFO_NEW_FRAME_DETECTED_FRAG0_WRITE_TO_BUFFER);

    } else {
      dev_printf("First fragment miss detected\n");

      rx_log(INFO_NEW_FRAME_DETECTED_FRAG_MISS_DISCARDED);
    }
  } else {
    if (fragment == rxGps[gpsId].fragmentNumber + 1) {
      rxGps[gpsId].fragmentNumber++;
      writeToBuffer = true;

      rx_log(INFO_SAME_FRAME_FOLLOWING_FRAG_WRITE_TO_BUFFER);

    } else {
      dev_printf("Fragment miss detected\n");

      rx_log(INFO_SAME_FRAME_MISSING_FRAG_DETECTED_DISCARDED);
    }
  }

  if (writeToBuffer) {
    if (rxGps[gpsId].writeIndex + frameSize <= GPS_DATA_FRAME_MAX_COUNT) {
      memcpy(&rxGps[gpsId].buffer[rxGps[gpsId].writeIndex], &frame[FRAME_GPS_INDEX], frameSize);
      rxGps[gpsId].writeIndex += frameSize;

      if (rx_buffer_has_nvs_stop(gpsId) || rx_buffer_is_ubx_length_ok(gpsId)) {
        dev_printf("End of NVS/UBX frame detected\n");
        rx_write_buffer_to_file(gpsId);
      }
    } else {
      dev_printf("Error: Total frame size exceeds GPS_DATA_FRAME_MAX_COUNT (%d)\n", GPS_DATA_FRAME_MAX_COUNT);
      TRAP();
    }
  }
}


static void ini_write(void) {
  FILE* pFileIni = NULL;
  char filepath[256];

  char systemCmd[512] = "";
  snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,rw %s %s", FS_PATH_RO, FS_PATH_RO);
  system(systemCmd);
  sprintf(filepath, "%s/%s", LOCAL_ABS_PATH_RO, CONFIG_FILENAME);
  dev_printf("Saving current parameters for next boot in %s\n", filepath);
  pFileIni = fopen(filepath, "w");

  if (pFileIni) {
    fprintf(pFileIni, "; GEOMON PARAMETERS FILE\n");
    fprintf(pFileIni, "; Do not modify, automatically generated by %s\n", SOFTWARE_VERSION);

    fprintf(pFileIni, "[GENERAL]\n");
    INI_WRITE_UINT16_T("WAKEUP_PERIOD_IN_MINUTES", general.wakeupPeriodInMinutes);
    INI_WRITE_UINT64_T("UNIX_EPOCH_TIME", general.unixEpochTime);

    fprintf(pFileIni, "[MEASURE]\n");
    INI_WRITE_UINT8_T("SESSION_DURATION_IN_MINUTES", measure.sessionDurationInMinutes);
    INI_WRITE_UINT8_T("GPS_FREQUENCIES", measure.constellations & 3);
    INI_WRITE_UINT8_T("GAL_FREQUENCIES", (measure.constellations >> 2) & 1);
    INI_WRITE_UINT8_T("GLO_FREQUENCIES", (measure.constellations >> 3) & 1);
    INI_WRITE_UINT8_T("SYNC_ON_UNIX_TIMESTAMP", measure.syncOnUnixTimestamp);
    INI_WRITE_UINT16_T("SYNC_SHIFT_IN_MINUTES", measure.syncShiftInMinutes);

    fprintf(pFileIni, "[ISM]\n");
    INI_WRITE_UINT8_T("MULTICAST_TX_COUNT", ism.multicastTxCount);

    fprintf(pFileIni, "[FTP]\n");
    INI_WRITE_STRING("BASE_URL", ftp.baseUrl);
    INI_WRITE_UINT16_T("PORT", ftp.port);
    INI_WRITE_STRING("USERPWD", ftp.userPwd);
    INI_WRITE_UINT8_T("CONNECTION_TIMEOUT_SECONDS", ftp.connectionTimeoutSeconds);

    fprintf(pFileIni, "[GPS_REFERENCE]\n");
    INI_WRITE_UINT8_T("GPS_MODULE", gpsReference.gpsModule);
    INI_WRITE_STRING("LATITUDE", gpsReference.latitude);
    INI_WRITE_STRING("LONGITUDE", gpsReference.longitude);
    INI_WRITE_STRING("ALTITUDE", gpsReference.altitude);

    fprintf(pFileIni, "[RTKLIB]\n");
    INI_WRITE_UINT8_T("TREATMENT_MAX_IN_MINUTES", rtklib.treatmentMaxInMinutes);

    fprintf(pFileIni, "[DEBUG]\n");
    INI_WRITE_UINT8_T("LOG_FILE_ENABLE", debug.logFileEnable);
    INI_WRITE_UINT8_T("NON_CONTINUOUS_STORE_BINR_TO_SD", debug.storeBinrToSD);
    INI_WRITE_UINT8_T("NON_CONTINUOUS_STORE_BINR_TO_FTP", debug.storeBinrToFtp);
    INI_WRITE_UINT8_T("STORE_SCREENLOG_TO_FTP", debug.storeScreenlogToFtp);
    INI_WRITE_UINT8_T("CONVBIN_TIMEOUT_IN_SECONDS", debug.convbinTimeoutInSeconds);
    INI_WRITE_UINT8_T("RNX2RTKP_TIMEOUT_IN_MINUTES", debug.rnx2rtkpTimeoutInMinutes);
    INI_WRITE_UINT8_T("UPLOAD_TIMEOUT_IN_SECONDS", debug.uploadTimeoutInSeconds);

    // Do not save RESET_GPS and RESET_BASE so they only trigger once when the new ini file is read

    fflush(pFileIni);
    fclose(pFileIni);
  } else {
    dev_printf("Could not create a file to write to...\n");
  }

  if (debug.resetBase) {
    dir_files_delete_all_files(STOREFTP_ABS_PATH_RO);
  }

  snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,ro %s %s", FS_PATH_RO, FS_PATH_RO);
  system(systemCmd);
}


static bool host_send_cmd(const uint8_t* cmd) {
  buffer_t* txBuffer;

  txBuffer = host_interface_get_write_buffer();
  if (txBuffer != NULL ) {
    txBuffer->size = cmd[0] + 1;
    memcpy(txBuffer->data, cmd, txBuffer->size);

    dev_printf("HOST TX: (%d bytes)\n", txBuffer->size);
    print_hex(txBuffer->data, txBuffer->size);
    host_interface_send_write_buffer(txBuffer);

    return true;
  }
  return false;
}


static void send_host_parameters(void) {
  IND_PARAM_UINT16_T(PARAM_WAKEUP_PERIOD_IN_MINUTES, general.wakeupPeriodInMinutes);
  while (!host_send_cmd(indParameter)) {
    usleep(10000);
  }
  dev_printf("HOST TX: PARAMETER GENERAL WAKEUP_PERIOD_IN_MINUTES = %d\n", general.wakeupPeriodInMinutes);

  IND_PARAM_UINT8_T(PARAM_SESSION_DURATION_IN_MINUTES, measure.sessionDurationInMinutes);
  while (!host_send_cmd(indParameter)) {
    usleep(10000);
  }
  dev_printf("HOST TX: PARAMETER MEASURE SESSION_DURATION_IN_MINUTES = %d\n", measure.sessionDurationInMinutes);

  IND_PARAM_UINT8_T(PARAM_CONSTELLATIONS, measure.constellations);
  while (!host_send_cmd(indParameter)) {
    usleep(10000);
  }
  dev_printf("HOST TX: PARAMETER MEASURE CONSTELLATIONS = %d\n", measure.constellations);

  IND_PARAM_UINT8_T(PARAM_MULTICAST_TX_COUNT, ism.multicastTxCount);
  while (!host_send_cmd(indParameter)) {
    usleep(10000);
  }
  dev_printf("HOST TX: PARAMETER ISM MULTICAST_TX_COUNT = %d\n", ism.multicastTxCount);

  IND_PARAM_UINT8_T(PARAM_BBB_TREAT_MAX_IN_MINUTES, rtklib.treatmentMaxInMinutes);
  while (!host_send_cmd(indParameter)) {
    usleep(10000);
  }
  dev_printf("HOST TX: PARAMETER RTKLIB TREAT_MAX_IN_MINUTES = %d\n", rtklib.treatmentMaxInMinutes);

  IND_PARAM_UINT8_T(PARAM_RESET_GPS, debug.resetGPS);
  while (!host_send_cmd(indParameter)) {
    usleep(10000);
  }
  dev_printf("HOST TX: PARAMETER DEBUG RESET_GPS = %d\n", debug.resetGPS);

  IND_PARAM_UINT8_T(PARAM_RESET_BASE, debug.resetBase);
  while (!host_send_cmd(indParameter)) {
    usleep(10000);
  }
  dev_printf("HOST TX: PARAMETER DEBUG RESET_BASE = %d\n", debug.resetBase);

  IND_PARAM_UINT8_T(PARAM_CONFIG_NUMBER, configNumber);
  while (!host_send_cmd(indParameter)) {
    usleep(10000);
  }
  dev_printf("HOST TX: PARAMETER CONFIG_NUMBER = %d\n", configNumber);
}


static void signal_callback_handler(int signum, siginfo_t* siginfo, void* context) {
  if (signum == SIGTERM) {
    dev_printf("SIGTERM received, exiting\n");
    exit(1);
  } else if (signum == SIGINT) {
    dev_printf("SIGINT received, exiting\n");
    exit(1);
  }
}


static void register_sig_action(void) {
  struct sigaction act;
  memset(&act, '\0', sizeof(act));
  act.sa_sigaction = &signal_callback_handler;
  act.sa_flags = SA_SIGINFO;
  sigaction(SIGTERM, &act, NULL);
  sigaction(SIGINT, &act, NULL);
}


static void do_rnx2rtkp(void) {
  void* dirFilesHandle;
  char filename[64];
  char frameType[8] = "";
  char absRTKpostFilename[128];
  char absPosFilename[128];
  char absObsFilename[128];

  if (isRtkReferencePresent) {
    isRtkReferencePresent = false;

    dirFilesHandle = dir_files_enum_start(RNX2RTKP_ABS_PATH);
    while (dir_files_enum_next(dirFilesHandle, filename)) {
      ASSERT(filename[0] != 0);

      // Get the frame type to pick the right navigation files
      uint8_t gpsId = 16;
      if (!sscanf(filename, "%*d_%*d_%*d_rxNVS_GPS%u.obs", &gpsId)) {
        dev_printf("File %s ignored for rnx2rtkp due to bad name (YYMMDD_HHMMSS_XXXXX_rxNVS_GPSX)\n", filename);
        continue;
      }

      // If both reference and rover are UBX, use a separate config file
      if (rxGps[gpsId].type == UBX && rxGps[gpsReference.gpsModule].type == UBX) {
        snprintf(absRTKpostFilename, sizeof(absRTKpostFilename), "%s/rtkpost_0_ubx.conf", RTKPOST_ABS_PATH);
      } else {
        snprintf(absRTKpostFilename, sizeof(absRTKpostFilename), "%s/rtkpost_0.conf", RTKPOST_ABS_PATH);
      }

      snprintf(absObsFilename, sizeof(absObsFilename), "%s/%s", RNX2RTKP_ABS_PATH, filename);

      snprintf(absPosFilename, sizeof(absPosFilename), "%s/%s", CALCSTAT_ABS_PATH, filename);
      strcpy(&absPosFilename[strlen(absPosFilename) - 3], "pos");

      if (rxGps[gpsId].type == NVS) {
        snprintf(frameType, sizeof(frameType), "nvs");
      } else if (rxGps[gpsId].type == UBX) {
        snprintf(frameType, sizeof(frameType), "ubx");
      } else {
        dev_printf("File %s ignored for rnx2rtkp due to bad protocol type (not nvs or ubx)\n", filename);
        continue;
      }

      char systemCmd[512] = "";
      snprintf(systemCmd, sizeof(systemCmd),  "timeout %um %s -leaps %s -k %s %s -o %s -l %s %s %s %s %s%s*",
                debug.rnx2rtkpTimeoutInMinutes,
                RNX2RTKP_EXE_ABS_PATH,
                LEAPSECONDS_ABS_FILENAME,
                absRTKpostFilename,
                absObsFilename,
                absPosFilename,
                gpsReference.latitude,
                gpsReference.longitude,
                gpsReference.altitude,
                RNX2RTKP_REF_OBS_ABS_FILENAME,
                RNX2RTKP_REF_NAV_ABS_FILENAME,
                frameType);
      dev_printf("%s\n", systemCmd);

      int ret = system(systemCmd);
      if (ret == -1) {
        dev_printf("Rnx2rtkp execution failed\n");
      }
    }

    dir_files_enum_stop(dirFilesHandle);

    dir_files_delete_all_files(RNX2RTKP_REF_ABS_PATH);
    dir_files_delete_all_files(RNX2RTKP_ABS_PATH);

    dir_files_delete_matching_files(CALCSTAT_ABS_PATH, ".stat");
    dir_files_delete_matching_files(CALCSTAT_ABS_PATH, "_events.pos");
    sync();
  }
}


static void do_calcstat(void) {
  store_sd_card(CALCSTAT_ABS_PATH, stationName);
  
  char systemCmd[512] = "";
  snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,rw %s %s", FS_PATH_RO, FS_PATH_RO);
  system(systemCmd);
  
  dir_files_move(STOREFTP_ABS_PATH_RO, CALCSTAT_ABS_PATH, true);

  snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,ro %s %s", FS_PATH_RO, FS_PATH_RO);
  system(systemCmd);
}


static void do_convbin(void) {
  void* dirFilesHandle;

  char absInputFilename[128] = "";
  char obsFilename[128] = "";
  char absInputFilenameWithExt[128] = "";
  char frameType[128] = "";
  char filename[128];

  char systemCmd[512] = "";
  int ret = -1;

  isRtkReferencePresent = false;

  chdir(RNX2RTKP_ABS_PATH);

  dirFilesHandle = dir_files_enum_start(CONVBIN_ABS_PATH);
  while (dir_files_enum_next(dirFilesHandle, filename)) {
    ASSERT(filename[0] != 0);

    snprintf(absInputFilename, sizeof(absInputFilename), "%s/%s", CONVBIN_ABS_PATH, filename);
    snprintf(obsFilename, sizeof(obsFilename), "%s.obs", filename);

    // Get the frame type to pick the format for convbin
    uint8_t gpsId = 16;
    if (!sscanf(filename, "%*d_%*d_%*d_rxNVS_GPS%u", &gpsId)) {
      dev_printf("File %s ignored for convbin due to bad name (YYMMDD_HHMMSS_XXXXX_rxNVS_GPSX)\n", filename);
      continue;
    }
    if (rxGps[gpsId].type == NVS) {
      snprintf(frameType, sizeof(frameType), "nvs");
    } else if (rxGps[gpsId].type == UBX) {
      snprintf(frameType, sizeof(frameType), "ubx");
    } else {
      dev_printf("File %s ignored for convbin due to bad protocol type (not nvs or ubx)\n", filename);
      continue;
    }
    

    if (gpsId == gpsReference.gpsModule) {
      dev_printf("GPS%d is the reference\n", gpsId);

      chdir(RNX2RTKP_REF_ABS_PATH);

      snprintf(systemCmd, sizeof(systemCmd),  "timeout %us %s %s -leaps %s -r %s -v 3.02 -q '' -l '' -s '' -od -os -oi -ot -ol -o %s -n %s%s%d", 
                debug.convbinTimeoutInSeconds, 
                CONVBIN_EXE_ABS_PATH, 
                absInputFilename, 
                LEAPSECONDS_ABS_FILENAME, 
                frameType,
                RNX2RTKP_REF_OBS_FILENAME, 
                RNX2RTKP_REF_NAV_FILENAME,
                frameType,
                gpsId);
      dev_printf("%s\n", systemCmd);

      ret = system(systemCmd);
      if (ret == -1) {
        dev_printf("Convbin execution failed\n");
      } else {
        isRtkReferencePresent = true;
      }

      chdir(RNX2RTKP_ABS_PATH);
    } else {
      snprintf(systemCmd, sizeof(systemCmd),  "timeout %us %s %s -leaps %s -r %s -v 3.02 -q '' -l '' -s '' -od -os -oi -ot -ol -o %s -n %s%s%d", 
                debug.convbinTimeoutInSeconds, 
                CONVBIN_EXE_ABS_PATH, 
                absInputFilename, 
                LEAPSECONDS_ABS_FILENAME, 
                frameType,
                obsFilename,
                RNX2RTKP_REF_NAV_ABS_FILENAME,
                frameType,
                gpsId);
      dev_printf("%s\n", systemCmd);

      ret = system(systemCmd);
      if (ret == -1) {
        dev_printf("Convbin execution failed\n");
      }
    }

    snprintf(absInputFilenameWithExt, sizeof(absInputFilenameWithExt), "%s.%s", absInputFilename, frameType);
    if (rename(absInputFilename, absInputFilenameWithExt) != 0) {
      dev_printf("Failed to rename %s to %s\n", absInputFilename, absInputFilenameWithExt);
    }
  }
  sync();

  dir_files_enum_stop(dirFilesHandle);
  chdir(LOCAL_ABS_PATH);

  if (debug.storeBinrToSD) {
    store_sd_card(CONVBIN_ABS_PATH, stationName);
  }

  if (debug.storeBinrToFtp) {
    snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,rw %s %s", FS_PATH_RO, FS_PATH_RO);
    system(systemCmd);

    dir_files_move(STOREFTP_ABS_PATH_RO, CONVBIN_ABS_PATH, true);

    snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,ro %s %s", FS_PATH_RO, FS_PATH_RO);
    system(systemCmd);
  }

  dir_files_delete_all_files(CONVBIN_ABS_PATH);

  if (!isRtkReferencePresent) {
    dev_printf("No reference file found, deleting all convbin generated files\n");
    dir_files_delete_all_files(RNX2RTKP_ABS_PATH);
  }
}


// Called in timer signal handler context, DON'T CALL async unsafe function (like printf)
static void ftp_wait_timeout(timer_id_t timerId) {
  if (timerId != TIMER1) {
    err_exit("ftp_wait_timeout : bad timerId");
  }
  getFromFtp = GET_FTP_EXE;
}



static void set_error_reply(buffer_t* buffer, uint8_t errorType) {
  buffer->size = 3;
  buffer->data[0] = 2;
  buffer->data[1] = IND_ERROR;
  buffer->data[2] = errorType;
}


static double r8(unsigned char* p) {
  double r; 
  memcpy(&r, p, 8); 
  return r;
}


static int i4(unsigned char* p) {
  int i; 
  memcpy(&i, p, 4); 
  return i;
}


static time_t week_to_sec(uint16_t week) {
    return 86400*7*week;
}


// applies patch for the "29th september 2019" bug (https://en.wikipedia.org/wiki/GPS_week_number_rollover)
static uint32_t week_rollover_patch(uint32_t time) {
    // unixEpochTime is a reference in the past.
    // That means that 'time' should be greater than 'time_ref'
    // when not affected by week number roll over bug.
    
    // this patch should work for 19 years past unixEpochTime,
    // thus its value should be updated at each build to extend its effect.
    while (time < (uint32_t)(general.unixEpochTime)) {
        time += week_to_sec(1024);
    }

    return time;
}


static void host_data_received(buffer_t* buffer) {
  bool cmdTreated = true;
  bool sendTxBuffer = true;
  buffer_t* txBuffer;

  print_date();
  dev_printf("HOST RX: (%d bytes)\n", buffer->size);
  print_hex(buffer->data, buffer->size);

  txBuffer = host_interface_get_write_buffer();
  if (txBuffer != NULL) {

    // Default reply
    txBuffer->size = 2;
    txBuffer->data[0] = 1;
    txBuffer->data[1] = buffer->data[1];

    if (buffer->size < 2) {
      set_error_reply(txBuffer, ERR_INVALID_SIZE);
    } else if (buffer->size != (buffer->data[0] + 1)) {
      // Size not matching with first byte implies timeout
      // However this is either caught by the MSP or
      // it is recoverable by ignoring the frame and sending the default reply
      dev_printf("SENDING DEFAULT REPLY TO TIMED OUT FRAME");
    } else {
      switch (buffer->data[1]) {
      case BBB_SHUTDOWN:
        if (buffer->size == 2) {
          dev_printf("HOST RX: BBB_SHUTDOWN\n");
          sync(); // Ensure all buffered writes are committed
          system(SYSTEM_SHUTDOWN_STR);
          quit = true;
        } else {
          set_error_reply(txBuffer, ERR_INVALID_SIZE);
        }
        break;

      case BBB_START_TREATMENT:
        if (buffer->size == 2) {
          dev_printf("HOST RX: BBB_START_TREATMENT\n");

          // Reply immediately as treatment takes time
          sendTxBuffer = false;

          print_date();
          dev_printf("HOST TX: (%d bytes)\n", txBuffer->size);
          print_hex(txBuffer->data, txBuffer->size);
          host_interface_send_write_buffer(txBuffer);

          prepare_for_rtklib();
          do_convbin();
          do_rnx2rtkp();
          do_calcstat();

          struct timespec timeLeft;
          if (debug.storeScreenlogToFtp) {
            // Give screen the time to update the log
            timeLeft.tv_sec = 10; // screen log syncs every 10 seconds
            timeLeft.tv_nsec = 0;
            while (nanosleep(&timeLeft, &timeLeft));

            dev_printf("Preparing to upload screenlog\n");
            char systemCmd[512] = "";
            snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,rw %s %s", FS_PATH_RO, FS_PATH_RO);
            system(systemCmd);

            get_utc_string(currentSessionUtc);
            char screenlogStorePath[100] = "";
            sprintf(screenlogStorePath, "%s/%s%05d_screenlog", STOREFTP_ABS_PATH_RO, currentSessionUtc, currentSession);
            copy_file(LOCAL_ABS_PATH "/screenlog.0", screenlogStorePath);

            snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,ro %s %s", FS_PATH_RO, FS_PATH_RO);
            system(systemCmd);
          }
          sync(); // Ensure all buffered writes are committed
          dev_printf("Uploading files from %s to FTP server\n", STOREFTP_ABS_PATH_RO);
          ftp_task_set_action(FTP_ACTION_WRITE_FILES);

          // Give time for files to upload before turning off the BBB
          int totalTimeLeft = debug.uploadTimeoutInSeconds;
          while (totalTimeLeft > 0 && !dir_is_empty(STOREFTP_ABS_PATH_RO)) {
            timeLeft.tv_sec = MIN(10, totalTimeLeft);
            timeLeft.tv_nsec = 0;
            while (nanosleep(&timeLeft, &timeLeft));
            totalTimeLeft -= MIN(10, totalTimeLeft);
          }
          
          differedResponse = IND_TREATMENT_END;
        } else {
          set_error_reply(txBuffer, ERR_INVALID_SIZE);
        }
        break;

      case BBB_SET_TIME:
        if (buffer->size >= 2) {
          uint32_t time;
          time = (buffer->data[2] << 24) + (buffer->data[3] << 16) + (buffer->data[4] << 8) + buffer->data[5];

          if (time) {
            isTimeCorrect = true;
            time = week_rollover_patch(time);
            time = gps_time2utc(time);
            struct timespec timeSpec;
            timeSpec.tv_sec = time;
            timeSpec.tv_nsec = 0;
            
            clock_settime(CLOCK_REALTIME, &timeSpec);
          }

          dev_printf("HOST RX: BBB_SET_TIME, time=%u\n    %s\n", time, ctime((time_t*)&time));
        }
        break;

      case BBB_PREPARE_NEW_SESSION:
        if (buffer->size == 2) {
          rx_init();
          rx_open_empty_files();
          dev_printf("HOST RX: BBB_PREPARE_NEW_SESSION\n");
        }
        break;

      case BBB_SET_STATION_NAME:
        if (buffer->size >= 2) {
          memcpy(stationName, &buffer->data[2], buffer->size - 2);
          stationName[buffer->size - 2] = 0;
          dev_printf("HOST RX: BBB_SET_STATION_NAME, stationName=%s\n", stationName);
          ftp_task_set_station_name(stationName);
        }
        break;

      case BBB_SET_SESSION_NUMBER:
        if (buffer->size >= 4) {
          currentSession = (buffer->data[2] << 8) + buffer->data[3];
          dev_printf("HOST RX: BBB_SET_SESSION_NUMBER, session=%d\n", currentSession);
        }
        break;

      case BBB_GET_FTP_PARAMETERS:
        if (buffer->size == 2) {
          dev_printf("HOST RX: BBB_GET_PARAMETERS\n");
          getFromFtp = GET_FTP_WAIT;
          
        } else {
          set_error_reply(txBuffer, ERR_INVALID_SIZE);
        }
        break;

      case IND_NVS_PART:
        if (buffer->size >= 9) {
          dev_printf("HOST RX: IND_NVS_PART\n");
          rx_decode(buffer->data);
        } else {
          set_error_reply(txBuffer, ERR_INVALID_SIZE);
        }
        break;

      case IND_UBX_PART:
        if (buffer->size >= 9) {
          dev_printf("HOST RX: IND_UBX_PART\n");
          rx_decode(buffer->data);
        } else {
          set_error_reply(txBuffer, ERR_INVALID_SIZE);
        }
        break;

      case IND_INFORMATION:
        if (((buffer->data[2] != 255) && (buffer->size >= 9)) ||
            ((buffer->data[2] == 255) && (buffer->size == 5))) {
          uint8_t gpsId;
          uint8_t firm;
          double vBat;
          int8_t rssi = 0;
          int16_t accX = 0;
          int16_t accY = 0;
          int16_t accZ = 0;

          gpsId = buffer->data[2];

          // BASE GPS ID is 255
          if (gpsId == 255) {
            char resultString[256];

            firm = buffer->data[3];
            vBat = buffer->data[4] / 10.0;

            // V2.1 Corrects swapped information between BBB_MD5 and RNX2RTP
            // V2.0 Initial version
            fprintf(rxInfoFile, "GEOMON rxInfo : V2.1\n\n");

            fprintf(rxInfoFile, "BASE NAME     : %s\n", stationName);
            fprintf(rxInfoFile, "MCU_FIRMWARE  : 0x%02x\n", firm);
            fprintf(rxInfoFile, "BBB_MAC       : 0x%02X%02X%02X%02X%02X%02X\n", myMac[0], myMac[1], myMac[2], myMac[3], myMac[4], myMac[5]);

            fprintf(rxInfoFile, "BBB_VERSION   : %s\n", SOFTWARE_VERSION);

            get_cmd_output("md5sum " EXE_ABS_PATH, resultString, sizeof(resultString));
            fprintf(rxInfoFile, "BBB_MD5       : %s\n", resultString);

            get_cmd_output("md5sum " RNX2RTKP_EXE_ABS_PATH, resultString, sizeof(resultString));
            fprintf(rxInfoFile, "RNX2RTKP_MD5  : %s\n", resultString);

            get_cmd_output("md5sum " CONVBIN_EXE_ABS_PATH, resultString, sizeof(resultString));
            fprintf(rxInfoFile, "CONVBIN_MD5   : %s\n", resultString);

            get_sd_available_size(&sdAvailableSize);
            sdAvailableSize = sdAvailableSize / 1024;
            fprintf(rxInfoFile, "SD avail.     : %d[MB]\n", sdAvailableSize);

            fprintf(rxInfoFile, "VBat          : %.1f[V]\n", vBat);
            fprintf(rxInfoFile, "\n");

          } else {
            // Commented lines exist but are deprecated/unused values
            // uniqueID = (buffer->data[3] << 8) + buffer->data[4];

            firm = buffer->data[5];
            vBat = buffer->data[6] / 10.0;
            rssi = buffer->data[7];
            accX = (buffer->data[8] << 8) + buffer->data[9];
            accY = (buffer->data[10] << 8) + buffer->data[11];
            accZ = (buffer->data[12] << 8) + buffer->data[13];

            // sdAvail = (buffer->data[14] << 8) + buffer->data[15];
            // timeoutCount = (buffer->data[16] << 8) + buffer->data[17];
            // dropCount = (buffer->data[18] << 8) + buffer->data[19];
            // sleepTimeOnLowBatt_minute = (buffer->data[20] << 8) + buffer->data[21];
            // distantRxStartSessionCount = (buffer->data[22] << 8) + buffer->data[23];
            // distantTxFrameCount = (buffer->data[24] << 8) + buffer->data[25];
            // distantTxNVSFrameCount = (buffer->data[26] << 8) + buffer->data[27];
            // rm1_notSync = buffer->data[28];
            // rm1_noFreeBuffer = buffer->data[29];
            // rm1_dutyCycleReached = buffer->data[30];

            fprintf(rxInfoFile, "GPS_ID    : %d\n", gpsId);
            fprintf(rxInfoFile, "FIRMWARE  : 0x%02x\n", firm);
            fprintf(rxInfoFile, "VBat      : %.1f[V]\n", vBat);
            fprintf(rxInfoFile, "RSSI      : %d[dBm]\n", rssi);
            fprintf(rxInfoFile, "AccX      : %d\n", accX);
            fprintf(rxInfoFile, "AccY      : %d\n", accY);
            fprintf(rxInfoFile, "AccZ      : %d\n", accZ);
            fprintf(rxInfoFile, "SD avail. : %d[MB]\n", 0);

            if (buffer->data[31] == 0xF6) {
              double coordX = r8(&buffer->data[32]);
              double coordY = r8(&buffer->data[32 + 8]);
              double coordZ = r8(&buffer->data[32 + 16]);
              fprintf(rxInfoFile, "CoordX    : %f[m]\n", coordX);
              fprintf(rxInfoFile, "CoordY    : %f[m]\n", coordY);
              fprintf(rxInfoFile, "CoordZ    : %f[m]\n", coordZ);
            } else if ((buffer->data[31] == 0x01) && (buffer->data[32] == 0x02)) {
              // Longitude and latitude are in degrees but scaled by 1e-7 to fit as ints
              // Height is in mm
              double lon = i4(&buffer->data[39])/10000000.0;
              double lat = i4(&buffer->data[39 + 4])/10000000.0;
              double height = i4(&buffer->data[39 + 8])/1000.0;
              fprintf(rxInfoFile, "Longitude : %f[deg]\n", lon);
              fprintf(rxInfoFile, "Latitude  : %f[deg]\n", lat);
              fprintf(rxInfoFile, "Height    : %f[m]\n", height);
            }
            fprintf(rxInfoFile, "\n");
            sdAvailableSize = 0;
          }
          dev_printf("HOST RX: IND_INFO GPS ID = %d, Firmware = 0x%04x, Battery Voltage = %.1f[V]\n", gpsId, firm, vBat);
          dev_printf("HOST RX: IND_INFO GPS ID = %d, RSSI = %d[dBm], Available SD storage = %d[MB]\n", gpsId, rssi, sdAvailableSize);
        } else {
          dev_printf("HOST RX: INVALID SIZE\n");
          set_error_reply(txBuffer, ERR_INVALID_SIZE);
        }
        break;

      default:
        dev_printf("HOST RX: DEPRECATED/UNUSED COMMAND\n");
        // Do not reply with an error for backwards compatibility
        // Real invalid commands have no reason to happen and
        // are not harmful as long as they don't alter the rest
        break;
      }
    }
  } else {
    // Do not send confirmation if we did not treat the command
    cmdTreated = false;
  }

  if (cmdTreated) {
    if (sendTxBuffer) {
      print_date();
      dev_printf("HOST TX: (%d bytes)\n", txBuffer->size);
      print_hex(txBuffer->data, txBuffer->size);
      host_interface_send_write_buffer(txBuffer);
    }
    hostRxBuffer.size = sizeof(hostRxBuffer.data);
    host_interface_set_rx_buffer(&hostRxBuffer);
  }
}


int main(int argc, char** argv) {
  int c = 0;

  register_sig_action();

  while ((c = getopt(argc, argv, "vV")) != -1) {
    switch (c) {
    case 'V':
    case 'v':
      dev_printf("%s\n", SOFTWARE_VERSION);
      return 0;
      break;
    case '?':
      if (isprint(optopt)) {
        fprintf(stderr, "Unknown option '-%c'.\n", optopt);
      } else {
       fprintf(stderr, "Unknown option character '\\x%x'.\n", optopt);
      }
      return 1;
      break;
    default:
      abort();
    }
  }

  dev_printf(
  "\n"
  "---------------------------------------------------\n"
  "Software %s starting\n"
  "---------------------------------------------------\n"
  , SOFTWARE_VERSION);

  if (!is_privileged_user()) {
    dev_printf("Please run as privileged user\n");
    return -1;
  }

  mount_sd_card();

  ftp_print_version();

  if (!is_first_instance("gm_base_station_bbb.lock")) {
    dev_printf("Another instance is already running\n");
    return -1;
  }

  am335x_get_mac(myMac);

  char errFilepath[128];
  dev_printf("Loading previous parameters from %s\n", CONFIG_FILENAME);
  sprintf(errFilepath, "%s/%s", LOCAL_ABS_PATH, ERROR_FILENAME);
  ini_reader_set_destination(&general, &measure, &ism, &ftp, &gpsReference, &rtklib, &debug);
  ini_reader_use_default();

  if (ini_reader_parse(CONFIG_FILENAME, errFilepath)) {
    remove(errFilepath);
  } else {
    dev_printf("Error when reading from %s, using default parameters instead\n", CONFIG_FILENAME);
  }

  configNumber = 0;

  if (get_sd_available_size(&sdAvailableSize)) {
    char src[128];
    char dest[128];
    sdAvailableSize = sdAvailableSize / 1024;
    dev_printf("SD Card available size : %d[MB]\n", sdAvailableSize);

    sprintf(src, "%s/%s", SD_ABS_PATH, EXE_FILENAME);
    char systemCmd[512] = "";
    snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,rw %s %s", FS_PATH_RO, FS_PATH_RO);
    system(systemCmd);

    sprintf(dest, "%s/%s", TEMP_ABS_PATH_RO, EXE_FILENAME);
    if (copy_file(src, dest)) {
      dev_printf("Executable file copied from SD Card\n");
      dev_printf("\tfrom : %s\n", src);
      dev_printf("\tto : %s\n", dest);

      snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,ro %s %s", FS_PATH_RO, FS_PATH_RO);
      system(systemCmd);

      sprintf(dest, "%s/OLD_%s", SD_ABS_PATH, EXE_FILENAME);
      remove(dest);
      rename(src, dest);
      dev_printf("Executable file on SD Card renamed to %s\n", dest);

      dev_printf("Rebooting to start new executable\n");
      sync(); // Ensure all buffered writes are committed
      reboot(RB_AUTOBOOT);
    } else {
      snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,ro %s %s", FS_PATH_RO, FS_PATH_RO);
      system(systemCmd);
      dev_printf("No executable file found on SD Card at %s\n", src);
    }

    sprintf(src, "%s/%s", SD_ABS_PATH, CONFIG_FILENAME);
    sprintf(dest, "%s/%s", TEMP_ABS_PATH, CONFIG_FILENAME);
    if (copy_file(src, dest)) {
      char sdErrFilepath[128];
      dev_printf("Configuration file copied from SD Card\n");
      dev_printf("\tfrom : %s\n", src);
      dev_printf("\tto : %s\n", dest);

      sprintf(sdErrFilepath, "%s/%s", SD_ABS_PATH, ERROR_FILENAME);
      if (ini_reader_parse(dest, sdErrFilepath)) {
        remove(sdErrFilepath);
        ini_write();
      } else {
        dev_printf("Error when reading from %s, using previous parameters instead\n", CONFIG_FILENAME);
      }

      sprintf(dest, "%s/OLD_%s", SD_ABS_PATH, CONFIG_FILENAME);
      remove(dest);
      rename(src, dest);
      dev_printf("Configuration file on SD Card renamed to %s\n", dest);
    } else {
      dev_printf("No configuration file found on SD Card at %s\n", src);
    }
  } else {
    dev_printf("No SD card available\n");
  }

  if (host_interface_init() == 0) {
    dev_printf("Failed to initialize host interface\n");
    return 1;
  }
  hostRxBuffer.size = sizeof(hostRxBuffer.data);
  host_interface_set_rx_buffer(&hostRxBuffer);
  host_interface_set_data_received_callback(host_data_received);

  ftp_task_init();
  ftp_task_write_parameters(&general, &measure, &ism, &ftp, &gpsReference, &rtklib, &debug);
  ftp_task_configure();
  ftp_task_start();

  while (!host_send_cmd(indEventAwake)) {
    usleep(10000);
  }
  dev_printf("HOST TX: Awake\n");

  while (!quit) {
    // Note : This is run with no sleeps or pauses on repeat, which means this process hogs resources
    // However it is the core process and the most important one, so polling less regularly does not really matter
    print_new_date_only();

    host_interface_get_frame(); // Includes command interpretation

    switch (differedResponse) {
      case IND_TREATMENT_END:
        if (isTimeCorrect) {
          struct timespec timeSpec = {0};
          clock_gettime(CLOCK_REALTIME, &timeSpec);
          uint16_t sleepTimeMinute = 0;
          if (measure.syncOnUnixTimestamp) {
            // Calculate next potential session
            // We add syncShiftInMinutes to live time to have 24h period sessions start when decided, default is +12h (so 13:00 or 14:00)
            sleepTimeMinute = general.wakeupPeriodInMinutes - (((timeSpec.tv_sec/60) - measure.syncShiftInMinutes) % general.wakeupPeriodInMinutes);
            // If next potential session is too close, skip to the next one
            if (sleepTimeMinute <= 4) {
              sleepTimeMinute += general.wakeupPeriodInMinutes;
            }
            // Start the actual measures at the sync time, so sleep 4 minutes less
            sleepTimeMinute -= 4;
          }
          indTreatmentEnd[2] = (sleepTimeMinute >> 8) & 255;
          indTreatmentEnd[3] = (sleepTimeMinute) & 255;
        }
        while (!host_send_cmd(indTreatmentEnd)) {
          usleep(10000);
        }
        dev_printf("HOST TX: Treatment end\n");
        usleep(20000);
        differedResponse = 0;
        break;

      case IND_EVENT_AWAKE:
        while (!host_send_cmd(indEventAwake)) {
          usleep(10000);
        }
        dev_printf("HOST TX: Awake\n");
        usleep(20000);
        differedResponse = 0;
        break;
    }

    switch (getFromFtp) {
      case GET_FTP_WAIT:
        dev_printf("Waiting 120 seconds for internet to be setup before downloading from FTP\n");
        getFromFtp = GET_FTP_NONE; // Switches to GET_FTP_EXE in 120 seconds
        timer_init(TIMER1, ftp_wait_timeout);
        timer_start(TIMER1, 120*1000000);
        break;

      case GET_FTP_EXE:
        getFromFtp = GET_FTP_NONE; // Switches to GET_FTP_ARCHIVE if no exe downloaded
        dev_printf("Trying to get new executable (station = %s)\n", stationName);
        get_utc_string(currentSessionUtc);
        ftp_task_read_exe_file(currentSessionUtc);
        break;

      case GET_FTP_ARCHIVE:
        getFromFtp = GET_FTP_NONE; // Switches to GET_FTP_CONFIG after handling
        dev_printf("Trying to get archive script (station = %s)\n", stationName);
        get_utc_string(currentSessionUtc);
        ftp_task_read_archive_file(currentSessionUtc);
        break;

      case GET_FTP_CONFIG:
        getFromFtp = GET_FTP_NONE;
        dev_printf("Trying to get config file (station = %s)\n", stationName);
        get_utc_string(currentSessionUtc);
        ftp_task_read_config_file(currentSessionUtc);
        break;

      case GET_FTP_NONE:
        break;
    }

    switch (ftp_task_get_event()) {
      case FTP_EVENT_NONE:
        break;

      case FTP_EVENT_READ_EXE_FILE_SUCCEED:
        dev_printf("New executable downloaded, resetting BASE and BBB\n");
        debug.resetBase = true;

        // Move the new executable to the permanent storage so it does not get deleted on reboot
        char systemCmd[512] = "";
        char src[512] = "";
        char dest[512] = "";
        snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,rw %s %s", FS_PATH_RO, FS_PATH_RO);
        system(systemCmd);
        sprintf(src, "%s/%s", TEMP_ABS_PATH, EXE_FILENAME);
        sprintf(dest, "%s/%s", TEMP_ABS_PATH_RO, EXE_FILENAME);
        
        copy_file(src, dest);
        
        snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,ro %s %s", FS_PATH_RO, FS_PATH_RO);
        system(systemCmd);

        send_host_parameters();
        while (!host_send_cmd(indParametersEnd)) {
          usleep(10000);
        }
        dev_printf("HOST TX: End of parameters\n");
        break;

      case FTP_EVENT_READ_EXE_FILE_FAILED:
        dev_printf("No new executable found, moving on to script file\n");
        getFromFtp = GET_FTP_ARCHIVE;
        break;

      case FTP_EVENT_READ_ARCHIVE_FILE_SUCCEED:
        dev_printf("New script downloaded, executing it before moving on to config file\n");

        // Contents are extracted and ran from a temporary directory
        chdir(TEMP_ABS_PATH);

        snprintf(systemCmd, sizeof(systemCmd), "timeout 20s tar xzf %s", ARCHIVE_FILENAME);
        dev_printf("%s\n", systemCmd);
        int ret = system(systemCmd);
        if (ret == -1) {
          dev_printf("Extraction of the archive failed\n");
        } else {
          snprintf(systemCmd, sizeof(systemCmd), "timeout 30s bash %s", SCRIPT_FILENAME);
          dev_printf("%s\n", systemCmd);
          ret = system(systemCmd);
          if (ret == -1) {
            dev_printf("Execution of the script failed\n");
          }
        }

        chdir(LOCAL_ABS_PATH);

        getFromFtp = GET_FTP_CONFIG;
        break;

      case FTP_EVENT_READ_ARCHIVE_FILE_FAILED:
        dev_printf("No new script downloaded, moving on to config file\n");
        getFromFtp = GET_FTP_CONFIG;
        break;

      case FTP_EVENT_READ_CONFIG_FILE_SUCCEED:
        ftp_task_read_parameters(&general, &measure, &ism, &ftp, &gpsReference, &rtklib, &debug);
        ini_write();

        configNumber++;

        send_host_parameters();
        ftp_task_write_parameters(&general, &measure, &ism, &ftp, &gpsReference, &rtklib, &debug);
        while (!host_send_cmd(indParametersEnd)) {
          usleep(10000);
        }
        dev_printf("HOST TX: End of parameters\n");
        break;

      case FTP_EVENT_READ_CONFIG_FILE_FAILED:
        send_host_parameters();
        while (!host_send_cmd(indParametersEnd)) {
          usleep(10000);
        }
        dev_printf("HOST TX: End of parameters\n");
        break;
    }
  }

  dev_printf("Preparing to exit\n");

  host_interface_uninit();
  ftp_task_uninit();

  return 0;
}
