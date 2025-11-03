/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     11.08.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     host_interface.c

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Host interface (GM_BASE_STATION) communication

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#include "host_interface.h"

#include "uart.h"
#include "util.h"


static uint16_t rxIndex;
static buffer_t* rxBuffer;

static buffer_t txBuffer;
static bool txBufferAvailable;
static host_interface_callback_t rxCallback;


static void rx_frame_complete(void) {
  rxBuffer->size = rxIndex;
  buffer_t* buffer = rxBuffer;
  rxBuffer = NULL;
  rxIndex = 0;
  if (rxCallback != NULL) {
    rxCallback(buffer);
  }
}


bool host_interface_init(void) {
  txBufferAvailable = true;
  return uart_open(NULL);
}


void host_interface_set_data_received_callback(host_interface_callback_t callback) {
  rxCallback = callback;
}


void host_interface_set_rx_buffer(buffer_t* buffer) {
  rxBuffer = buffer;
  rxIndex = 0;
}


buffer_t* host_interface_get_write_buffer(void) {
  if (txBufferAvailable) {
    txBufferAvailable = false;
    return &txBuffer;
  }
  return NULL;
}


void host_interface_send_write_buffer(buffer_t* buffer) {
  uart_write(buffer->data, buffer->size);
  buffer = NULL; // Avoid using the buffer again because it may be reassigned
  txBufferAvailable = true;
}


void host_interface_uninit(void) {
  uart_close();
}


// Lasting call (10ms)
void host_interface_get_frame(void) {
  uint16_t readCount;
  uint16_t remainingSize;

  if (uart_wait_ready(0, 10000)) {
    if (rxIndex == 0) {
      rxIndex += uart_read(rxBuffer->data, 1);
    }

    if (rxIndex > 0) {
      remainingSize = rxBuffer->data[0] + 1 - rxIndex;

      readCount = uart_read(&rxBuffer->data[rxIndex], remainingSize);
      rxIndex += readCount;
      if (rxBuffer->data[0] + 1 == rxIndex) {
        rx_frame_complete();
      }
    }
  } else {
    if (rxIndex > 0) {
      // Frame was started but we are not seeing any more data
      // Just discard this frame and start again with the next one
      dev_printf("No data after 10ms in the middle of a frame, discarding\n");
      rx_frame_complete();
      return;
    }
  }
}

