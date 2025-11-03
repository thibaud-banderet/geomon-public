/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     05.12.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     ftp_task.c

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Handles ftp communication

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#include "ftp_task.h"

#include "ftp.h"
#include "ini_reader.h"
#include "util.h"

#include <pthread.h>
#include <string.h>


#define FTP_TEST_FILENAME "GM_BASE_STATION_FTP_WRITE_TEST" // File used to test upload (connection and write rights)


static general_t general;
static measure_t measure;
static ism_t ism;
static ftp_t ftp;
static gps_reference_t gpsReference;
static rtklib_t rtklib;
static debug_t debug;

static volatile ftp_task_action_t ftpTaskAction; // Written by main thread, read by ftp_task
static volatile ftp_task_event_t ftpTaskEvent; // Written by ftp_task thread, read by main thread

static pthread_mutex_t ftpTaskLock;

static pthread_t ftpThread;

static char ftpStationName[32];
static char ftpRenamePrefix[32];


static void store_ftp(void) {
  void* dirFilesHandle;
  char localFile[256];
  char destPath[256];
  char filename[128];

  char destDir[10];

  char systemCmd[512] = "";
  snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,rw %s %s", FS_PATH_RO, FS_PATH_RO);
  system(systemCmd);

  dirFilesHandle = dir_files_enum_start(STOREFTP_ABS_PATH_RO);

  while (dir_files_enum_next(dirFilesHandle, filename)) {
    ASSERT(filename[0] != 0);

    // Destination directory is prefix (up to hour) if it exists
    if (has_prefix(filename)) {
      strncpy(destDir, filename, 9);
      destDir[9] = 0;
    } else {
      sprintf(destDir, "others");
    }

    sprintf(localFile, "%s/%s", STOREFTP_ABS_PATH_RO, filename);
    sprintf(destPath, "%s/%s/", ftpStationName, destDir);

    if (ftp_upload(localFile, destPath, filename) == FTP_SUCCESS) {
      remove(localFile);
      dev_printf("Removing local file %s\n", localFile);
    } else {
      dev_printf("Failed to upload %s to %s%s%s\n", localFile, ftp.baseUrl, destPath, filename);
      break;
    }
  }

  dir_files_enum_stop(dirFilesHandle);

  snprintf(systemCmd, sizeof(systemCmd), "mount -o remount,ro %s %s", FS_PATH_RO, FS_PATH_RO);
  system(systemCmd);
}


static bool use_ftp_config(char* stationName, char* renamePrefix) {
  bool errorGenerated = false;
  char relativePath[32];
  char iniFilepath[128];
  char errFilepath[128];
  char testFilepath[128];

  char remoteErrorFilename[128];
  FILE* testFile;

  sprintf(iniFilepath, "%s/%s", TEMP_ABS_PATH, CONFIG_FILENAME);
  sprintf(errFilepath, "%s/%s", TEMP_ABS_PATH, ERROR_FILENAME);
  sprintf(testFilepath, "%s/%s", TEMP_ABS_PATH, FTP_TEST_FILENAME);

  sprintf(relativePath, "%s/", stationName);

  ini_reader_set_destination(&general, &measure, &ism, &ftp, &gpsReference, &rtklib, &debug);
  if (ini_reader_parse(iniFilepath, errFilepath)) {
    if (ftp.updated) {
      testFile = fopen(testFilepath, "w");
      if (testFile) {
        fclose(testFile);
      } else {
        dev_printf("Could not open a test file for upload : %s\n", testFilepath);
      }
      

      if ((ftp_configure(ftp.baseUrl, ftp.port, ftp.userPwd, ftp.connectionTimeoutSeconds) == FTP_SUCCESS) &&
          (ftp_upload_ex(testFilepath, relativePath, FTP_TEST_FILENAME, true) == FTP_SUCCESS)) {
        dev_printf("New FTP parameters successfully tested\n");
      } else {
        FILE* pFileIniErr;
        char error[512];

        sprintf(error, "Failed to test FTP parameters by uploading to %s%s%s\n", ftp.baseUrl, relativePath, FTP_TEST_FILENAME);
        dev_printf("%s\n", error);

        pFileIniErr = fopen(errFilepath, "a");
        if (pFileIniErr) {
          fprintf(pFileIniErr, "%s", error);
          fclose(pFileIniErr);
        } else {
          dev_printf("Could not open an error file for logging : %s\n", errFilepath);
        }
        
        errorGenerated = true;

        ftp_configure(ftp.baseUrl, ftp.port, ftp.userPwd, ftp.connectionTimeoutSeconds);
      }
    }
  } else {
    dev_printf("Error when reading from %s, using previous parameters instead\n", CONFIG_FILENAME);
    errorGenerated = true;
  }

  if (errorGenerated) {
    sprintf(remoteErrorFilename, "%s%s", renamePrefix, ERROR_FILENAME);
    if (ftp_upload(errFilepath, relativePath, remoteErrorFilename) == FTP_SUCCESS) {
      dev_printf("Uploaded error file to FTP at %s%s%s\n", ftp.baseUrl, relativePath, remoteErrorFilename);
    }
  }

  return !errorGenerated;
}


