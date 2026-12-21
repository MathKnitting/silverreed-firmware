/**
 * @file status_display.h
 * @brief Meaning of the status LEDs D5 (PC) and D6 (SOL).
 *
 * D5, PC: connection and knitting, the first matching line wins.
 *
 * | Color            | Meaning                                         |
 * |------------------|-------------------------------------------------|
 * | Red, blinking    | knitting stopped: a line came too late, until   |
 * |                  | the next reqInit                                |
 * | Green, blinking  | knitting, a line was asked and has not come yet |
 * | Green            | knitting                                        |
 * | Orange           | reqInit received, waiting for the carriage      |
 * | Blue             | AYAB connected (WiFi client or USB packets)     |
 * | Blue, blinking   | joining the WiFi network                        |
 * | Violet           | access point open, WiFi to configure            |
 * | Dim white        | ready: WiFi joined, no AYAB                     |
 *
 * D6, SOL: solenoid supply, the first matching line wins.
 *
 * | Color  | Meaning                                                  |
 * |--------|----------------------------------------------------------|
 * | Off    | supply off (SOLENOID_POWER low)                          |
 * | Red    | supply on, but Vsol missing or too low (no PD charger)   |
 * | Blue   | DOB high: a needle is being selected (stretched flash)   |
 * | Green  | supply on, Vsol correct                                  |
 *
 * The functions below only choose the colors, so the native tests cover them.
 * StatusDisplay (ESP32 only) collects the states and drives the LEDs.
 */
#ifndef STATUS_DISPLAY_H_
#define STATUS_DISPLAY_H_

#include <stddef.h>
#include <stdint.h>

#include "knitting.h"

struct LedColor {
  uint8_t red;
  uint8_t green;
  uint8_t blue;

  bool operator==(const LedColor& other) const {
    return red == other.red && green == other.green && blue == other.blue;
  }
  bool operator!=(const LedColor& other) const { return !(*this == other); }
};

// The LEDs shine through the board edge, right in front of the user: full
// brightness (255) is far too bright, and draws up to 36 mA per LED.
constexpr uint8_t LED_LEVEL = 32;

constexpr LedColor LED_OFF = {0, 0, 0};
constexpr LedColor LED_RED = {LED_LEVEL, 0, 0};
constexpr LedColor LED_GREEN = {0, LED_LEVEL, 0};
constexpr LedColor LED_BLUE = {0, 0, LED_LEVEL};
constexpr LedColor LED_ORANGE = {LED_LEVEL, LED_LEVEL / 2, 0};
constexpr LedColor LED_VIOLET = {LED_LEVEL / 2, 0, LED_LEVEL};
constexpr LedColor LED_DIM_WHITE = {LED_LEVEL / 4, LED_LEVEL / 4,
                                    LED_LEVEL / 4};

// Blinking: on for half of LED_BLINK_PERIOD_MS, then off.
constexpr unsigned long LED_BLINK_PERIOD_MS = 500;
// A line request is shown once it waits longer than this: AYAB normally
// answers in a few milliseconds, and the LED should not flicker at each row.
constexpr unsigned long LED_LINE_WAIT_MS = 300;
// AYAB counts as connected over USB for this long after its last packet.
constexpr unsigned long LED_AYAB_PACKET_TIMEOUT_MS = 10000;
// DOB pulses last one needle: each one is stretched to stay visible.
constexpr unsigned long LED_DOB_FLASH_MS = 50;

// Vsol is below VSOL_LOW_MV only when the supply is missing: the current
// limiter keeps it above the 6.27 V hold voltage.
constexpr uint32_t VSOL_LOW_MV = 5000;
constexpr uint32_t VSOL_DIVIDER = 11;  // R7 (100k) / R8 (10k)
// After the supply is switched on, Vsol is checked once it stayed low for
// this long: covers the buck soft-start and the ADC noise.
constexpr unsigned long VSOL_LOW_DELAY_MS = 300;

// WiFi state, as WifiState (wifi_manager.h, ESP32 only).
enum class NetworkState : uint8_t { Connecting, Connected, AccessPoint };

struct PcLedInputs {
  bool line_missing_error;  // KnittingProcess_::has_line_missing_error()
  KnittingState knitting;
  bool line_wait_long;  // a line was asked LED_LINE_WAIT_MS ago or more
  bool ayab_connected;
  NetworkState network;
};

struct SolenoidLedInputs {
  bool powered;
  bool voltage_low;
  bool dob_flash;
};

/**
 * Phase of the blinking LEDs: on for the first half of each period.
 */
bool led_blink_on(unsigned long now_ms);

/**
 * Color of D5 (PC), see the table above.
 */
LedColor pc_led_color(const PcLedInputs& inputs, unsigned long now_ms);

/**
 * Color of D6 (SOL), see the table above.
 */
LedColor solenoid_led_color(const SolenoidLedInputs& inputs);

#if defined(ARDUINO_ARCH_ESP32)

class StatusDisplay_ {
 public:
  static StatusDisplay_& get_instance();

  StatusDisplay_(const StatusDisplay_&) = delete;
  StatusDisplay_& operator=(const StatusDisplay_&) = delete;

  /**
   * Start the LEDs. Call after the other singletons are initialized.
   */
  void init();

  /**
   * Collect the states and update both LEDs. Called from loop().
   */
  void update();

 private:
  StatusDisplay_() = default;

  /**
   * Whether Vsol has stayed below VSOL_LOW_MV for VSOL_LOW_DELAY_MS while the
   * supply is on. The ADC is only read while the supply is on.
   */
  bool solenoid_voltage_low(bool powered, unsigned long now_ms);

  unsigned long m_last_update_ms = 0;
  unsigned long m_dob_flash_start_ms = 0;
  bool m_dob_flash = false;
  // Last time Vsol was correct, or the supply was off.
  unsigned long m_vsol_ok_ms = 0;
};

extern StatusDisplay_& StatusDisplay;

#endif  // ARDUINO_ARCH_ESP32

#endif  // STATUS_DISPLAY_H_
