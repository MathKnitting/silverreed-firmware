/**
 * @file Arduino.h
 * @brief Fake Arduino layer for the native tests (env:native).
 *
 * Just what lib/silverreed/ (without the ESP32-only files) and PacketSerial
 * use, header-only:
 * - the pins are an array: digitalWrite() sets a level, digitalRead() reads
 *   it back, whatever the pin mode. The tests drive the carriage inputs (CCP,
 *   KSL, HOK) with digitalWrite() and read the outputs (DOB, solenoids) with
 *   digitalRead();
 * - the time only moves with delay() and delayMicroseconds(), so the tests do
 *   not wait;
 * - there are no interrupts: the tests call on_ccp_rising() themselves, as the
 *   CCP interrupt does on the board, and InterruptLock does nothing;
 * - Serial accepts and drops everything it is sent, and never has a byte to
 *   read;
 * - String is a std::string with the methods the library uses.
 */
#ifndef FAKE_ARDUINO_H_
#define FAKE_ARDUINO_H_

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

// Tells the library it is built for the native tests (interrupt_lock.h).
#define FAKE_ARDUINO 1

using byte = uint8_t;
using boolean = bool;

constexpr uint8_t LOW = 0x0;
constexpr uint8_t HIGH = 0x1;

constexpr uint8_t INPUT = 0x0;
constexpr uint8_t OUTPUT = 0x1;
constexpr uint8_t INPUT_PULLUP = 0x2;

constexpr int CHANGE = 1;
constexpr int FALLING = 2;
constexpr int RISING = 3;

#define bitRead(value, bit) (((value) >> (bit)) & 0x01)
#define lowByte(w) ((uint8_t)((w) & 0xff))
#define highByte(w) ((uint8_t)((w) >> 8))
// Text in flash on the board: plain text here.
#define F(text) (text)

namespace fake_arduino {

constexpr uint8_t PIN_COUNT = 64U;

inline uint8_t pin_levels[PIN_COUNT] = {};
inline uint64_t now_us = 0U;

}  // namespace fake_arduino

inline void pinMode(uint8_t /*pin*/, uint8_t /*mode*/) {}

inline void digitalWrite(uint8_t pin, uint8_t level) {
  if (pin < fake_arduino::PIN_COUNT) {
    fake_arduino::pin_levels[pin] = level == LOW ? LOW : HIGH;
  }
}

inline int digitalRead(uint8_t pin) {
  return pin < fake_arduino::PIN_COUNT ? fake_arduino::pin_levels[pin] : LOW;
}

// Same types as the Arduino ESP32 core (32 bits), so that the time
// differences wrap as on the board.
inline unsigned long millis() {
  return static_cast<uint32_t>(fake_arduino::now_us / 1000U);
}
inline unsigned long micros() {
  return static_cast<uint32_t>(fake_arduino::now_us);
}
inline void delay(unsigned long ms) {
  fake_arduino::now_us += static_cast<uint64_t>(ms) * 1000U;
}
inline void delayMicroseconds(unsigned int us) { fake_arduino::now_us += us; }

inline int digitalPinToInterrupt(uint8_t pin) { return pin; }
inline void attachInterrupt(int /*interrupt*/, void (* /*isr*/)(),
                            int /*mode*/) {}
inline void detachInterrupt(int /*interrupt*/) {}
inline void noInterrupts() {}
inline void interrupts() {}

class String {
 public:
  String() = default;
  // Implicit, as in Arduino: String text = "...";
  String(const char* text) : m_text(text != nullptr ? text : "") {}
  String(const char* text, size_t len) : m_text(text, len) {}

  size_t length() const { return m_text.length(); }
  bool isEmpty() const { return m_text.empty(); }
  const char* c_str() const { return m_text.c_str(); }
  void reserve(size_t size) { m_text.reserve(size); }
  const char* begin() const { return m_text.data(); }
  const char* end() const { return m_text.data() + m_text.length(); }
  char operator[](size_t index) const { return m_text[index]; }

  String& operator+=(const String& text) {
    m_text += text.m_text;
    return *this;
  }
  String& operator+=(const char* text) {
    m_text += text;
    return *this;
  }
  String& operator+=(char c) {
    m_text += c;
    return *this;
  }
  bool operator==(const String& other) const { return m_text == other.m_text; }
  bool operator==(const char* other) const { return m_text == other; }

 private:
  std::string m_text;
};

class Print {
 public:
  virtual ~Print() = default;
  virtual size_t write(uint8_t byte) = 0;
  virtual size_t write(const uint8_t* buffer, size_t size) {
    size_t n = 0;
    while (n < size && write(buffer[n]) == 1U) {
      n++;
    }
    return n;
  }
  size_t write(const char* text) {
    return write(reinterpret_cast<const uint8_t*>(text), strlen(text));
  }
  virtual void flush() {}
};

class Stream : public Print {
 public:
  virtual int available() = 0;
  virtual int read() = 0;
  virtual int peek() = 0;
  void setTimeout(unsigned long timeout_ms) { m_timeout_ms = timeout_ms; }

 protected:
  unsigned long m_timeout_ms = 1000U;
};

class FakeSerial : public Stream {
 public:
  void begin(unsigned long /*baudrate*/) {}
  explicit operator bool() const { return true; }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  using Print::write;
  size_t write(uint8_t /*byte*/) override { return 1; }
};

inline FakeSerial Serial;

#endif  // FAKE_ARDUINO_H_