static bool get_ftp_file(char* filename, char* stationName, char* renamePrefix) {
  char srcPath[256];
  char dest[256];
  char renamedSrc[256];

  sprintf(srcPath, "%s/", stationName);
  sprintf(renamedSrc, "%s%s", renamePrefix, filename);
  sprintf(dest, "%s/%s", TEMP_ABS_PATH, filename);

  return ftp_download(dest, srcPath, filename, renamedSrc) == FTP_SUCCESS;
}


void ftp_task_set_action(ftp_task_action_t action) {
  pthread_mutex_lock(&ftpTaskLock);
  ftpTaskAction = action;
  pthread_mutex_unlock(&ftpTaskLock);
}


static void ftp_task_set_event(ftp_task_event_t ftpTaskEvent_) {
  pthread_mutex_lock(&ftpTaskLock);
  ftpTaskEvent = ftpTaskEvent_;
  pthread_mutex_unlock(&ftpTaskLock);
}


ftp_task_event_t ftp_task_get_event(void) {
  ftp_task_event_t result;
  pthread_mutex_lock(&ftpTaskLock);
  result = ftpTaskEvent;
  ftpTaskEvent = FTP_EVENT_NONE;
  pthread_mutex_unlock(&ftpTaskLock);
  return result;
}


void ftp_task_set_station_name(char* stationName) {
  pthread_mutex_lock(&ftpTaskLock);
  strncpy(ftpStationName, stationName, sizeof(ftpStationName));
  pthread_mutex_unlock(&ftpTaskLock);
}


void ftp_task_read_config_file(char* currentSessionUtc) {
  pthread_mutex_lock(&ftpTaskLock);
  // Prepare data for the required action
  strncpy(ftpRenamePrefix, currentSessionUtc, sizeof(ftpRenamePrefix));
  ftpTaskAction = FTP_ACTION_READ_CONFIG_FILE;
  pthread_mutex_unlock(&ftpTaskLock);
}


void ftp_task_read_exe_file(char* currentSessionUtc) {
  pthread_mutex_lock(&ftpTaskLock);
  // Prepare data for the required action
  strncpy(ftpRenamePrefix, currentSessionUtc, sizeof(ftpRenamePrefix));
  ftpTaskAction = FTP_ACTION_READ_EXE_FILE;
  pthread_mutex_unlock(&ftpTaskLock);
}


void ftp_task_read_archive_file(char* currentSessionUtc) {
  pthread_mutex_lock(&ftpTaskLock);
  // Prepare data for the required action
  strncpy(ftpRenamePrefix, currentSessionUtc, sizeof(ftpRenamePrefix));
  ftpTaskAction = FTP_ACTION_READ_ARCHIVE_FILE;
  pthread_mutex_unlock(&ftpTaskLock);
}


