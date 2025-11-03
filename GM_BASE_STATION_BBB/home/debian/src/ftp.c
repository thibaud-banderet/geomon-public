/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     07.08.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     ftp.c

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Ftp library (based on curl-7.37.1)

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#include "ftp.h"

#include "util.h"

#include <curl/curl.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>


struct FtpFile {
  const char* filename;
  FILE* stream;
};


static char baseUrl[512];
static CURL* curl;
static char url[1024];


void ftp_print_version() {
  curl_version_info_data* data;
  data = curl_version_info(CURLVERSION_NOW);

  dev_printf("Curl age: '%d'\n", data->age);

  if (data->age >= 0) {
    dev_printf("LibCurl version: '%s'\n", data->version);
    if (data->features & CURL_VERSION_ASYNCHDNS) {
      dev_printf("LibCurl features CURL_VERSION_ASYNCHDNS\n");
    } else {
      dev_printf("LibCurl does not feature CURL_VERSION_ASYNCHDNS\n");
    }

  }
  if (data->age >= 1) {
    dev_printf("Ares version: '%s'\n", data->ares);
  }
  if (data->age >= 2) {
    dev_printf("Libidn version: '%s'\n", data->libidn);
  }
}


// This callback is called by curl when data is received from FTP
static size_t write_callback(void* buffer, size_t size, size_t nmemb, void* stream) {
  if (stream) {
	  struct FtpFile* out = (struct FtpFile*)stream;
	  if (out && !out->stream) {
	    out->stream = fopen(out->filename, "wb");
	    if (!out->stream) {
	      dev_printf("Error: Can't open file to write %s (errno = %d)\n", out->filename, errno);
	      return -1;
	    }
	  }
	  return fwrite(buffer, size, nmemb, out->stream);
  }
  return 0;
}


ftp_error_t ftp_init(void) {
  curl_global_init(CURL_GLOBAL_ALL);
  curl = curl_easy_init();
  if (!curl) {
    return FTP_ERR_NOT_INIT;
  }
  return FTP_SUCCESS;
}


ftp_error_t ftp_configure(const char* baseUrlNew, uint16_t port, const char* userPwd, uint8_t connectionTimeoutS) {
  if (strlen(baseUrlNew) > sizeof(baseUrl) - 1) {
    return FTP_ERR_PARAM1;
  }

  strncpy(baseUrl, baseUrlNew, sizeof(baseUrl));

  if (!curl) {
    return FTP_ERR_NOT_INIT;
  }

  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);

  curl_easy_setopt(curl, CURLOPT_PORT, port);
  curl_easy_setopt(curl, CURLOPT_USERPWD, userPwd);
  curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, connectionTimeoutS);
  curl_easy_setopt(curl, CURLOPT_TIMEOUT, connectionTimeoutS);
  curl_easy_setopt(curl, CURLOPT_DNS_SERVERS, "8.8.8.8,208.67.222.222");
  return FTP_SUCCESS;
}


ftp_error_t ftp_uninit(void) {
  if (!curl) {
    return FTP_ERR_NOT_INIT;
  }
  curl_easy_cleanup(curl);
  curl_global_cleanup();

  return FTP_SUCCESS;
}


