/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     07.08.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     util.h

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Utilities

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#ifndef __UTIL_H__
#define __UTIL_H__

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>


#define TRAP() while(1);
#define ASSERT(x) {if (!(x)) {TRAP();}}

#define MIN(x, y) ((x) < (y) ? (x) : (y))
#define MAX(x, y) ((x) > (y) ? (x) : (y))
#define ABS(x)   ((x) > 0 ? (x) : (-x))

#define array2uint32_t(x) ((((uint8_t*)(x))[0] << 24) + (((uint8_t*)(x))[1] << 16) + (((uint8_t*)(x))[2] << 8) + (((uint8_t*)(x))[3]))
#define array2uint16_t(x) ((((uint8_t*)(x))[0] << 8) + (((uint8_t*)(x))[1]))

#define err_exit(msg)   do { perror(msg); exit(EXIT_FAILURE); \
                       } while (0)

#define VERBOSE

#ifdef VERBOSE
#define dev_printf my_logger
#else
#define dev_printf(...)
#endif



/**
 * Logs a format string into the debug socket
 * @param fmt the format string to log, truncated to 256 bytes
 * @return the amount of bytes written
 */
int my_logger(const char* fmt, ...);


/**
 * Runs a command and writes the result in a string
 * @param cmd the command to run
 * @param pResult the string to write the result in
 * @param resultMaxSize maximum amount of bytes to write in pResult
 * @return true on success, false on error
 */
bool get_cmd_output(const char* cmd, char* pResult, uint16_t resultMaxSize);


/**
 * Copies a file from source to destination
 * @param source the source to copy from
 * @param dest the destination to copy to
 * @return true on success, false on error
 */
bool copy_file(const char* source, const char* dest);


/**
 * Gets a string summarizing the UTC time
 * The format is yymmdd_hhmmss_
 * In case of error, "140101_000000_" is returned
 * @param str the string to write the result in
 */
void get_utc_string(char* str);


/**
 * Creates a directory unless it already exists
 * @param directory the path of the directory to create
 */
void dir_create(const char* directory);


/**
 * Renames files in a directory by adding a prefix
 * @param directory the path of the directory in which to rename files
 * @param prefix the prefix to add to files
 */
void dir_files_rename_with_prefix(const char* directory, const char* prefix);


/**
 * Deletes empty files in a directory
 * @param directory the path of the directory in which to remove empty files
 */
void dir_files_delete_empty_files(const char* directory);


/**
 * Deletes all files in a directory
 * @param directory the path of the directory in which to remove all files
 */
void dir_files_delete_all_files(const char* directory);


/**
 * Deletes all files that match a string in a directory
 * @param directory the path of the directory in which to remove matching files
 * @param string the string to match filenames on
 */
void dir_files_delete_matching_files(const char* directory, char* string);


/**
 * Moves files from one directory to another
 * @param destDir the path of the destination directory
 * @param srcDir the path of the source directory, has to be on the same filesystem as destDir
 * @param deleteEmptyFiles whether to delete empty files or to keep them
 */
void dir_files_move(const char* destDir, const char* srcDir, bool deleteEmptyFiles);


/**
 * Moves files from one directory to another if they contain a string
 * @param destDir the path of the destination directory
 * @param srcDir the path of the source directory, has to be on the same filesystem as destDir
 * @param string the string to check whether filenames contain it
 */
void dir_files_move_matching_files(const char* destDir, const char* srcDir, char* string);


/**
 * Checks if a directory is empty or not
 * @param directory the directory to check
 * @return true if the directory is empty, false otherwise
 */
bool dir_is_empty(const char* directory);


/**
 * Returns an iterator on files of a directory
 * @param dir the path of the directory to enumerate
 * @return an iteratory on the files or NULL if there was an error
 */
void* dir_files_enum_start(const char* dir);


/**
 * Checks whether there still is a certain file in the iterator
 * @param pHandle the iterator to check in
 * @param filename the filename to look for
 * @return true if a file was found, false otherwise
 */
bool dir_files_enum_next(void* pHandle, char* filename);


/**
 * Frees all files from an iterator, effectively stopping it
 * @param pHandle the iterator to stop
 */
void dir_files_enum_stop(void* pHandle);


/**
 * Prints a hex values as a string
 * @param hex the hex values to print
 * @param size how many hex values are contained in hex
 */
void print_hex(uint8_t* hex, uint8_t size);


/**
 * Prints the current date
 */
void print_date(void);


/**
 * Prints the current date, only if it has not been printed yet
 */
void print_new_date_only(void);


/**
 * Checks whether an executable is already running
 * @param executableName the name of the executable to check
 * @return true if it is not running yet, otherwise false
 */
bool is_first_instance(char* executableName);


/**
 * Checks whether this command is called by a privileged user
 * @return true if it is ran by a privileged user, otherwise false
 */
bool is_privileged_user(void);


/**
 * Initializes a debug socket for all dev_printf() calls to be redirected to
 * @param remoteHost the remote host address
 * @param portNumber the port number of the socket on the host
 * @return true on success, false otherwise
 */
bool dbg_socket_init(char* remoteHost, int portNumber);


/**
 * Checks if there is a working internet connection by pinging google.com
 * @return true if there is a working internet connection, false otherwise
 */
bool is_internet_present(void);


/**
 * Gets the 6 bytes of the am335x's MAC
 * @param pMac the list of ints to write the bytes in
 */
void am335x_get_mac(uint8_t* pMac);


/**
 * Checks whether the given filename starts with the UTC prefix YYMMDD_HH
 * @param filename the filename to check
 * @return true if the filename starts with the prefix, false otherwise
 */
bool has_prefix(char* filename);


#endif // __UTIL_H__
