/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     07.08.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     gm_base_station_bbb.h

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Main program

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#ifndef __GM_BASE_STATION_BBB_H__
#define __GM_BASE_STATION_BBB_H__

#include <stdbool.h>
#include <stdint.h>


#define SOFTWARE_VERSION         "gm_base_station_bbb:2.10"
#define BUILD_UNIX_EPOCH_TIME    1735689600                    // 1st jan. 2025

/*
 * GM_BASE_STATION_BBB:2.10
 * rnx2rtkp now only uses navigation files of the same type (ubx/nvs) as the rover as there appears to be compatibility issues
 * When both the reference and the rover are UBX, a different RTKLIB config file is used, this allows for more customization, currently both files are the same
 * Move to Demo5 RTKLIB as reference (https://github.com/rtklibexplorer/RTKLIB/tree/8991db3f7b00a332cf30940c3ff55754063d93cf)
 * This should make RTKLIB more robust and powerful, it namely allows actually using L5 frequencies along with L1
 * Changes the following default values : REFERENCE coordinates are now 0 by default, LOG_FILE_ENABLE is now 0 by default
 *
 * GM_BASE_STATION_BBB:2.09
 * Adds the SYNC_ON_UNIX_TIMESTAMP and SYNC_SHIFT_IN_MINUTES parameters, which allow to sync a base's sessions on the unix timestamp of the received GNSS time if any
 * This allows for easy synchronisation with a "All-in-one" base, as it is the default option on it
 * The SYNC_SHIFT_IN_MINUTES parameter allows for picking the time of day at which sessions are done if the period is a multiple of 24h
 * RESET_BASE now also erases all files waiting to be uploaded
 *
 * GM_BASE_STATION_BBB:2.08
 * RTKLIB now uses ephemeris from all rovers of a system, this provides redundancy in the case of dropped messages
 *
 * GM_BASE_STATION_BBB:2.07
 * Add the ability to configure frequencies for each constellation in the .ini file, this is filtered at the ROVER level
 * This allows to manually configure how much data is sent through radio, all rovers in one Geomon system use the same values
 * This only works with UBX rovers V3.2+ and NVS rovers V2.2+, DO NOT CHANGE THE VALUES IF THE SYSTEM HAS A ROVER UNDER V2.2 OR IT WILL CRASH
 * This only affects UBX rovers
 *
 * GM_BASE_STATION_BBB:2.06
 * Fixed and tested support for the NEO-F9P GNSS module (UBX Protocol)
 * .pos and raw binary data file names have been reverted to containing "rxNVS" for compatibility purposes
 * Raw binary data file names now have an extension depending on their protocol (ubx or nvs)
 * Rtkpost_0.conf now uses combined pass, doubling compute time but providing better results
 *
 * GM_BASE_STATION_BBB:2.05
 * Remove unnecessary packages and add back ntp to get accurate time on the BBB even when no measures are made
 *
 * GM_BASE_STATION_BBB:2.04
 * Upgrade from Debian 11.7 IoT to a homemade Debian 11.11 image. This both updates software and reduces the size of the image.
 * The code from version 2.03 is compatible with this version and vice versa, only the image that hosts the code and its creation change.
 * Both going from a base image and creating your image from scratch are functional, but creating it from scratch is recommended as it is better guided and better maintained.
 *
 * GM_BASE_STATION_BBB:2.03
 * Add a debug parameter in the config .ini file to store (or not) the screenlog files from the BBB
 * Adda general parameter in the config .ini file to update BUILD_UNIX_EPOCH_TIME, BUILD_UNIX_EPOCH_TIME is the default so it is still good to keep it up to date
 * These parameters are not compatible with older BBB versions and need to be removed from the config file when incompatible
 * Uploading files now waits until the upload folder is empty or until the timeout happens instead of always waiting the full timeout
 * Session duration of 0 minutes is not valid anymore, this avoids the base and rovers being stuck in an endless session
 * Wakeup period above 10 days is not valid anymore, this avoids the base and rovers being off for up to 45 days (65535 minutes)
 * Lower the script timeout to 30s to be sure the BBB shuts down before the session starts
 *
 * GM_BASE_STATION_BBB:2.02
 * The BBB now uses "overlayroot" which separates the filesystem in two partitions :
 * - The lower partition which is read-only and consists of the filesystem in the state it was when the MMC is flashed
 * - The upper partition which is read-write and consists of all the changes done to the filesystem while the BBB is on
 * The upper partition gets completely erased when the BBB turns off so all permanent changes need to be made to the lower partition
 * This should mitigate corruption of the BBB partly
 * The code works the same but the compiled binary is not compatible with older versions !
 *
 * GM_BASE_STATION_BBB:2.01
 * Added support for the NEO-F9P GNSS module (UBX Protocol)
 *
 * GM_BASE_STATION_BBB:2.00
 * VERY LARGE UPDATE to move BBB code to Debian 11
 * Removed unused code
 * Implemented rigorous documentation of functions
 * Made comments more concise and clear (hopefully)
 * Automatically upload screen logs to FTP
 * Bugfixes
 * The program flow is the same, and behaviour is largely unchanged
 * From an outside view (almost) everything is the same
 * The compiled binary is not compatible with older versions !
 *
 * GM_BASE_STATION_BBB:1.73
 * Add logs about internet presence and FTP curl error
 * Prevent FTP access attempt when internet is not present
 * Cope with slow internet access establishment by increasing
 *     delay from 60s to 90s before checking exe/script/ini on FTP
 * Cope with slow system DNS access establ. by using specific DNS servers
 * Update BUILD_UNIX_EPOCH_TIME to 1st jan. 2023
 *
 * GM_BASE_STATION_BBB:1.72
 * week_rollover_patch uses BUILD_UNIX_EPOCH_TIME as a reference in the past to detect week roll over bug.
 * The bug fix is valid during 19 years since BUILD_UNIX_EPOCH_TIME which should be updated at each build.
 *
 * GM_BASE_STATION_BBB:1.71
 * week_rollover_patch is applied to time value received from MSP430 and used as system time.
 * This is a patch for GPS chip NVS 0xF5 frame that is affected by a "6 april 2019" week roll over bug.
 *
 * GM_BASE_STATION_BBB:1.70
 * .ini file [FTP] BASE_URL now accepts URL with or without heading "ftp://" even with IP address
 *
 * GM_BASE_STATION_BBB:1.69
 * CPU usage has been improved in both tasks (main and ftp_task)
 * In host_interface.c host_interface_get_frame function use new uart_wait_ready to sleep and timeout between bytes
 * In ftp_task.c ftp_task waits 10ms (signal interruptible) between each iteration
 *
 * GM_BASE_STATION_BBB:1.68
 * RTKLIB version with external leap seconds file is used
 * A file named "/home/debian/leapseconds.txt" is used
 *
 * GM_BASE_STATION_BBB:1.67
 * ini file has 1 new parameter :
 *    [DEBUG] UPLOAD_TIMEOUT_IN_SECONDS     (default = 60)
 * Previous value of 20 was too short
 * The wait implementation changed from usleep to nanosleep within a loop against signal interruption
 *
 * GM_BASE_STATION_BBB:1.66
 * ini file has 2 new parameters :
 *    [DEBUG] CONVBIN_TIMEOUT_IN_SECONDS    (default = 20)
 *    [DEBUG] RNX2RTKP_TIMEOUT_IN_MINUTES   (default = 2)
 * Previous hardcoded value of 5 resp. 1 was too short
 *
 * GM_BASE_STATION_BBB:1.65
 * rxInfo MD5 information has been corrected (it was swapped between BBB and RNX2RTKP)
 *
 * GM_BASE_STATION_BBB:1.64
 * - ini command file contains new entry [DEBUG] RESET_BASE=1 to reset the whole base.
 *    The implementation works also with GM_BASE_STATION_MSP V1.9 which doesn't implement specific base reset command.
 *    When the RESET_BASE is required, the base is set in CONTINOUS mode to avoid BBB shutdown.
 *    After parameters sent, BBB deactivates UART which makes a trap next start session (because it doesn't answer)
 *
 * GM_BASE_STATION_BBB:1.63
 * - Script timeout set to 20s to uncompress GM_SCRIPT.tar.gz and 120s more to execute it
 *
 * GM_BASE_STATION_BBB:1.62
 * - calculate md5 of GM_BASE_STATION_BBB, convbin and rnx2rtkp and store them in rxInfo
 * - Obtain GMBASE SD size and store it in rxInfo
 *
 * GM_BASE_STATION_BBB:1.61
 *
 * - The default values have been changed because previous values were no more usable:
 *      Non Continuous mode, 1 minute of measurement each 10 minutes
 *
 * - An error in .ini file leads to use of preceding parameters and no more default values (which were no more usable in last version)
 *        This is true for FTP and SD card .ini file
 *
 * - If a ini parameter is not used (misspelled in ini for example), an read error is generated and previous parameters set is kept
 *
 * - Ini file lines are no more limited to 200 characters.
 *    Previously, the file interpretation failed, an empty .err file was uploaded and non-coherant parameters were used
 *
 *
 * GM_BASE_STATION_BBB:1.6
 * - If FTP contains a "GM_SCRIPT.tar.gz" archive file, it is downloaded, extracted and the contained script named "GM_SCRIPT.sh" is executed.
 *    The new download sequence is, if preceeding misses,
 *      1) New executable       "GM_BASE_STATION_BBB"
 *      2) Script archive       "GM_SCRIPT.tar.gz"
 *      3) Configuration file   "GM_BASE_STATION.ini"
 *
 * GM_BASE_STATION_BBB:1.5
 * - rxInfo files now contains MCU_FIRMWARE, BBB_VERSION and BBB_MAC.
 * - In non continuous mode, end of previous session (rx_end_previous_session) is not done on new session (BBB_PREPARE_NEW_SESSION), because already done before rtk treatment (BBB_START_TREATMENT).
 *   This caused failure and exit of the application in ubuntu 16.04 (but not in ubuntu 14.04)
 * - In continuous mode, FTP parameters read is attempted 3 minutes after GET_FTP_PARAMETERS is received (to give time to GSM connection which has been powered up)
 * - In non continuous mode, FTP parameters read is attempted 1 minute after GET_FTP_PARAMETERS is received (to give time to GSM connection which is up since ~35s with BBB)
 *
 * GM_BASE_STATION_BBB:1.4
 * - In continuous mode, based on [DEBUG] CONTINUOUS_GSM_ON_USB_OFF_AFTER_MINUTES .ini file parameter, USB is powered down and up (default is 10 minutes)
 *      Powered up when FTP params are asked (differ the access 1 minute after GSM on USB power up)
 *      It allows to power cycle a 3G USB stick
 * - In continuous mode, based on [DEBUG] RESET_ON_GSM_ON_USB_MISS and CONTINUOUS_GSM_ON_USB_OFF_AFTER_MINUTES .ini file parameter,
 *    BBB can be reset if GSM (phy) miss more than 5 times when verified at usb power down time.
 * - In non continuous mode, RTKLIB actions are done with timeout (1minute for each rnx2rtkp and 5 seconds for each convbin)
 * - In non continuous mode, [RTKLIB] TREATMENT_MAX_IN_MINUTES (default 20) allow MCU to reset BBB if end of treatment is not communicated within this time.
 *
 * GM_BASE_STATION_BBB:1.3
 * - FTP local test file is now created to allow test upload (previously it failed if file was not found).
 * - FTP distant test file is deleted after test
 * - FTP BASE_URL in .ini file does no more require ending '/' (it is internally added if misses)
 * - Normal mode, .ini file parameter NON_CONTINUOUS_STORE_BINR_TO_FTP (false by default)
 * - .err file is uploaded on error only
 *
 * GM_BASE_STATION_BBB:1.2
 * - Memory leak fixed in "util.c" dir_files_enum_stop
 * - ftp_task no more uses a signal to wait 10s, it waits
 *
 * GM_BASE_STATION_BBB:1.1
 * - dirFiles functions have been improved to avoid starvation of main task VS FTP task when trying to upload data when network is down.
 * - Signal handlers for timer (ftp_task and host_interface) don't call any async unsafe functions
 * - Updates are possible by placing new "GM_BASE_STATION_BBB" in SDCard root
 *
 * GM_BASE_STATION_BBB:1.0
 * - IND_NVS_PART_NO_ANSWER and IND_INFORMATION_NO_ANSWER are implemented like IND_NVS_PART and IND_INFORMATION but doesn't answer.
 *   It allows MSP430 to send NVS_PART without receiving answer
 * - If eth0 not detected at boot, the IND_AWAKE is not sent to host (which leads to reboot) and BBB is shutdown
 *
 * GM_BASE_STATION_BBB:0.9
 * - rx_end_previous_session() behaves according to previousSessionContinuousMode set by rx_nvs_init_session();
 *    This allow usage of current session when switching from Continuous mode to Normal mode
 *
 * GM_BASE_STATION_BBB:0.8
 * - In BBB_PREPARE_NEW_SESSION old files are renamed with UTC, new files are named without UTC
 * - x, y, z coordinates are added in rxInfo for GPS
 * - At startup time sync is no more awaited (NTP is disabled)
 * - Default values set to Continuous mode, session 1minute
 *
 * GM_BASE_STATION_BBB:0.7
 * - BBB_INDICATE_SLEEP_WAKEUP_PERIOD added (for dev & dbg)
 * - BBB_SET_TIME command has been implemented to set system time
 * - BBB_START_TREATMENT is now answered immediately and not after treatment...
 * - RxInfo file is now written in ASCII and contains information about BASE_STATION
 *
 * GM_BASE_STATION_BBB:0.6
 * - Non continuous mode is implemented
 * - NVS frame indication is answered to allow verification
 * - Corrected a bug that avoided to treat too long filenames. That was the case with GPS_ID > 9 files!
 * - Latitude, longitude and altitude for gps reference are now encoded as string
 * - Command GET_PARAMETERS splitted into SET_SESSION_NUMBER, SET_STATION_NAME and GET_FTP_PARAMETERS
 * - RESET_GPS ini file command implemented (0..15 or 255 for multicast)
 *
 *  GM_BASE_STATION_BBB:0.5
 * - On new session number, currently constituted frames are no more discarded, it droves to data loss
 *
 *  GM_BASE_STATION_BBB:0.4
 *
 * - Added GM_BASE_STATION_BBB executable retrieved in FTP base station directory
 *   sync is called before resetting on new executable retrieved
 * - log file is no more uploaded to ftp (depends on ENABLE_RX_NVS_LOG_FILE value)
 * - Accept rx NVS frames of session == currentSession or currentSession - 1
 * - Files are named with session number
 *
 GM_BASE_STATION_BBB:0.3
 *
 * Added statistic by GPSID NVS frame fragment
 * Added IND_INFORMATION frame decoding
 *
 */

