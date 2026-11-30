#include "LogRouter.h"
#include "AceProManager.h"
#include "ProgramSelector.h"
#include "SettingsPage.h"

SettingsPage::SettingsPage(DisplayManager& display, KnobManager& knob, AceProManager& aceProManager, 
                           Menu::ClickCallback onStartButtonClickedCallback,
                           Menu::ClickCallback onBackButtonClickedCallback)
    : Page(display),
      _menu(display, knob, "Start", this, &SettingsPage::_onStartButtonClicked, "Back",
            &SettingsPage::_onBackButtonClicked),
      _aceProManager(aceProManager),
      _onStartButtonClickedCallback(onStartButtonClickedCallback),
      _onBackButtonClickedCallback(onBackButtonClickedCallback),
      _programSelector(display, knob, this, &SettingsPage::_onProgramSelected) {}

void SettingsPage::activate() {
  _display.clear();
  _display.printStatus("Select program:");
  _activeControl = SelectableControl::PROGRAM_SELECTOR;
  _programSelector.activate();
}

void SettingsPage::deactivate() {
  _programSelector.deactivate();
  _menu.deactivate();
}

void SettingsPage::onKnobTurned(long value) {
  switch (_activeControl)
  {
    case SelectableControl::PROGRAM_SELECTOR:
      _programSelector.onKnobTurned(value);
      break;

    case SelectableControl::MENU:
      _menu.onKnobTurned(value);
      break;
    
    default:
      logRouter.println(F("SettingsPage::onKnobTurned: ERROR: Unknown active control!"));
      break;
  }
}

void SettingsPage::onKnobClicked() {
  switch (_activeControl)
  {
    case SelectableControl::PROGRAM_SELECTOR:
      _programSelector.onKnobClicked();
      break;

    case SelectableControl::MENU:
      _menu.onKnobClicked();
      break;
    
    default:
      logRouter.println(F("SettingsPage::onKnobClicked: ERROR: Unknown active control!"));
      break;
  }
}

void SettingsPage::loop() {
  switch (_startDryingState)
  {
    case StartDryingState::IDLE:
      break;
  
    case StartDryingState::SENT: {
      logRouter.println(F("SettingsPage::loop: Requesting start DONE."));
      logRouter.println(F("SettingsPage::loop: Taking start..."));
      bool dryingStarted = false;
      if (_aceProManager.takeStart(dryingStarted)) {
        if (dryingStarted) {
          logRouter.println(F("SettingsPage::loop: Taking start DONE."));
          _display.printStatus("Start requested");
        } else {
           logRouter.println(F("SettingsPage::loop: Taking start unconfirmed."));
        }
        _startDryingState = StartDryingState::IDLE;

        // Navigate back to the Main page after drying started.
        if (_onStartButtonClickedCallback) {
          _onStartButtonClickedCallback();
        }
      } else {
        logRouter.println(F("SettingsPage::loop: ERROR: Taking start failed!"));
      }
      break;
    }

    case StartDryingState::FAILED: {
      _display.printStatus("Busy");
      break;
    }

    default:
      logRouter.println(F("SettingsPage::loop: ERROR Unknown StartDryingState!"));
      break;
  }

  switch (_activeControl)
  {
    case SelectableControl::PROGRAM_SELECTOR:
      _programSelector.loop();
      break;

    case SelectableControl::MENU:
      _menu.loop();
      break;
    
    default:
      logRouter.println(F("SettingsPage::loop: ERROR: Unknown active control!"));
      break;
  }
  
}

void SettingsPage::_onStartButtonClicked() {
  logRouter.println(F("SettingsPage::_onStartButtonClicked: Start button clicked."));

  _display.printStatus("Starting...");

  while (_aceProManager.isCommandRunning())
  {
    logRouter.println(F("SettingsPage::_onStartButtonClicked: WARNING: Waiting for the previous command to complete!"));
    AceProManager::DryerStatus dryerStatus;
    bool result = _aceProManager.takeDryerStatus(dryerStatus);
    delay(10);
  }

  if (!_aceProManager.requestStart(_dryingTemperature, _dryingDurationInHours)) {
    logRouter.println(F("SettingsPage::_onStartButtonClicked: ERROR: Requesting dryer start failed!"));
    _display.printStatus("Busy");
    return;
  }

  _startDryingState = StartDryingState::SENT;

  // IMPORTANT! Navigate back to the Main page only after the start command is completed (see the loop() function)!

  logRouter.println(F("SettingsPage::_onStartButtonClicked: Start button clicked DONE."));
}

void SettingsPage::_onBackButtonClicked() {
  logRouter.println(F("SettingsPage::_onBackButtonClicked: Back button clicked."));
  if (_onBackButtonClickedCallback) {
    _onBackButtonClickedCallback();
  }
}

void SettingsPage::_onProgramSelected(int temperature, int durationInHours) {
  logRouter.print(F("SettingsPage::_onProgramSelected: temperature "));
  logRouter.print(temperature);
  logRouter.print(F(" C, duration "));
  logRouter.print(durationInHours);
  logRouter.println(F(" h."));

  _dryingTemperature = temperature;
  _dryingDurationInHours = durationInHours;
  
  _activeControl = SelectableControl::MENU;
  _programSelector.deactivate();
  _menu.activate();
}