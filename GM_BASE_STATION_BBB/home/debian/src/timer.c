/*******************************************************************************
 Author      :     Folladore Laurent
 Date        :     11.08.2014
 Modified by :     Banderet Thibaud
 Date        :     2024
 Filename    :     timer.c

 HW          :     BeagleBoneBlack rev. B/C
 Debian 11   :     https://www.beagleboard.org/distros/am335x-11-7-2023-09-02-4gb-microsd-iot
 Kernel      :     5.10.168-ti-r77

 C compiler  :     arm-linux-gnueabihf gcc 10.2.1

 Object      :     Timer functions

 Project     :     GEOMON

 Copyright   :     MIS-DC
 *******************************************************************************/

#include "timer.h"

#include "util.h"

#include <signal.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>


#define CLOCKID CLOCK_REALTIME
#define SIG SIGRTMIN


typedef struct {
  timer_callback_t callback;
  timer_t timerId;
  struct timeval startTime;
  struct timeval stopTime;
} timer_data_t;


static timer_data_t timerData[TIMER_MAX + 1];


static void handler(int sig, siginfo_t* si, void* uc) {
  timer_id_t id;
  id = (timer_id_t)si->si_value.sival_ptr;

  if (id <= TIMER_MAX) {
    gettimeofday(&timerData[id].stopTime, NULL);

    if (timerData[id].callback) {
      timerData[id].callback(id);
    }
  } else {
    err_exit("timer.c handler : id > TIMER_MAX\n");
  }
}


void timer_init(timer_id_t timerId, timer_callback_t callbackNew) {
  struct sigaction sa;
  struct sigevent sev;

  if (timerId > TIMER_MAX) {
    err_exit("timer_init bad timerId");
  }

  timerData[timerId].callback = callbackNew;

  sa.sa_flags = SA_SIGINFO;

  sa.sa_sigaction = handler;
  sigemptyset(&sa.sa_mask);
  if (sigaction(SIG, &sa, NULL) == -1) {
    err_exit("sigaction");
  }

  // Create the timer
  sev.sigev_notify = SIGEV_SIGNAL;
  sev.sigev_signo = SIG;
  sev.sigev_value.sival_ptr = (void*)timerId;
  if (timer_create(CLOCKID, &sev, &timerData[timerId].timerId) == -1) {
    err_exit("timer_create");
  }

  dev_printf("Initialized timer %d is 0x%lx\n", timerId, (long)timerData[timerId].timerId);
}


void timer_start(timer_id_t timerId, uint32_t durationUs) {
  struct itimerspec its;

  if (timerId > TIMER_MAX) {
    err_exit("timer_start bad timerId");
  }

  dev_printf("Starting timer %d, %dus\n", timerId, durationUs);

  its.it_value.tv_sec = durationUs / 1000000;
  its.it_value.tv_nsec = (durationUs % 1000000)*1000;
  its.it_interval.tv_sec = 0;  // No interval reload after fire
  its.it_interval.tv_nsec = 0; // No interval reload after fire

  if (timer_settime(timerData[timerId].timerId, 0, &its, NULL) == -1) {
    err_exit("timer_settime");
  }

  gettimeofday(&timerData[timerId].startTime, NULL);
}