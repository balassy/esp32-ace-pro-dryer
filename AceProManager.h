#pragma once

#include <Arduino.h>

#include "AceProClient.h"
#include "AceProJobManager.h"

class AceProManager {
 public:
  explicit AceProManager(Print& logger);

  using DryerStatus = AceProClient::DryerStatus;
  using DryerInfo = AceProClient::DryerInfo;

  bool setup();
  
  bool requestDryerInfo();
  bool takeDryerInfo(DryerInfo& dryerInfo);
  
  bool requestDryerStatus();
  bool takeDryerStatus(DryerStatus& dryerStatus);
  
  bool requestStart(unsigned int temperature, unsigned int durationInHours);
  bool takeStart(bool& started);
  
  bool requestStop();
  bool takeStop(bool& stopped);
  
  bool isConnected() const;
  bool isCommandRunning() const;
  const char* commandPhase() const;
  unsigned long commandElapsedMs() const;

 private:
  Print& _logger;
  AceProClient _client;
  AceProJobManager _jobManager;

  static void _onExecuteJob(AceProJobManager::Job job, void* manager);
  static const char* _onGetCurrentPhase(void* manager);
  static void _onIdle(void* manager);
  void _releaseIdleLink();

  void _executeJob(AceProJobManager::Job job);
  DryerInfo _runDryerInfo();
  DryerStatus _runDryerStatus();
  bool _runStart();
  bool _runStop();


  DryerInfo _dryerInfo{};
  DryerStatus _dryerStatus{};
  bool _stopResult = false;
  bool _startResult = false;

  unsigned int _dryingTemperature = 0;
  unsigned int _dryingDurationInHours = 0;
};
