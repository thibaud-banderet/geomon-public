/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     11.08.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     uart.c

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Uart communication

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#include "uart.h"

#include "util.h"

#include <fcntl.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>


static int uartFileDescriptor;
static struct termios oldTio;
static data_received_callback_t dataReceivedCallback;


static int uart_get_read_available(void) {
  int bytesAvail;
  ioctl(uartFileDescriptor, FIONREAD, &bytesAvail);
  return bytesAvail;
}


uint16_t uart_read(uint8_t* data, uint16_t size) {
  return read(uartFileDescriptor, data, size);
}


uint16_t uart_write(const uint8_t* data, uint16_t size) {
  return write(uartFileDescriptor, data, size);
}


void uart_close(void) {
  tcsetattr(uartFileDescriptor, TCSANOW, &oldTio);
  close(uartFileDescriptor);
}


bool uart_wait_ready(long timeoutSec, long timeoutUsec) {
  fd_set rfds;
  int ret;
  struct timeval tv;

  do {
    // On error, sets and timeout are undefined
    tv.tv_sec = timeoutSec;
    tv.tv_usec = timeoutUsec;
    FD_ZERO(&rfds);
    FD_SET(uartFileDescriptor, &rfds);

    if ((timeoutSec != 0) || (timeoutUsec != 0)) {
      ret = select(uartFileDescriptor + 1, &rfds, NULL, NULL, &tv);
    } else {
      ret = select(uartFileDescriptor + 1, &rfds, NULL, NULL, NULL);
    }
  } while (ret < 0);

  return ret;
}


// Hide status to registered function
// Status == signal, here SIGIO == 29
static void signal_handler_io(int status) {
  if (uart_get_read_available()) {
    // Received SIGIO signal
    if (dataReceivedCallback) {
      dataReceivedCallback();
    }
  }
}


bool uart_open(data_received_callback_t callback) {
  struct termios newTio;
  struct sigaction saio;

  // open the device to be non-blocking (read will return immediately)
  uartFileDescriptor = open(MODEMDEVICE, O_RDWR | O_NOCTTY | O_NONBLOCK);
  if (uartFileDescriptor < 0) {
    perror(MODEMDEVICE); 
    return false;
  }

  dev_printf("Host interface opened %s @ %s[bps]\n", MODEMDEVICE, BAUDRATE_STR);

  // install the signal handler before making the device asynchronous
  dataReceivedCallback = callback;
  saio.sa_handler = signal_handler_io;
  sigemptyset(&saio.sa_mask);
  saio.sa_flags = 0;
  saio.sa_restorer = NULL;
  sigaction(SIGIO, &saio, NULL);

  // allow the process to receive SIGIO
  fcntl(uartFileDescriptor, F_SETOWN, getpid());
  // Make the file descriptor asynchronous (the manual page says only
  //   O_APPEND and O_NONBLOCK, will work with F_SETFL...)
  fcntl(uartFileDescriptor, F_SETFL, O_ASYNC);

  tcgetattr(uartFileDescriptor, &oldTio); // save current port settings

  newTio.c_cflag = BAUDRATE | CS8 | CLOCAL | CREAD;

  // Input mode flags
  newTio.c_iflag = 0;

  // Output mode flags
  newTio.c_oflag = 0;

  // Local mode flags
  newTio.c_lflag = 0;

  newTio.c_cc[VMIN] = 0;
  newTio.c_cc[VTIME] = 0;
  tcflush(uartFileDescriptor, TCIFLUSH);
  tcsetattr(uartFileDescriptor, TCSANOW, &newTio);

  return true;
}