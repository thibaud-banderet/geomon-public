/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     08.09.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     util.c

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Utilies

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#include "util.h"

#include <errno.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h> 
#include <netdb.h>

#include <ctype.h>
#include <stdarg.h>
#include <string.h>


#define MAP_SIZE 4096UL
#define MAP_MASK (MAP_SIZE - 1)

#define AM335x_MAC_ID0_LO 0x44E10630
#define AM335x_MAC_ID0_HI 0x44E10634


typedef struct {
  struct dirent** nameList; // list
  int count;                // list size
  int i;                    // iteration current position
} dir_files_iterator_t;


int dbgSocketSocketDesc;
bool dbgSocketConnected = false;


bool get_cmd_output(const char* cmd, char* pResult, uint16_t resultMaxSize) {
  FILE* fp;
  size_t resultSize = 0;

  dev_printf("Running command: %s\n", cmd);
  fp = popen(cmd, "r");
  if (fp == NULL) {
    dev_printf("Failed to run\n");
    return false;
  }

  fgets(pResult, resultMaxSize, fp);

  // Replace any ending newline by 0 to terminate the string
  resultSize = strlen(pResult);
  if (resultSize) {
    if (pResult[resultSize - 1] == '\n') {
      pResult[resultSize - 1] = 0;
    }
  }

  pclose(fp);

  return true;
}


bool copy_file(const char* source, const char* dest) {
  pid_t pid;
  int status;
  if (!source || !dest) {
    dev_printf("copy_file: source or dest is NULL\n");
    return false;
  }

  char systemCmd[256] = "";
  snprintf(systemCmd, sizeof(systemCmd), "cp %s %s", source, dest);
  int ret = system(systemCmd);
  return !ret;
}


void dir_create(const char* directory) {
  struct stat st = {0};

  if (stat(directory, &st) == -1) {
    if (mkdir(directory, 0700) == -1) {
      dev_printf("Creating directory %s failed: %s\n", directory, strerror(errno));
    }
  }
}


void dir_files_rename_with_prefix(const char* directory, const char* prefix) {
  void* dirFilesHandle;
  char filename[128];
  char src[128];
  char dest[128];
  int status;

  dev_printf("Adding prefix '%s' to files in %s\n", prefix, directory);

  dirFilesHandle = dir_files_enum_start(directory);
  while (dir_files_enum_next(dirFilesHandle, filename)) {
    sprintf(src, "%s/%s", directory, filename);
    sprintf(dest, "%s/%s%s", directory, prefix, filename);

    dev_printf("Renamed from %s to %s\n", src, dest);
    status = rename(src, dest);
    if (status != 0) {
      dev_printf("Error: %s\n", strerror(errno));
    }

  }
  dir_files_enum_stop(dirFilesHandle);
}


void dir_files_move(const char* destDir, const char* srcDir, bool deleteEmptyFiles) {
  void* dirFilesHandle;
  char filename[128];
  char src[128];
  char dest[128];
  bool move;
  struct stat st;

  if (deleteEmptyFiles) {
    dev_printf("Moving files (deleting empty files)\n");
  } else {
    dev_printf("Moving files (keeping empty files)\n");
  }
  dev_printf("\tFrom %s to %s\n", srcDir, destDir);

  dirFilesHandle = dir_files_enum_start(srcDir);
  while (dir_files_enum_next(dirFilesHandle, filename)) {
    sprintf(src, "%s/%s", srcDir, filename);
    sprintf(dest, "%s/%s", destDir, filename);

    move = true;
    if (deleteEmptyFiles) {
      if (stat(src, &st) == 0) {
        if (st.st_size == 0) {
          move = false;
          if (remove(src) == 0) {
            dev_printf("Deleted empty file: %s\n", filename);
          } else {
            dev_printf("Failed to delete empty file: %s\n", filename);
          }
        }
      } else {
        dev_printf("stat failed\n");
      }
    }

    if (move) {
      int status;
      dev_printf("Moved from %s to %s\n", src, dest);
      status = copy_file(src, dest);
      if (status != 1) {
        dev_printf("Error copying: %s\n", strerror(errno));
      }
      status = remove(src);
      if (status != 0) {
        dev_printf("Error removing: %s\n", strerror(errno));
      }
    }
  }
  dir_files_enum_stop(dirFilesHandle);
}


void dir_files_move_matching_files(const char* destDir, const char* srcDir, char* string) {
  void* dirFilesHandle;
  char filename[128];
  char src[128];
  char dest[128];
  int status;

  dev_printf("Moving files containing '%s'\n", string);
  dev_printf("\tFrom %s to %s\n", srcDir, destDir);

  dirFilesHandle = dir_files_enum_start(srcDir);
  while (dir_files_enum_next(dirFilesHandle, filename)) {
    if (strstr(filename, string) != NULL) {
      sprintf(src, "%s/%s", srcDir, filename);
      sprintf(dest, "%s/%s", destDir, filename);

      dev_printf("Moved from %s to %s\n", src, dest);
      status = rename(src, dest);
      if (status != 0) {
        dev_printf("Error: %s\n", strerror(errno));
      }
    }
  }
  dir_files_enum_stop(dirFilesHandle);
}


