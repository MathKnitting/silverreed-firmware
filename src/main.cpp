/**
 * Entry point of the Arduino.
 */
// The ESP32 diagnostic firmware has its own setup()/loop(), see
// debug_esp32.cpp.
#ifndef DEBUG_ESP32

#include <Arduino.h>

#include "communication/ayab.h"
#include "config.h"
#include "debug.h"
#include "knitting.h"

#if defined(ARDUINO_ARCH_ESP32)
#include "communication/improv_serial.h"
#include "communication/wifi_manager.h"
#define WIFI_ENABLED 1
#endif

void setup() {
  /**
   * Setup run at the start of the Arduino.
   */
  // Set the pin modes.
  pinMode(PinsCorrespondance::ND1, INPUT_PULLUP);  // not used for now
  pinMode(PinsCorrespondance::KSL, INPUT_PULLUP);
  pinMode(PinsCorrespondance::DOB, OUTPUT);
  pinMode(PinsCorrespondance::CCP, INPUT_PULLUP);
  pinMode(PinsCorrespondance::HOK, INPUT_PULLUP);
  pinMode(PinsCorrespondance::SOLENOID_POWER, OUTPUT);

  // Set the DOB initial state to low.
  digitalWrite(PinsCorrespondance::DOB, LOW);
  digitalWrite(PinsCorrespondance::SOLENOID_POWER, LOW);

  // Initialize the program singletons.
  Ayab.init();
#ifdef WIFI_ENABLED
  // AYAB over USB and WiFi: the USB port goes through UsbLink, which takes
  // out the Improv WiFi configuration packets (improv_serial.h).
  Ayab.set_stream(&UsbLink);
  WifiManager.init();  // see wifi_manager.h
#endif
  KnittingProcess.reset();
  KnittingProcess.attach_ccp_interrupt();

  // DEBUG
  DEBUG_START();
  DEBUG_PRINTLN("Init done");
}

void loop() {
  /**
   * Loop run continuously after the setup.
   */
#ifdef WIFI_ENABLED
  UsbLink.update();
  WifiManager.update();
#endif
  Ayab.update();
  KnittingProcess.knitting_loop();
}

#endif  // DEBUG_ESP32
