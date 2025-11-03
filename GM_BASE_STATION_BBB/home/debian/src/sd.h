/*******************************************************************************
 Author      :     Banderet Thibaud
 Date        :     09.12.2024
 Filename    :     sd.h

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     SD card functions

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#ifndef __SD_H__
#define __SD_H__

#include <stdbool.h>
#include <stdint.h>


#define SD_ABS_PATH "/mnt/micro_sd"


/**
 * Gets how many available bytes the SD card has
 * @param pAvailableSize where to write the available bytes size
 * @return true on success, false on error
 */
bool get_sd_available_size(uint32_t* pAvailableSize);


/**
 * Mounts the SD card to SD_ABS_PATH if there is any
 */
void mount_sd_card(void);


/**
 * Stores files from a source directory to the SD card
 * Does not delete the files, only copies them to the SD card
 * @param srcDir the source directory to copy files from
 * @param stationName the name of the station to create a parent folder
 */
void store_sd_card(const char* srcDir, const char* stationName);


#endif // __SD_H__
