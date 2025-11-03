/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     05.12.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     ini_reader.h

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Reads the ini config file

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#ifndef __INI_READER_H__
#define __INI_READER_H__

#include "gm_base_station_bbb.h"

#include <stdbool.h>


/**
 * Sets the structures to parse the parameters of the ini file into
 * @param pGeneralNew the general struct to parse into
 * @param pMeasureNew the measure struct to parse into
 * @param pIsmNew the ism struct to parse into
 * @param pFtpNew the ftp struct to parse into
 * @param pGpsReferenceNew the gpsReference struct to parse into
 * @param pRtklibNew the rtklib struct to parse into
 * @param pDebugNew the debug struct to parse into
 */
void ini_reader_set_destination(general_t* pGeneralNew, measure_t* pMeasureNew, ism_t* pIsmNew, ftp_t* pFtpNew, gps_reference_t* pGpsReferenceNew, rtklib_t* pRtklibNew, debug_t* pDebugNew);


/**
 * Wrapper for parsing an ini config file, calls ini_parse() from ini.h
 * Changes to destination values are only made if no error is generated
 * @param configFilename the filename of the ini config file to parse
 * @param errorFilename the filename of the file to write error codes in
 * @return 1 on success, 0 on error
 */
bool ini_reader_parse(char* configFilename, char* errorFilename);


/**
 * Uses default values defined in gm_base_station_bbb.h
 */
void ini_reader_use_default(void);


#endif // __INI_READER_H__
