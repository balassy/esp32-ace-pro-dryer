#include "ProgramSelector.h"
#include "LogRouter.h"

constexpr ProgramSelector::Profile ProgramSelector::PROFILES[];

ProgramSelector::ProgramSelector(DisplayManager& display, 
                                 KnobManager& knob, 
                                 OnSelectedCallback onSelectedCallback)
    : _display(display),
      _knob(knob),
      _onSelectedCallback(onSelectedCallback) {
  _loadProfileNames();
}

void ProgramSelector::loop() {
  if (_isTurnPending.exchange(false)) {
    const long selectedItemIndex = _pendingTurnValue.load();
    if (selectedItemIndex < 0 || selectedItemIndex >= NUMBER_OF_ITEMS) {
      logRouter.print(F("ProgramSelector::loop: ERROR: Turned index is out of range: "));
      logRouter.println(selectedItemIndex);
    } else {
      const Profile& selectedProfile = PROFILES[selectedItemIndex];
      logRouter.print(F("ProgramSelector::loop: Turn detected: index="));
      logRouter.println(selectedItemIndex);
      _display.drawProfileMenu(_profileNames, NUMBER_OF_ITEMS, selectedItemIndex, selectedProfile.temperature,
                               selectedProfile.durationInHours);
    }
  }

  if (!_isClickPending.exchange(false)) {
    return;
  }

  if (_onSelectedCallback) {
    const long selectedItemIndex = _pendingTurnValue.load();
    if (selectedItemIndex < 0 || selectedItemIndex >= NUMBER_OF_ITEMS) {
      logRouter.print(F("ProgramSelector::loop: ERROR: Selected index is out of range: "));
      logRouter.println(selectedItemIndex);
      return;
    }
    const Profile& selectedProfile = PROFILES[selectedItemIndex];

    logRouter.print(F("ProgramSelector::loop: Clicked index "));
    logRouter.print(selectedItemIndex);
    logRouter.print(F(", name "));
    logRouter.println(selectedProfile.name);

    _onSelectedCallback(selectedProfile.temperature, selectedProfile.durationInHours);
  }
}

void ProgramSelector::onKnobTurned(long value) {
  logRouter.print(F("ProgramSelector::onKnobTurned: value="));
  logRouter.print(value);
  logRouter.println();
  if (!_isActive.load()) {
    return;
  }

  _pendingTurnValue.store(value);
  _isTurnPending.store(true);
}

void ProgramSelector::onKnobClicked() {
  logRouter.println(F("ProgramSelector::onKnobClicked"));
  if (!_isActive.load()) {
    return;
  }

  _isClickPending.store(true);
}

void ProgramSelector::activate() {
  logRouter.println(F("ProgramSelector::activate: Activating the program selector..."));
  _isActive.store(true);
  _isTurnPending.store(false);
  _isClickPending.store(false);

  _knob.configure(0, NUMBER_OF_ITEMS - 1, 1, 0);

  Profile firstProfile = PROFILES[0];
  _display.drawProfileMenu(_profileNames, NUMBER_OF_ITEMS, 0, firstProfile.temperature, firstProfile.durationInHours);
  
  logRouter.println(F("ProgramSelector::activate: Activating the program selector DONE."));
}

void ProgramSelector::deactivate() {
  _isActive.store(false);
}

void ProgramSelector::_loadProfileNames() {
  for (int index = 0; index < NUMBER_OF_ITEMS; ++index) {
    _profileNames[index] = PROFILES[index].name;
  }
}