void* ftp_task(void* arg) {
  while (1) {

    // Sleep to avoid polling too much
    struct timeval tv;
    tv.tv_sec = 1;
    tv.tv_usec = 0;
    select(0, NULL, NULL, NULL, &tv);

    if (ftpTaskAction == FTP_ACTION_QUIT) {
      dev_printf("FTP_ACTION_QUIT: Quitting\n");
      break;
    }

    switch (ftpTaskAction) {
    case FTP_ACTION_WRITE_FILES:
      if (ftpStationName[0] == 0) {
         continue;
      }

      if (!is_internet_present()) {
        dev_printf("FTP_ACTION_WRITE_FILES: No internet\n");
        continue;
      }

      store_ftp();

      break;

    case FTP_ACTION_READ_EXE_FILE:
      if (!is_internet_present()) {
        dev_printf("FTP_ACTION_READ_EXE_FILE: No internet\n");
        ftp_task_set_event(FTP_EVENT_READ_EXE_FILE_FAILED);
        continue;
      }

      if ((ftpStationName[0] != 0) && (ftpRenamePrefix[0] != 0) &&
          (get_ftp_file(EXE_FILENAME, ftpStationName, ftpRenamePrefix))) {
        ftp_task_set_event(FTP_EVENT_READ_EXE_FILE_SUCCEED);
      } else {
        ftp_task_set_event(FTP_EVENT_READ_EXE_FILE_FAILED);
      }
      // Default job is writing files
      ftp_task_set_action(FTP_ACTION_WRITE_FILES);
      break;

    case FTP_ACTION_READ_ARCHIVE_FILE:
      if (!is_internet_present()) {
        dev_printf("FTP_ACTION_READ_ARCHIVE_FILE: No internet\n");
        ftp_task_set_event(FTP_EVENT_READ_ARCHIVE_FILE_FAILED);
        continue;
      }

      if ((ftpStationName[0] != 0) && (ftpRenamePrefix[0] != 0) &&
          (get_ftp_file(ARCHIVE_FILENAME, ftpStationName, ftpRenamePrefix))) {
        ftp_task_set_event(FTP_EVENT_READ_ARCHIVE_FILE_SUCCEED);
      } else {
        ftp_task_set_event(FTP_EVENT_READ_ARCHIVE_FILE_FAILED);
      }
      // Default job is writing files
      ftp_task_set_action(FTP_ACTION_WRITE_FILES);
      break;

    case FTP_ACTION_READ_CONFIG_FILE:
      if (!is_internet_present()) {
        dev_printf("FTP_ACTION_READ_CONFIG_FILE: No internet\n");
        ftp_task_set_event(FTP_EVENT_READ_CONFIG_FILE_FAILED);
        continue;
      }

      if ((ftpStationName[0] != 0) && (ftpRenamePrefix[0] != 0) &&
          (get_ftp_file(CONFIG_FILENAME, ftpStationName, ftpRenamePrefix)) &&
          (use_ftp_config(ftpStationName, ftpRenamePrefix))) {
        ftp_task_set_event(FTP_EVENT_READ_CONFIG_FILE_SUCCEED);
      } else {
        ftp_task_set_event(FTP_EVENT_READ_CONFIG_FILE_FAILED);
      }
      // Default job is writing files
      ftp_task_set_action(FTP_ACTION_WRITE_FILES);
      break;

    case FTP_ACTION_QUIT:
      // Treated out of switch
      break;
    }
  }

  pthread_mutex_destroy(&ftpTaskLock);
  ftp_uninit();

  return NULL;
}


void ftp_task_init(void) {
  ftp_init();

  pthread_mutex_init(&ftpTaskLock, NULL);
  ftp_task_set_action(FTP_ACTION_WRITE_FILES);
  ftp_task_set_event(FTP_EVENT_NONE);

  ftpStationName[0] = 0;
  ftpRenamePrefix[0] = 0;
}


void ftp_task_start(void) {
  if (pthread_create(&ftpThread, NULL, ftp_task, NULL) == 0) {
    dev_printf("FTP thread created\n");
  } else {
    dev_printf("FTP thread creation failed\n");
    TRAP();
  }
}


void ftp_task_uninit(void) {
  ftp_task_set_action(FTP_ACTION_QUIT);
  pthread_join(ftpThread, NULL);
}


void ftp_task_read_parameters(general_t* pGeneral, measure_t* pMeasure, ism_t* pIsm, ftp_t* pFtp, gps_reference_t* pGpsReference, rtklib_t* pRtklib, debug_t* pDebug) {
  pthread_mutex_lock(&ftpTaskLock);
  *pGeneral = general;
  *pMeasure = measure;
  *pIsm = ism;
  *pFtp = ftp;
  *pGpsReference = gpsReference;
  *pRtklib = rtklib;
  *pDebug = debug;
  pthread_mutex_unlock(&ftpTaskLock);
}


void ftp_task_write_parameters(general_t* pGeneral, measure_t* pMeasure, ism_t* pIsm, ftp_t* pFtp, gps_reference_t* pGpsReference, rtklib_t* pRtklib, debug_t* pDebug) {
  pthread_mutex_lock(&ftpTaskLock);
  general = *pGeneral;
  measure = *pMeasure;
  ism = *pIsm;
  ftp = *pFtp;
  gpsReference = *pGpsReference;
  rtklib = *pRtklib;
  debug = *pDebug;
  pthread_mutex_unlock(&ftpTaskLock);
}


void ftp_task_configure(void) {
  dev_printf("FTP configuration parameters:\n");
  dev_printf("\tBase URL: %s\n", ftp.baseUrl);
  dev_printf("\tPort: %d\n", ftp.port);
  dev_printf("\tUsername:Password: %s\n", ftp.userPwd);
  dev_printf("\tTimeout [s]: %d\n", ftp.connectionTimeoutSeconds);
  if (ftp_configure(ftp.baseUrl, ftp.port, ftp.userPwd, ftp.connectionTimeoutSeconds) == FTP_SUCCESS) {
    dev_printf("FTP configuration succeeded\n");
  } else {
    dev_printf("FTP configuration failed\n");
  }
}

