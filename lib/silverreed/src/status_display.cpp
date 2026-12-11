/**
 * @file status_display.cpp
 * @brief Meaning of the status LEDs, see status_display.h.
 */
#include "status_display.h"

bool led_blink_on(unsigned long now_ms) {
  /**
   * Phase of the blinking LEDs: on for the first half of each period.
   */
  return (now_ms % LED_BLINK_PERIOD_MS) < (LED_BLINK_PERIOD_MS / 2);
}

LedColor pc_led_color(const PcLedInputs& inputs, unsigned long now_ms) {
  /**
   * Color of D5 (PC), see the table in status_display.h.
   */
  switch (inputs.knitting) {
    case Knitting:
      if (inputs.line_wait_long && !led_blink_on(now_ms)) {
        return LED_OFF;
      }
      return LED_GREEN;
    case WaitingStart:
      return LED_ORANGE;
    case Idle:
    default:
      break;
  }
  if (inputs.ayab_connected) {
    return LED_BLUE;
  }
  switch (inputs.network) {
    case NetworkState::Connecting:
      return led_blink_on(now_ms) ? LED_BLUE : LED_OFF;
    case NetworkState::AccessPoint:
      return LED_VIOLET;
    case NetworkState::Connected:
    default:
      return LED_DIM_WHITE;
  }
}

LedColor solenoid_led_color(const SolenoidLedInputs& inputs) {
  /**
   * Color of D6 (SOL), see the table in status_display.h.
   */
  if (!inputs.powered) {
    return LED_OFF;
  }
  if (inputs.voltage_low) {
    return LED_RED;
  }
  if (inputs.dob_flash) {
    return LED_BLUE;
  }
  return LED_GREEN;
}

#if defined(ARDUINO_ARCH_ESP32)

#include <Arduino.h>

#include "communication/ayab.h"
#include "communication/wifi_link.h"
#include "communication/wifi_manager.h"
#include "config.h"
#include "status_leds.h"

namespace {

// The LEDs are updated at most this often: enough for the blinking and the
// DOB flashes, and loop() stays free for AYAB.
constexpr unsigned long UPDATE_PERIOD_MS = 20;

NetworkState network_state() {
  switch (WifiManager.get_state()) {
    case WifiState::Connecting:
      return NetworkState::Connecting;
    case WifiState::AccessPoint:
      return NetworkState::AccessPoint;
    case WifiState::Connected:
    default:
      return NetworkState::Connected;
  }
}

}  // namespace

StatusDisplay_& StatusDisplay = StatusDisplay_::getInstance();

StatusDisplay_& StatusDisplay_::getInstance() {
  static StatusDisplay_ instance;
  return instance;
}

void StatusDisplay_::init() {
  /**
   * Start the LEDs. Call after the other singletons are initialized.
   */
  StatusLeds.init();
  m_vsol_ok_ms = millis();
  this->update();
}

bool StatusDisplay_::solenoid_voltage_low(bool powered, unsigned long now_ms) {
  /**
   * Whether Vsol has stayed below VSOL_LOW_MV for VSOL_LOW_DELAY_MS while the
   * supply is on. The ADC is only read while the supply is on.
   */
  if (!powered) {
    m_vsol_ok_ms = now_ms;
    return false;
  }
  const uint32_t vsol_mv =
      analogReadMilliVolts(PinsCorrespondance::VSOL_DIV) * VSOL_DIVIDER;
  if (vsol_mv >= VSOL_LOW_MV) {
    m_vsol_ok_ms = now_ms;
    return false;
  }
  return now_ms - m_vsol_ok_ms >= VSOL_LOW_DELAY_MS;
}

void StatusDisplay_::update() {
  /**
   * Collect the states and update both LEDs. Called from loop().
   */
  const unsigned long now_ms = millis();

  // DOB pulses are caught at every call, so none is missed between updates.
  if (KnittingProcess.take_dob_raised()) {
    m_dob_flash = true;
    m_dob_flash_start_ms = now_ms;
  } else if (m_dob_flash && now_ms - m_dob_flash_start_ms >= LED_DOB_FLASH_MS) {
    m_dob_flash = false;
  }

  if (now_ms - m_last_update_ms < UPDATE_PERIOD_MS) {
    return;
  }
  m_last_update_ms = now_ms;

  PcLedInputs pc;
  pc.knitting = KnittingProcess.get_knitting_state();
  pc.line_wait_long =
      KnittingProcess.is_line_requested() &&
      now_ms - KnittingProcess.get_line_request_time() >= LED_LINE_WAIT_MS;
  pc.ayab_connected = WifiLink.has_client() ||
                      Ayab.has_recent_packet(LED_AYAB_PACKET_TIMEOUT_MS);
  pc.network = network_state();
  StatusLeds.set(StatusLed::Pc, pc_led_color(pc, now_ms));

  SolenoidLedInputs solenoids;
  solenoids.powered = KnittingProcess.is_solenoid_powered();
  solenoids.voltage_low = this->solenoid_voltage_low(solenoids.powered, now_ms);
  solenoids.dob_flash = m_dob_flash;
  StatusLeds.set(StatusLed::Solenoids, solenoid_led_color(solenoids));
}

#endif  // ARDUINO_ARCH_ESP32
