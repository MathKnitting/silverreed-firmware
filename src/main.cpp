/**
 * Entry point of the firmware.
 */
// The ESP32 diagnostic firmware has its own setup()/loop(), see
// debug_esp32.cpp.
#ifndef DEBUG_ESP32

#include <Arduino.h>

#include "communication/ayab.h"
#include "communication/improv_serial.h"
#include "communication/wifi_manager.h"
#include "config.h"
#include "debug.h"
#include "knitting.h"
#include "status_display.h"

void setup() {
  /**
   * Setup run at the start of the board.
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
  // AYAB over USB and WiFi: the USB port goes through UsbLink, which takes
  // out the Improv WiFi configuration packets (improv_serial.h).
  Ayab.set_stream(&UsbLink);
  WifiManager.init();  // see wifi_manager.h
  KnittingProcess.reset();
  KnittingProcess.attach_ccp_interrupt();
  StatusDisplay.init();  // status LEDs D5 and D6, see status_display.h

  // DEBUG
  DEBUG_START();
  DEBUG_PRINTLN("Init done");
}

void loop() {
  /**
   * Loop run continuously after the setup.
   */
  UsbLink.update();
  WifiManager.update();
  Ayab.update();
  KnittingProcess.knitting_loop();
  StatusDisplay.update();
}

#endif  // DEBUG_ESP32