#define GPS_MAX_COUNT 16
#define GPS_DATA_FRAME_MAX_COUNT 2000 // Bytes

// DEFAULT values used when ini file contains errors
#define GENERAL_WAKEUP_PERIOD_IN_MINUTES_DEFAULT    12

#define MEASURE_SESSION_DURATION_IN_MINUTES_DEFAULT 1
#define MEASURE_CONSTELLATIONS_DEFAULT              13 // 0b00001101 = GLO L1 GAL L1+L5 GPS L1
#define MEASURE_SYNC_ON_UNIX_TIMESTAMP_DEFAULT      0
#define MEASURE_SYNC_SHIFT_IN_MINUTES_DEFAULT       720

#define ISM_MULTICAST_TX_COUNT                      3

#define FTP_BASE_URL_DEFAULT                        "ftp://ftp.REDACTED.com/REDACTED/"
#define FTP_PORT_DEFAULT                            21
#define FTP_USERPWD_DEFAULT                         "REDACTED:REDACTED"
#define FTP_CONNECTION_TIMEOUT_SECONDS_DEFAULT      15

#define GPS_REFERENCE_GPS_MODULE_DEFAULT            0
#define GPS_REFERENCE_LATITUDE_DEFAULT              "0"
#define GPS_REFERENCE_LONGITUDE_DEFAULT             "0"
#define GPS_REFERENCE_ALTITUDE_DEFAULT              "0"