void dir_files_delete_matching_files(const char* directory, char* string) {
  void* dirFilesHandle;
  char filename[128];
  char src[128];

  dev_printf("Deleting files from %s containing '%s'\n", directory, string);

  dirFilesHandle = dir_files_enum_start(directory);
  while (dir_files_enum_next(dirFilesHandle, filename)) {
    if (strstr(filename, string) != NULL) {
      sprintf(src, "%s/%s", directory, filename);
      remove(src);
      dev_printf("Deleted %s\n", filename);
    }
  }
  dir_files_enum_stop(dirFilesHandle);
}


void dir_files_delete_all_files(const char* directory) {
  void* dirFilesHandle;
  char filename[128];
  char src[128];

  dev_printf("Deleting all files from %s\n", directory);

  dirFilesHandle = dir_files_enum_start(directory);
  while (dir_files_enum_next(dirFilesHandle, filename)) {
    sprintf(src, "%s/%s", directory, filename);
    remove(src);
    dev_printf("Deleted %s\n", filename);
  }
  dir_files_enum_stop(dirFilesHandle);
}


void dir_files_delete_empty_files(const char* directory) {
  void* dirFilesHandle;
  char filename[128];
  char src[128];
  struct stat st;

  dev_printf("Deleting empty files from %s\n", directory);

  dirFilesHandle = dir_files_enum_start(directory);
  while (dir_files_enum_next(dirFilesHandle, filename)) {
    sprintf(src, "%s/%s", directory, filename);
    if (stat(src, &st) == 0) {
      if (st.st_size == 0) {
        if (remove(src) == 0) {
          dev_printf("Deleted empty file %s\n", filename);
        } else {
          dev_printf("Failed to delete empty file %s\n", filename);
        }
      }
    } else {
      dev_printf("stat failed\n");
    }
  }
  dir_files_enum_stop(dirFilesHandle);
}


static int dir_files_scandir_filter(const struct dirent* dirEntry) {
  return dirEntry->d_type == DT_REG;
}


void* dir_files_enum_start(const char* dir) {
  dir_files_iterator_t* pIterator;

  pIterator = malloc(sizeof(dir_files_iterator_t));
  if (pIterator == NULL) {
    perror("dir_files_enum_start malloc failed");
    return NULL;
  }

  pIterator->i = 0;
  pIterator->count = scandir(dir, &pIterator->nameList, dir_files_scandir_filter, alphasort);

  if (pIterator->count < 0) {
    free(pIterator);
    perror("dir_files_enum_start scandir failed");
    return NULL;
  }

  return pIterator;
}


bool dir_files_enum_next(void* pHandle, char* filename) {
  dir_files_iterator_t* pIterator = pHandle;

  if (pIterator == NULL) {
    perror("dir_files_enum_next called with null pHandle");
    return false;
  }

  if (pIterator->i < pIterator->count) {
    sprintf(filename, "%s", pIterator->nameList[pIterator->i++]->d_name);
    return true;
  } else {
    return false;
  }
}


void dir_files_enum_stop(void* pHandle) {
  dir_files_iterator_t* pIterator = pHandle;

  if (pIterator == NULL) {
    perror("dir_files_enum_stop called with null pHandle");
    return;
  }

  for (int i = 0; i < pIterator->count; i++) {
    free(pIterator->nameList[i]);
  }
  free(pIterator->nameList);
  free(pIterator);
}


void get_utc_string(char* str) {
  time_t t = time(NULL);
  struct tm* tmptr = gmtime(&t);

  if (tmptr) {
    if (!strftime(str, 15, "%y%m%d_%H%M%S_", tmptr)) {
      sprintf(str, "140101_000000_");
    }
  }
}


void print_hex(uint8_t* hex, uint8_t size) {
  for (uint8_t i = 0; i < size; i++) {
    dev_printf("0x%02X ", hex[i]);
  }
  dev_printf("\n");
}


void print_date(void) {
  time_t rawTime;
  struct tm* timeInfo;
  char date[64];

  rawTime = time(NULL);
  timeInfo = localtime(&rawTime);
  strftime(date, 64, "%c", timeInfo);
  dev_printf("Timestamp : %s\n", date);
}


void print_new_date_only(void) {
  static time_t oldTime = 0;
  time_t rawTime;
  struct tm* timeInfo;
  char date[64];

  rawTime = time(NULL);

  if (oldTime != rawTime) {
    timeInfo = localtime(&rawTime);
    strftime(date, 64, "%c", timeInfo);
    dev_printf("Timestamp : %s\n", date);
  }
  oldTime = rawTime;
}


