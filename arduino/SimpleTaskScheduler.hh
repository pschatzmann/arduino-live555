#pragma once
#include "Arduino.h"
#include "BasicUsageEnvironment.hh"
#include "GroupsockHelper.hh"

/**
 * @brief SimpleTaskScheduler for Arduino which supports SingleStep calls from the loop
 * @author Phil Schatzmann
 * 
*/
class SimpleTaskScheduler : public BasicTaskScheduler {
  public:
  static SimpleTaskScheduler* createNew(unsigned maxSchedulerGranularity = 10000/*microseconds*/){
    return new SimpleTaskScheduler(maxSchedulerGranularity);
  }
  /// Each select() call costs about 0.5ms on the ESP32 (even with a 0 timeout). For high bitrate
  /// streams (e.g. 24bit/48kHz PCM: > 200 packets per second) that was the biggest part of the
  /// time that we had available for each packet. Therefore we first process all the delayed tasks
  /// that are already due and we poll the sockets only if the last poll was more than
  /// MIN_POLL_INTERVAL_US ago (or if there was nothing to do).
  void SingleStep(unsigned int maxDelayTime = 0) override {
    unsigned dueTasks = 0;
    while (dueTasks < MAX_DUE_TASKS && fDelayQueue.timeToNextAlarm() <= DELAY_ZERO) {
      fDelayQueue.handleAlarm();
      ++dueTasks;
    }
    unsigned long now = micros();
    if (dueTasks > 0 && (now - lastPollUs) < MIN_POLL_INTERVAL_US) return;
    lastPollUs = now;
    BasicTaskScheduler::SingleStep(maxDelayTime);
  }

protected:
  static const unsigned MAX_DUE_TASKS = 8;
  static const unsigned long MIN_POLL_INTERVAL_US = 2000;
  unsigned long lastPollUs = 0;

  SimpleTaskScheduler(unsigned maxSchedulerGranularity) : BasicTaskScheduler(maxSchedulerGranularity){}
};

