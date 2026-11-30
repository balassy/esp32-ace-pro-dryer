#include "RebootLog.h"

#include <esp_attr.h>
#include <esp_rom_sys.h>
#include <esp_system.h>
#include <rom/ets_sys.h>

namespace {

constexpr size_t PANIC_LOG_SIZE = 2048;
constexpr uint32_t PANIC_LOG_MAGIC = 0xA5C0BEEF;

RTC_NOINIT_ATTR uint32_t panicLogMagic;
RTC_NOINIT_ATTR uint32_t panicLogHead;
RTC_NOINIT_ATTR char panicLog[PANIC_LOG_SIZE];

char savedConsole[PANIC_LOG_SIZE + 1];
size_t savedConsoleLength = 0;
esp_reset_reason_t savedReason = ESP_RST_UNKNOWN;

void panicPutc(char c) {
  ets_write_char_uart(c);
  panicLog[panicLogHead % PANIC_LOG_SIZE] = c;
  ++panicLogHead;
}

bool isPrintable(char c) {
  return c == '\n' || c == '\r' || c == '\t' || (c >= 32 && c <= 126);
}

void writeAll(Print& output, const uint8_t* data, size_t size) {
  size_t sent = 0;
  for (uint8_t attempt = 0; attempt < 8 && sent < size; ++attempt) {
    const size_t wrote = output.write(data + sent, size - sent);
    if (wrote == 0) {
      delay(1);
      continue;
    }
    sent += wrote;
  }
}

}  // namespace

void RebootLog::setup() {
  savedReason = esp_reset_reason();
  savedConsoleLength = 0;
  savedConsole[0] = '\0';

  if (panicLogMagic == PANIC_LOG_MAGIC && panicLogHead > 0 && _isCrash()) {
    const size_t count = panicLogHead < PANIC_LOG_SIZE ? panicLogHead : PANIC_LOG_SIZE;
    const size_t start = panicLogHead < PANIC_LOG_SIZE ? 0 : (panicLogHead % PANIC_LOG_SIZE);
    size_t printable = 0;
    for (size_t i = 0; i < count; ++i) {
      const char c = panicLog[(start + i) % PANIC_LOG_SIZE];
      savedConsole[i] = c;
      if (isPrintable(c)) {
        ++printable;
      }
    }
    if (printable * 4 >= count * 3) {
      savedConsoleLength = count;
      savedConsole[count] = '\0';
    }
  }

  panicLogMagic = PANIC_LOG_MAGIC;
  panicLogHead = 0;
  esp_rom_install_channel_putc(1, panicPutc);
}

void RebootLog::writeTo(Print& output) const {
  output.print(F("RebootLog::writeTo: Reboot reason: "));
  output.println(_reasonName());
  if (savedConsoleLength == 0) {
    return;
  }

  output.println(F("RebootLog::writeTo: Last console output before reboot:"));
  writeAll(output, reinterpret_cast<const uint8_t*>(savedConsole), savedConsoleLength);
  if (savedConsole[savedConsoleLength - 1] != '\n') {
    output.println();
  }
}

const char* RebootLog::_reasonName() const {
  switch (savedReason) {
    case ESP_RST_POWERON:
      return "Power-on";
    case ESP_RST_EXT:
      return "External pin";
    case ESP_RST_SW:
      return "Software restart";
    case ESP_RST_PANIC:
      return "Panic";
    case ESP_RST_INT_WDT:
      return "Interrupt watchdog";
    case ESP_RST_TASK_WDT:
      return "Task watchdog";
    case ESP_RST_WDT:
      return "Watchdog";
    case ESP_RST_DEEPSLEEP:
      return "Deep sleep";
    case ESP_RST_BROWNOUT:
      return "Brownout";
    case ESP_RST_SDIO:
      return "SDIO";
    case ESP_RST_USB:
      return "USB";
    case ESP_RST_JTAG:
      return "JTAG";
    case ESP_RST_EFUSE:
      return "eFuse";
    case ESP_RST_PWR_GLITCH:
      return "Power glitch";
    case ESP_RST_CPU_LOCKUP:
      return "CPU lockup";
    case ESP_RST_UNKNOWN:
    default:
      return "Unknown";
  }
}

bool RebootLog::_isCrash() const {
  return savedReason == ESP_RST_PANIC || savedReason == ESP_RST_INT_WDT ||
         savedReason == ESP_RST_TASK_WDT || savedReason == ESP_RST_WDT ||
         savedReason == ESP_RST_CPU_LOCKUP;
}

RebootLog rebootLog;