#define RTKLIB_TREATMENT_MAX_IN_MINUTES_DEFAULT     20 // max 16 rovers x 1min (rnx2rtkp) + 1 min convbin + 1min FTP upload + 1min margin

#define DEBUG_LOG_FILE_ENABLED_DEFAULT              false
#define DEBUG_STORE_BINR_TO_SD_DEFAULT              true
#define DEBUG_STORE_BINR_TO_FTP_DEFAULT             true
#define DEBUG_STORE_SCREENLOG_TO_FTP_DEFAULT        false
#define DEBUG_RESET_GPS_DEFAULT                     16
#define DEBUG_RESET_BASE_DEFAULT                    false
#define DEBUG_CONVBIN_TIMEOUT_IN_SECONDS_DEFAULT    20
#define DEBUG_RNX2RTKP_TIMEOUT_IN_MINUTES_DEFAULT   2
#define DEBUG_UPLOAD_TIMEOUT_IN_SECONDS_DEFAULT     120

#define gps_time2utc(x) (x-18) // As of 2024 16 October GPS-UTC Offset = 18s

#define SYSTEM_SHUTDOWN_STR  "halt"

#define LOCAL_ABS_PATH       "/home/debian"
// This path is read-only unless remounted, it contains the permanent files and is only used when we want to change configurations and binaries
#define FS_PATH_RO           "/media/root-ro"
#define LOCAL_ABS_PATH_RO    FS_PATH_RO LOCAL_ABS_PATH
#define BIN_ABS_PATH         "/home/debian/bin"
#define TEMP_ABS_PATH        LOCAL_ABS_PATH  "/gm_temp"
#define TEMP_ABS_PATH_RO     FS_PATH_RO TEMP_ABS_PATH

