/**
 * @file test_main.cpp
 * @brief Runs the test modules, one per file, on the host (env:native).
 */

#define RUN_MODULE(run_function) \
  extern void run_function();    \
  run_function();

#include <Arduino.h>
#include <unity.h>

#include "config.h"
#include "test_ayab.h"
#include "test_carriage.h"
#include "test_improv.h"
#include "test_integration.h"
#include "test_knitting.h"
#include "test_ota_image.h"
#include "test_pattern.h"
#include "test_status_display.h"
#include "test_version.h"
#include "test_wifi_settings.h"

int main() {
  UNITY_BEGIN();

  // Start with every machine signal LOW (test/fake_arduino/Arduino.h).
  digitalWrite(pins::ND1, LOW);
  digitalWrite(pins::DOB, LOW);
  digitalWrite(pins::CCP, LOW);
  digitalWrite(pins::HOK, LOW);
  digitalWrite(pins::KSL, LOW);
  digitalWrite(pins::SOLENOID_POWER, LOW);

  RUN_MODULE(run_module_carriage_tests);
  RUN_MODULE(run_module_pattern_tests);
  RUN_MODULE(run_module_knitting_tests);
  RUN_MODULE(run_module_version_tests);
  RUN_MODULE(run_module_ayab_tests);
  RUN_MODULE(run_module_integration_tests);
  RUN_MODULE(run_module_status_display_tests);
  RUN_MODULE(run_module_wifi_settings_tests);
  RUN_MODULE(run_module_improv_tests);
  RUN_MODULE(run_module_ota_image_tests);

  return UNITY_END();
}
