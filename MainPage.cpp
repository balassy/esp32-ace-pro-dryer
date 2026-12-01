#include "LogRouter.h"
#include "AceProManager.h"
#include "LedManager.h"
#include "MainPage.h"

MainPage::MainPage(DisplayManager& display, 
                   KnobManager& knob,
                   AceProManager& aceProManager,
                   LedManager& ledManager,
                   Menu::ClickCallback onSettingsButtonClickedCallback, 
                   Menu::ClickCallback onAboutButtonClickedCallback)
    : Page(display),
      _menu(display, knob, "About", this, &MainPage::_onAboutButtonClicked),
      _aceProManager(aceProManager),
      _ledManager(ledManager),
      _onSettingsButtonClickedCallback(onSettingsButtonClickedCallback),
      _onAboutButtonClickedCallback(onAboutButtonClickedCallback) {}

void MainPage::activate() {
  logRouter.println(F("MainPage::activate: Activating Main page..."));
  _display.clear();
  _display.printStatus("Main");
  _showConnectingMessage = true;
  _updateMenuButtons(false, false);
  _requestDryerStatusImmediately = true;
  _menu.activate();
  logRouter.println(F("MainPage::activate: Activating Main page DONE."));
}

void MainPage::deactivate() {
  _menu.deactivate();
}

void MainPage::onKnobTurned(long value) {
  _menu.onKnobTurned(value);
}

void MainPage::onKnobClicked() {
  _menu.onKnobClicked();
}

void MainPage::loop() {
  switch (_stopDryingState)
  {
    case StopDryingState::IDLE:
      break;

    case StopDryingState::SENT: {
      bool dryingStopped = false;
      if (_aceProManager.takeStop(dryingStopped)) {
        _stopDryingState = StopDryingState::IDLE;
        if (dryingStopped) {
          logRouter.println(F("MainPage::loop: Taking stop DONE."));
          _display.printStatus("Stopping...");
        } else {
          logRouter.println(F("MainPage::loop: Taking stop unconfirmed."));
        }
      }      
      break;
    }
    case StopDryingState::FAILED: {
      _display.printStatus("Busy");
      _stopDryingState = StopDryingState::IDLE;
      break;
    }

    default:
      logRouter.println(F("MainPage::loop: ERROR: Unknown StopDryingState!"));
      break;
  }

  switch (_getDryerStatusState)
  {
    case GetDryerStatusState::IDLE:
      break;
  
    case GetDryerStatusState::SENT: {
      AceProManager::DryerStatus dryerStatus;
      if (_aceProManager.takeDryerStatus(dryerStatus)) {
        _getDryerStatusState = GetDryerStatusState::IDLE;
        if (dryerStatus.valid && dryerStatus.responseComplete) {
          logRouter.println(F("MainPage::loop: Taking dryer status DONE. Result is complete and valid."));
        } else {
          logRouter.println(F("MainPage::loop: Taking dryer status unconfirmed."));
        }
        _showDryerStatus(dryerStatus);
      }
      break;
    }

    case GetDryerStatusState::FAILED: {
      _display.printStatus("Busy");
      _getDryerStatusState = GetDryerStatusState::IDLE;
      break;
    }

    default:
      break;
  }

  if (!_aceProManager.isCommandRunning() && (millis() - _lastDryerStatusRequestMsec >= 10000 || _requestDryerStatusImmediately)) {
    _requestDryerStatusImmediately = false;
    if (_aceProManager.requestDryerStatus()) {
      _lastDryerStatusRequestMsec = millis();
      _getDryerStatusState = GetDryerStatusState::SENT;
    } else {
      _getDryerStatusState = GetDryerStatusState::FAILED;
    }
  }

  if (_showConnectingMessage) {
    _display.drawConnectingMessage();
  }

  _menu.loop();
}

void MainPage::_onSettingsButtonClicked() {
  logRouter.println(F("MainPage::_onSettingsButtonClicked: Settings button clicked."));

  _ensureLastGetDryerStatusTaken();
  if (_onSettingsButtonClickedCallback) {
    _onSettingsButtonClickedCallback();
  }
}

void MainPage::_onStopButtonClicked() {
  logRouter.println(F("MainPage::_onStopButtonClicked: Stop button clicked..."));

  _display.printStatus("Stopping...");

  _ensureLastGetDryerStatusTaken();

  // TODO: Hide the Stop button immediately after it is clicked to prevent multiple clicks while the command is being processed.
  if (!_aceProManager.requestStop()) {
    _stopDryingState = StopDryingState::FAILED;
  } else {
    _stopDryingState = StopDryingState::SENT;
  }

  logRouter.println(F("MainPage::_onStopButtonClicked: Stop button clicked DONE."));
}

void MainPage::_onAboutButtonClicked() {
  logRouter.println(F("MainPage::_onAboutButtonClicked: About button clicked."));
  _ensureLastGetDryerStatusTaken();
  if (_onAboutButtonClickedCallback) {
    _onAboutButtonClickedCallback();
  }
}

void MainPage::_showDryerStatus(const AceProManager::DryerStatus& dryerStatus) {
  logRouter.println(F("MainPage::_showDryerStatus: Show dryer status..."));

  if (!dryerStatus.valid || !dryerStatus.responseComplete) {
    logRouter.println(F("MainPage::_showDryerStatus: ERROR: Dryer status invalid or incomplete!"));
    _display.printStatus("Status unavailable");
    _showConnectingMessage = true;
    _updateMenuButtons(false, false);
  } else {
    _showConnectingMessage = false;
    if (dryerStatus.isDrying) {
      _display.printStatus("Drying");
      _updateMenuButtons(true, true);
      _ledManager.turnOnRed();
      _display.printDryerStatus(dryerStatus);
    } else {
      _display.printStatus("Not drying");
      _updateMenuButtons(true, false);
      _ledManager.turnOnGreen();
      _display.printDryerStatus(dryerStatus);
    }
  }

  logRouter.println(F("MainPage::_showDryerStatus: Show dryer status DONE."));
}

void MainPage::_ensureLastGetDryerStatusTaken() {
  logRouter.println(F("MainPage::_ensureLastGetDryerStatusTaken: Taking last dryer status..."));
  AceProManager::DryerStatus dryerStatus;
  bool result = _aceProManager.takeDryerStatus(dryerStatus);
  _getDryerStatusState = GetDryerStatusState::IDLE;
  logRouter.println(F("MainPage::_ensureLastGetDryerStatusTaken: Taking last dryer status DONE."));
}

void MainPage::_updateMenuButtons(bool isConnected, bool isDrying) {
  // TODO: When the dryer is connected and the user selected the About button (secondar) when the status updates the selection is reset to the primary button.
  if (isConnected) {
    if (isDrying) {
      _menu.setPrimaryButton("Stop", [this]() { _onStopButtonClicked(); });
    } else {
      _menu.setPrimaryButton("Start", [this]() { _onSettingsButtonClicked(); });
    }    
    _menu.setSecondaryButton("About", [this]() { _onAboutButtonClicked(); });
  } else {
    _menu.setPrimaryButton("About", [this]() { _onAboutButtonClicked(); });
    _menu.setSecondaryButton(nullptr, nullptr);
  }
}
