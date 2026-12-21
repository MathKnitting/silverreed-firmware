/**
 * @file interrupt_lock.h
 * @brief Critical section against the CCP interrupt.
 *
 * The CCP interrupt (KnittingProcess_::on_ccp_rising()) reads the knitting
 * state, the row and the pattern that loop() changes. An InterruptLock holds
 * the interrupts for its lifetime, so that the interrupt never sees a change
 * half done. It is also a compiler barrier: the compiler does not move memory
 * accesses across its start or its end.
 *
 * Locks can be nested. Keep the locked code short and without I/O: no serial
 * port, no digitalWrite(), no delay(), no DEBUG_PRINTLN().
 */
#ifndef INTERRUPT_LOCK_H_
#define INTERRUPT_LOCK_H_

#include <Arduino.h>

#if defined(ARDUINO_ARCH_ESP32)
// Shared by all the locks. Its constant initializer needs no guard.
inline portMUX_TYPE& interrupt_lock_mux() {
  static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  return mux;
}
#endif

class InterruptLock {
 public:
#if defined(ARDUINO_ARCH_ESP32)
  // Unlike noInterrupts()/interrupts(), portENTER_CRITICAL() nests. It holds
  // the GPIO interrupt: the Arduino core installs it at level 1.
  InterruptLock() { portENTER_CRITICAL(&interrupt_lock_mux()); }
  ~InterruptLock() { portEXIT_CRITICAL(&interrupt_lock_mux()); }
#elif defined(FAKE_ARDUINO)
  // Native tests (test/fake_arduino): there are no interrupts, the tests call
  // on_ccp_rising() themselves. User-provided, so that an unused lock
  // does not warn.
  InterruptLock() {}
  ~InterruptLock() {}
#else
#error "InterruptLock: unsupported architecture"
#endif

  InterruptLock(const InterruptLock&) = delete;
  InterruptLock& operator=(const InterruptLock&) = delete;
};

#endif  // INTERRUPT_LOCK_H_