#define RTKPOST_ABS_PATH     LOCAL_ABS_PATH "/rtkpost"

#define CONVBIN_ABS_PATH     TEMP_ABS_PATH "/convbin"
#define RNX2RTKP_ABS_PATH    TEMP_ABS_PATH "/rnx2rtkp"
#define STOREFTP_ABS_PATH_RO TEMP_ABS_PATH_RO "/store_ftp"
#define RECEIVED_ABS_PATH    TEMP_ABS_PATH "/received"
#define CALCSTAT_ABS_PATH    TEMP_ABS_PATH "/calcstat"

#define RNX2RTKP_REF_ABS_PATH RNX2RTKP_ABS_PATH "/ref"

#define RNX2RTKP_REF_OBS_FILENAME "obs"
#define RNX2RTKP_REF_NAV_FILENAME "nav"

#define RNX2RTKP_REF_OBS_ABS_FILENAME RNX2RTKP_REF_ABS_PATH "/" RNX2RTKP_REF_OBS_FILENAME
#define RNX2RTKP_REF_NAV_ABS_FILENAME RNX2RTKP_REF_ABS_PATH "/" RNX2RTKP_REF_NAV_FILENAME

#define CONVBIN_EXE_ABS_PATH BIN_ABS_PATH  "/convbin"
#define RNX2RTKP_EXE_ABS_PATH BIN_ABS_PATH "/rnx2rtkp"

