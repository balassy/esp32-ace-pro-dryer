#pragma once

#include "Menu.h"
#include "Page.h"
#include "ProgramSelector.h"

class SettingsPage : public Page {
 public:
  SettingsPage(DisplayManager& display, KnobManager& knob, 
               AceProManager& aceProManager, 
               Menu::ClickCallback onStartButtonClickedCallback,
               Menu::ClickCallback onBackButtonClickedCallback);

  void activate() override;
  void deactivate() override;
  void onKnobTurned(long value) override;
  void onKnobClicked() override;
  void loop() override;

 private:
  enum class StartDryingState : uint8_t { IDLE, SENT, FAILED }; 
  enum class SelectableControl : uint8_t { PROGRAM_SELECTOR, MENU };

  Menu _menu;
  AceProManager& _aceProManager;
  SelectableControl _activeControl = SelectableControl::PROGRAM_SELECTOR;

  StartDryingState _startDryingState = StartDryingState::IDLE;

  void _onStartButtonClicked();
  Menu::ClickCallback _onStartButtonClickedCallback = nullptr;

  void _onBackButtonClicked();
  Menu::ClickCallback _onBackButtonClickedCallback = nullptr;

  ProgramSelector _programSelector;
  void _onProgramSelected(int temperature, int durationInHours);

  unsigned int _dryingTemperature = 0;
  unsigned int _dryingDurationInHours = 0;
};
