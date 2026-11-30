#pragma once

#include <functional>

#include "DisplayManager.h"
#include "KnobManager.h"

class ProgramSelector {
  public:
    struct Profile {
      const char* name;
      int temperature;
      int durationInHours;
    };
    
    static constexpr Profile PROFILES[] = {
      {"PLA", 45, 4},
      {"PLA+", 45, 4},
      {"PETG", 50, 4},
      {"TPU", 55, 4},
      {"ABS/ASA", 55, 8},
      {"PA/PC", 55, 12}
    };
    static constexpr int NUMBER_OF_ITEMS = sizeof(PROFILES) / sizeof(PROFILES[0]);

    using OnSelectedCallback = std::function<void(int temperature, int durationInHours)>;

    ProgramSelector(DisplayManager& display, KnobManager& knob, OnSelectedCallback onSelectedCallback);

    // Calls a member function of the page that owns this selector.
    template <class Owner>
    ProgramSelector(DisplayManager& display, KnobManager& knob, Owner* owner,
                    void (Owner::*onSelected)(int temperature, int durationInHours))
        : _display(display),
          _knob(knob),
          _onSelectedCallback(owner == nullptr || onSelected == nullptr
                                  ? OnSelectedCallback{}
                                  : [owner, onSelected](int temperature, int durationInHours) { (owner->*onSelected)(temperature, durationInHours); }) {
      _loadProfileNames();
    }

    void loop();
    void onKnobTurned(long value);
    void onKnobClicked();

    void activate();
    void deactivate();

  private:
    DisplayManager& _display;
    KnobManager& _knob;
    OnSelectedCallback _onSelectedCallback = nullptr;

    std::atomic<bool> _isActive{false};
    std::atomic<long> _pendingTurnValue{0};
    std::atomic<bool> _isTurnPending{false};
    std::atomic<bool> _isClickPending{false};    

    const char* _profileNames[NUMBER_OF_ITEMS] = {};

    void _loadProfileNames();
};