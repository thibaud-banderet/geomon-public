/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     07.08.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     ftp.h

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Ftp library (based on curl-7.37.1)

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#ifndef __FTP_H__
#define __FTP_H__

#include <stdbool.h>
#include <stdint.h>


#define UPLOAD_TEMPORARY_FILENAME "uploadingFile"


typedef enum {
  FTP_SUCCESS = 0,
  // Values 1-99 reserved for CURL error codes
  FTP_ERR_NOT_INIT = 100,
  FTP_ERR_PARAM1,
  FTP_ERR_PARAM2,
  FTP_ERR_PARAM3,
} ftp_error_t;


/**
 * Prints versions of libraries used by FTP
 */
void ftp_print_version(void);


/**
 * Initializes the FTP
 * @return 0 on success, otherwise an error code
 */
ftp_error_t ftp_init(void);


/**
 * Updates FTP parameters
 * @param baseUrlNew FTP URL
 * @param port FTP port
 * @param userPwd username and password combination (username:password)
 * @param connectionTimeoutS how many seconds to wait before giving up on download/upload
 * @return 0 on success, otherwise an error code
 */
ftp_error_t ftp_configure(const char* baseUrlNew, uint16_t port, const char* userPwd, uint8_t connectionTimeoutS);


/**
 * Uploads a local file to a remote path on the FTP
 * @param localFile the path to the file to upload
 * @param remoteRelativePath the path the file will be uploaded to, expects '/' as ending
 * @param remoteFilename the name the file will be uploaded as
 * @param deleteAfterUpload whether to delete the local file once the upload succeeds
 * @return 0 on success, otherwise an error code
 */
ftp_error_t ftp_upload_ex(const char* localFile, const char* remoteRelativePath, const char* remoteFilename, bool deleteAfterUpload);


/**
 * Wrapper for ftp_upload_ex with deleteAfterUpload as false
 * @param localFile the path to the file to upload
 * @param remoteRelativePath the path the file will be uploaded to, expects '/' as ending
 * @param remoteFilename the name the file will be uploaded as
 * @return 0 on success, otherwise an error code
 */
ftp_error_t ftp_upload(const char* localFile, const char* remoteRelativePath, const char* remoteFilename);


/**
 * Downloads a remote file on the FTP to a local path
 * @param localFile the path the file will be downloaded to
 * @param remoteRelativePath the path the file will be downloaded from, expects '/' as ending
 * @param remoteFilename the name of the file to download
 * @param remoteFilenameRenamed what to rename the remote file when the upload succeeds, if NULL, no renaming happens
 * @return 0 on success, otherwise an error code
 */
ftp_error_t ftp_download(const char* localFile, const char* remoteRelativePath, const char* remoteFilename, const char* remoteFilenameRenamed);


/**
 * Uninitializes the FTP
 * @return 0 on success, otherwise an error code
 */
ftp_error_t ftp_uninit(void);


#endif // __FTP_H__
