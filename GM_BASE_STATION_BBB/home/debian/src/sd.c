/*******************************************************************************
 Author      :     Banderet Thibaud
 Date        :     09.12.2024
 Filename    :     sd.c

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     SD card functions

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/


#include "sd.h"

#include "util.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/types.h>
 

bool get_sd_available_size(uint32_t* pAvailableSize) {
  FILE* fp;
  uint32_t readSize = 0;
  char command[256];

  if (pAvailableSize) {
    *pAvailableSize = 0;
  }

  sprintf(command, "/bin/df %s -P | /bin/grep %s", SD_ABS_PATH, SD_ABS_PATH);

  fp = popen(command, "r");
  if (fp == NULL) {
    dev_printf("Failed to run: %s\n", command);
    return false;
  }

  // fp is expected to be : NULL or "/dev/mmcblk0p1     3864064    64   3864000       1% /mnt/micro_sd"
  if (fscanf(fp, "%*s%*s%*s%u", &readSize) != 1) {
    readSize = 0;
  }

  pclose(fp);

  if (pAvailableSize) {
    *pAvailableSize = readSize;
  }

  return true;
}


void mount_sd_card(void) {
  FILE* fLsblk = popen("lsblk | grep \"mmcblk0\"", "r");
  if (fLsblk && getc(fLsblk) != EOF) {
    dev_printf("SD Card detected\n");
    FILE* fDf = popen("df -h | grep \"mmcblk0\"", "r");
    if (fDf && getc(fDf) == EOF) {
      dev_printf("\tSD Card not yet mounted, mounting now\n");
      if (mount("/dev/mmcblk0p1", SD_ABS_PATH, "vfat", 0, NULL) == -1) {
        dev_printf("Error when mounting : %s\n", strerror(errno));
      } else {
        dev_printf("SD Card mounted\n");
      }
    }
    pclose(fDf);
    
  }
  else {
    dev_printf("No SD Card found\n");
  }
  pclose(fLsblk);
}


void store_sd_card(const char* srcDir, const char* stationName) {
  void* dirFilesHandle;
  char localFile[256];
  char destPath[256];
  char stationPath[256];
  char sessionPath[256];
  char filename[128];

  char destDir[10];

  dirFilesHandle = dir_files_enum_start(srcDir);
  dev_printf("Storing files from %s on SD card\n", srcDir);

  while (dir_files_enum_next(dirFilesHandle, filename)) {
    ASSERT(filename[0] != 0);

    // Destination directory is prefix (up to hour) if it exists
    if (has_prefix(filename)) {
      strncpy(destDir, filename, 9);
      destDir[9] = 0;
    } else {
      sprintf(destDir, "others");
    }

    sprintf(localFile, "%s/%s", srcDir, filename);
    sprintf(stationPath, "%s/%s", SD_ABS_PATH, stationName);
    dir_create(stationPath);
    sprintf(sessionPath, "%s/%s", stationPath, destDir);
    dir_create(sessionPath);
    sprintf(destPath, "%s/%s", sessionPath, filename);

    if (copy_file(localFile, destPath)) {
      dev_printf("Copying file from %s to %s\n", localFile, destPath);
    } else {
      dev_printf("Failed to copy file from %s to %s\n", localFile, destPath);
    }
  }

  dir_files_enum_stop(dirFilesHandle);
}