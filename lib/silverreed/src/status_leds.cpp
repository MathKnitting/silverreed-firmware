/**
 * @file status_leds.cpp
 * @brief Status LEDs D5 and D6 of the ESP32 board, see status_leds.h.
 */
#include "status_leds.h"

#if defined(ARDUINO_ARCH_ESP32)

#include "config.h"
#include "debug.h"

namespace {

// RMT tick: 100 ns.
constexpr uint32_t RMT_FREQUENCY_HZ = 10000000U;

// SK6812 bit timings, in RMT ticks: a bit is a high pulse followed by a low
// one, 1.2 us in all.
constexpr uint16_t T0H_TICKS = 3;  // 0.3 us
constexpr uint16_t T0L_TICKS = 9;  // 0.9 us
constexpr uint16_t T1H_TICKS = 6;  // 0.6 us
constexpr uint16_t T1L_TICKS = 6;  // 0.6 us

// The LEDs latch the data once the line stays low for 80 us. Wait a bit
// longer before the next frame.
constexpr uint32_t RESET_US = 100U;

constexpr size_t BITS_PER_LED = 24;
constexpr size_t FRAME_SYMBOLS = STATUS_LED_COUNT * BITS_PER_LED;

void encode_byte(uint8_t value, rmt_data_t* symbols) {
  /**
   * Write the 8 RMT symbols of one byte, most significant bit first.
   */
  for (uint8_t bit = 0; bit < 8; bit++) {
    const bool one = (value & (0x80U >> bit)) != 0;
    symbols[bit].level0 = 1;
    symbols[bit].duration0 = one ? T1H_TICKS : T0H_TICKS;
    symbols[bit].level1 = 0;
    symbols[bit].duration1 = one ? T1L_TICKS : T0L_TICKS;
  }
}

}  // namespace

StatusLeds_& StatusLeds = StatusLeds_::getInstance();

StatusLeds_& StatusLeds_::getInstance() {
  static StatusLeds_ instance;
  return instance;
}

void StatusLeds_::init() {
  /**
   * Set up the RMT channel on LED_DATA and switch both LEDs off.
   */
  m_ready = rmtInit(PinsCorrespondance::LED_DATA, RMT_TX_MODE,
                    RMT_MEM_NUM_BLOCKS_1, RMT_FREQUENCY_HZ);
  if (!m_ready) {
    DEBUG_PRINTLN("Status LEDs: RMT init failed");
    return;
  }
  for (LedColor& color : m_colors) {
    color = LED_OFF;
  }
  m_last_frame_us = micros() - RESET_US;
  this->show();
}

void StatusLeds_::set(StatusLed led, LedColor color) {
  /**
   * Set the color of one LED. Nothing is sent if it does not change.
   */
  const auto index = static_cast<size_t>(led);
  if (index >= STATUS_LED_COUNT || m_colors[index] == color) {
    return;
  }
  m_colors[index] = color;
  this->show();
}

void StatusLeds_::set_all(LedColor color) {
  /**
   * Set the color of both LEDs. Nothing is sent if they do not change.
   */
  bool changed = false;
  for (LedColor& current : m_colors) {
    if (current != color) {
      current = color;
      changed = true;
    }
  }
  if (changed) {
    this->show();
  }
}

void StatusLeds_::show() {
  /**
   * Send the colors of the whole chain: D5 first, then D6. Each LED takes 24
   * bits, green, red then blue. Blocks for the frame (about 60 us), plus the
   * end of the reset time of the previous frame if needed.
   */
  if (!m_ready) {
    return;
  }
  rmt_data_t frame[FRAME_SYMBOLS];
  for (size_t i = 0; i < STATUS_LED_COUNT; i++) {
    rmt_data_t* led_symbols = &frame[i * BITS_PER_LED];
    encode_byte(m_colors[i].green, led_symbols);
    encode_byte(m_colors[i].red, led_symbols + 8);
    encode_byte(m_colors[i].blue, led_symbols + 16);
  }

  const uint32_t since_last = micros() - m_last_frame_us;
  if (since_last < RESET_US) {
    delayMicroseconds(RESET_US - since_last);
  }
  if (!rmtWrite(PinsCorrespondance::LED_DATA, frame, FRAME_SYMBOLS,
                RMT_WAIT_FOR_EVER)) {
    DEBUG_PRINTLN("Status LEDs: RMT write failed");
  }
  m_last_frame_us = micros();
}

#endif  // ARDUINO_ARCH_ESP32
