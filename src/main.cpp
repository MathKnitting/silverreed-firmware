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
  configure_machine_pins();  // solenoids off, DOB LOW

  // Initialize the program singletons.
  Ayab.init();
  // AYAB over USB and WiFi: the USB port goes through UsbLink, which takes
  // out the Improv WiFi configuration packets (improv_serial.h).
  Ayab.set_stream(&UsbLink);
  WifiManager.init();  // see wifi_manager.h
  KnittingProcess.reset();
  KnittingProcess.attach_ccp_interrupt();
  StatusDisplay.init();  // status LEDs D5 and D6, see status_display.h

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