bool is_privileged_user(void) {
  uid_t uid = getuid();
  uid_t euid = geteuid();

  dev_printf("UID  : '%d'\n", uid);
  dev_printf("EUID : '%d'\n", euid);

  return (euid == 0);
}


bool is_first_instance(char* lockName) {
  int fd;
  fd = open(lockName, O_CREAT + O_RDONLY);
  if (fd > 0) {
    return (flock(fd, LOCK_EX + LOCK_NB) == 0);
  } else {
    dev_printf("Failed to open %s\n", lockName);
    return false;
  }
}


bool dbg_socket_init(char* remoteHost, int portNumber) {
  struct sockaddr_in server;
  struct hostent* hPtr;

  dbgSocketConnected = false;

  dbgSocketSocketDesc = socket(AF_INET, SOCK_STREAM, 0);
  if (dbgSocketSocketDesc == -1) {
    dev_printf("Could not create debug socket\n");
    return false;
  }

  if ((hPtr = gethostbyname(remoteHost)) == NULL) {
    dev_printf("dbg_socket_init: gethostbyname failed\n");
    return false;
  }

  bzero(&server, sizeof(struct sockaddr_in));  // Clear structure memory
  //server.sin_addr.s_addr = inet_addr("10.192.57.196");
  memcpy((char*)&server.sin_addr, hPtr->h_addr, hPtr->h_length);
  server.sin_family = AF_INET;
  server.sin_port = htons(portNumber);

  if (connect(dbgSocketSocketDesc, (struct sockaddr*)&server, sizeof(server)) < 0) {
    dev_printf("dbg_socket_init: Connection error\n");
    return false;
  }

  dev_printf("dbg_socket_init: Connected\n");
  dbgSocketConnected = true;
  return true;
}


static bool dbg_socket_send(char* str) {
  return (send(dbgSocketSocketDesc, str, strlen(str), 0) != -1);
}


int my_logger(const char* fmt, ...) {
  char string[256];

  int n;
  va_list ap;
  va_start(ap, fmt);
  n = vsnprintf(string, sizeof(string), fmt, ap);
  va_end(ap);

  string[sizeof(string) - 1] = 0;

  printf("%s", string);
  if (dbgSocketConnected) {
    dbg_socket_send(string);
  }

  return n;
}


bool is_internet_present(void) {
  bool result = false;
  FILE* f;

  f = popen("ping google.com -c 1 2>/dev/null | grep '1 received'", "r");
  if (f) {
    result = getc(f) != EOF;
  }
  pclose(f);

  return result;
}


static bool read_from_memory(uint32_t address, uint32_t* pReadValue) {
  int fd;
  void* mapBase;
  void* virtAddr;

  if ((fd = open("/dev/mem", O_RDWR | O_SYNC)) == -1) {
    return false;
  }

  mapBase = mmap(0, MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, address & ~MAP_MASK);
  if (mapBase == (void*) -1) {
    close(fd);
    return false;
  }

  virtAddr = mapBase + (address & MAP_MASK);
  *pReadValue = *((unsigned long*) virtAddr);

  if (munmap(mapBase, MAP_SIZE) == -1) {
    close(fd);
    return false;
  }
  close(fd);
  return true;
}


void am335x_get_mac(uint8_t* pMac) {
  uint32_t readValue = 0;
  read_from_memory(AM335x_MAC_ID0_HI, &readValue);
  pMac[0] = (readValue >> 0) & 0xFF;
  pMac[1] = (readValue >> 8) & 0xFF;
  pMac[2] = (readValue >> 16) & 0xFF;
  pMac[3] = (readValue >> 24) & 0xFF;
  readValue = 0;
  read_from_memory(AM335x_MAC_ID0_LO, &readValue);
  pMac[4] = (readValue >> 0) & 0xFF;
  pMac[5] = (readValue >> 8) & 0xFF;
}


bool has_prefix(char* filename) {
  // Prefix is YYMMDD_HH
  if (strlen(filename) < 9) {
      return false;
  }
  
  for (uint8_t i = 0; i < 9; i++) {
      if (!isdigit(filename[i]) && i != 6) {
          return false;
      } else if (i == 6 && filename[i] != '_') {
          return false;
      }
  }
  
  char month[2] = {filename[2], filename[3]};
  if (atoi(month) > 12) {
      return false;
  }
  
  char day[2] = {filename[4], filename[5]};
  if (atoi(day) > 31) {
      return false;
  }
  
  char hour[2] = {filename[7], filename[8]};
  if (atoi(hour) > 23) {
      return false;
  }
  return true;
}


bool dir_is_empty(const char* directory) {
  int n = 0;
  DIR* dir = opendir(directory);
  if (dir == NULL) {
    return true;
  }
  while (readdir(dir) != NULL) {
    if (++n > 2) {
      break;
    }
  }
  closedir(dir);
  if (n <= 2) {
    return true;
  }
  else {
    return false;
  }
}