ftp_error_t ftp_upload_ex(const char* localFile, const char* remoteRelativePath, const char* remoteFilename, bool deleteAfterUpload) {
  ftp_error_t error = FTP_SUCCESS;
  curl_off_t fsize;
  struct stat fileInfo;
  FILE* hdSrc;
  struct curl_slist* headerList = NULL;
  char buf[256];

  if (!curl) {
    dev_printf("FTP not initialized !\n"); 
    return FTP_ERR_NOT_INIT;
  }

  if (stat(localFile, &fileInfo)) {
    dev_printf("Error: Cannot access local file %s\n", localFile); 
    return FTP_ERR_PARAM1;
  }
  fsize = (curl_off_t)fileInfo.st_size;
  hdSrc = fopen(localFile, "rb");
  if (!hdSrc) {
    dev_printf("Error: Cannot open local file %s (errno = %d)\n", localFile, errno); 
    return FTP_ERR_PARAM1;
  }

  if (strlen(baseUrl) + strlen(remoteRelativePath) + strlen(remoteFilename) > sizeof(url) - 1) {
    dev_printf("Error: Remote path to file is too big (>%dchars)\n", sizeof(url) - 1); 
    error = FTP_ERR_PARAM2;
  }
  if (strlen(remoteFilename) > sizeof(buf) - 6) {
    dev_printf("Error: Remote file name is too big (>%dchars)\n", sizeof(buf) - 6); 
    error = FTP_ERR_PARAM3;
  }

  if (error == FTP_SUCCESS) {
    // build a list of commands to pass to libcurl to execute after upload (to rename the uploaded file)
    sprintf(buf, "RNFR %s", UPLOAD_TEMPORARY_FILENAME); // Rename from
    headerList = curl_slist_append(headerList, buf);
    sprintf(buf, "RNTO %s", remoteFilename); // Rename to
    headerList = curl_slist_append(headerList, buf);

    if (deleteAfterUpload) {
      sprintf(buf, "DELE %s", remoteFilename); // Delete
      headerList = curl_slist_append(headerList, buf);
    }

    curl_easy_setopt(curl, CURLOPT_POSTQUOTE, headerList);
    curl_easy_setopt(curl, CURLOPT_READDATA, hdSrc);
    curl_easy_setopt(curl, CURLOPT_INFILESIZE_LARGE, (curl_off_t)fsize);
    // Upload to temporary filename, that way it is clear whether the file was fully uploaded or not
    sprintf(url, "%s%s%s", baseUrl, remoteRelativePath, UPLOAD_TEMPORARY_FILENAME);

    curl_easy_setopt(curl, CURLOPT_URL, url);
    sprintf(url, "%s%s%s", baseUrl, remoteRelativePath, remoteFilename);

    dev_printf("Uploading %s to %s\n", localFile, url);
    curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);

    curl_easy_setopt(curl, CURLOPT_FTP_CREATE_MISSING_DIRS, 1L);  // If directory miss, try to create it

    // Set a pointer to our struct to pass to the callback, here NULL to avoid any write
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, NULL);

    error = curl_easy_perform(curl);

    curl_easy_setopt(curl, CURLOPT_POSTQUOTE, NULL);
    curl_easy_setopt(curl, CURLOPT_UPLOAD, 0L);
    curl_slist_free_all(headerList);

    if ((CURLcode)error != CURLE_OK) {
      dev_printf("Error: curl_easy_perform error (%d)\n", error);
    }
  }

  if (hdSrc) {
    fclose(hdSrc);
  }

  return error;
}


ftp_error_t ftp_upload(const char* localFile, const char* remoteRelativePath, const char* remoteFilename) {
  return ftp_upload_ex(localFile, remoteRelativePath, remoteFilename, false);
}


ftp_error_t ftp_download(const char* localFile, const char* remoteRelativePath, const char* remoteFilename, const char* remoteFilenameRenamed) {
  CURLcode res;
  struct FtpFile ftpFile;
  struct curl_slist* headerList = NULL;

  if (!curl) {
    dev_printf("FTP not initialized !\n");
    return FTP_ERR_NOT_INIT;
  }

  ftpFile.filename = localFile;
  ftpFile.stream = NULL;

  sprintf(url, "%s%s%s", baseUrl, remoteRelativePath, remoteFilename);
  curl_easy_setopt(curl, CURLOPT_URL, url);

  if (remoteFilenameRenamed) {
    char buf[256];

    // build a list of commands to pass to libcurl to execute after successful download (to rename the remote file)
    sprintf(buf, "RNFR %s", remoteFilename); // Rename from
    headerList = curl_slist_append(headerList, buf);
    sprintf(buf, "RNTO %s", remoteFilenameRenamed); // Rename to
    headerList = curl_slist_append(headerList, buf); 
    curl_easy_setopt(curl, CURLOPT_POSTQUOTE, headerList);
  }

  // Set a pointer to our struct to pass to the callback
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &ftpFile);

  dev_printf("Downloading from %s to %s\n", url, localFile);
  res = curl_easy_perform(curl);

  if (remoteFilenameRenamed) {
    curl_easy_setopt(curl, CURLOPT_POSTQUOTE, NULL);
    curl_slist_free_all(headerList);

    if (res == CURLE_OK) {
      dev_printf("FTP file renamed from %s to %s\n", remoteFilename, remoteFilenameRenamed);
    }
  }

  if (ftpFile.stream) {
    fflush(ftpFile.stream);
    fclose(ftpFile.stream);
  }

  if (res != CURLE_OK) {
    dev_printf("Error: %s\n", curl_easy_strerror(res));
    return res;
  }

  return FTP_SUCCESS;
}