#define LEAPSECONDS_ABS_FILENAME LOCAL_ABS_PATH "/leapseconds.txt"

#define EXE_FILENAME "gm_base_station_bbb"
#define EXE_ABS_PATH LOCAL_ABS_PATH "/" EXE_FILENAME

#define CONFIG_FILENAME "GM_BASE_STATION.ini"
#define ERROR_FILENAME  "GM_BASE_STATION.err"

#define ARCHIVE_FILENAME "GM_SCRIPT.tar.gz"
#define SCRIPT_FILENAME  "GM_SCRIPT.sh"


typedef struct {
  uint8_t logFileEnable;
  uint8_t storeBinrToSD;
  uint8_t storeBinrToFtp;
  uint8_t storeScreenlogToFtp;
  uint8_t resetGPS;
  uint8_t resetBase;
  uint8_t convbinTimeoutInSeconds;
  uint8_t rnx2rtkpTimeoutInMinutes;
  uint8_t uploadTimeoutInSeconds;
} debug_t;


typedef struct {
  uint16_t wakeupPeriodInMinutes;
  uint64_t unixEpochTime;
} general_t;


typedef struct {
  uint8_t sessionDurationInMinutes;
  uint8_t constellations; // Encodes frequencies for GPS, Galileo and Glonass : 0b00001111 in order : GLO L1, GAL L1+L5, GPS L5, GPS L1
  uint8_t syncOnUnixTimestamp;
  uint16_t syncShiftInMinutes;
} measure_t;


typedef struct {
  uint8_t  multicastTxCount;
} ism_t;


typedef struct {
  char baseUrl[256];
  uint16_t port;
  char userPwd[64];
  uint8_t connectionTimeoutSeconds;
  bool updated;
} ftp_t;


typedef struct {
  uint8_t gpsModule;
  char latitude [16];
  char longitude[16];
  char altitude[16];
} gps_reference_t;


typedef struct {
  uint8_t treatmentMaxInMinutes;
} rtklib_t;


#endif // __GM_BASE_STATION_BBB_H__ 
