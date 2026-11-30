#pragma once

#include <Arduino.h>

// Captures the ROM console into RTC memory so a panic backtrace survives the
// restart, then sends the reset reason to a remote-logger client on connect.
class RebootLog {
 public:
  void setup();
  void writeTo(Print& output) const;

 private:
  const char* _reasonName() const;
  bool _isCrash() const;
};

extern RebootLog rebootLog;
