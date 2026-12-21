#include "test_status_display.h"

#include <unity.h>

#include "status_display.h"

namespace {

void assert_color(const LedColor& expected, const LedColor& actual) {
  TEST_ASSERT_EQUAL_UINT8(expected.red, actual.red);
  TEST_ASSERT_EQUAL_UINT8(expected.green, actual.green);
  TEST_ASSERT_EQUAL_UINT8(expected.blue, actual.blue);
}

PcLedInputs idle_inputs() {
  PcLedInputs inputs;
  inputs.line_missing_error = false;
  inputs.knitting = Idle;
  inputs.line_wait_long = false;
  inputs.ayab_connected = false;
  inputs.network = NetworkState::Connected;
  return inputs;
}

// Instants in the on and off halves of a blink period.
constexpr unsigned long BLINK_ON_MS = 0;
constexpr unsigned long BLINK_OFF_MS = LED_BLINK_PERIOD_MS / 2;

}  // namespace

void test_led_blink_on() {
  TEST_ASSERT_TRUE(led_blink_on(0));
  TEST_ASSERT_TRUE(led_blink_on(LED_BLINK_PERIOD_MS / 2 - 1));
  TEST_ASSERT_FALSE(led_blink_on(LED_BLINK_PERIOD_MS / 2));
  TEST_ASSERT_FALSE(led_blink_on(LED_BLINK_PERIOD_MS - 1));
  TEST_ASSERT_TRUE(led_blink_on(LED_BLINK_PERIOD_MS));
}

void test_pc_led_knitting_states() {
  PcLedInputs inputs = idle_inputs();
  // The knitting state wins over the connection.
  inputs.ayab_connected = true;
  inputs.network = NetworkState::AccessPoint;

  inputs.knitting = WaitingStart;
  assert_color(LED_ORANGE, pc_led_color(inputs, BLINK_OFF_MS));

  inputs.knitting = Knitting;
  assert_color(LED_GREEN, pc_led_color(inputs, BLINK_ON_MS));
  assert_color(LED_GREEN, pc_led_color(inputs, BLINK_OFF_MS));

  // A line that does not come: green blinking.
  inputs.line_wait_long = true;
  assert_color(LED_GREEN, pc_led_color(inputs, BLINK_ON_MS));
  assert_color(LED_OFF, pc_led_color(inputs, BLINK_OFF_MS));
}

void test_pc_led_connection() {
  PcLedInputs inputs = idle_inputs();
  assert_color(LED_DIM_WHITE, pc_led_color(inputs, BLINK_OFF_MS));

  inputs.network = NetworkState::AccessPoint;
  assert_color(LED_VIOLET, pc_led_color(inputs, BLINK_OFF_MS));

  inputs.network = NetworkState::Connecting;
  assert_color(LED_BLUE, pc_led_color(inputs, BLINK_ON_MS));
  assert_color(LED_OFF, pc_led_color(inputs, BLINK_OFF_MS));

  // AYAB connected wins over the WiFi state, and does not blink.
  inputs.ayab_connected = true;
  assert_color(LED_BLUE, pc_led_color(inputs, BLINK_ON_MS));
  assert_color(LED_BLUE, pc_led_color(inputs, BLINK_OFF_MS));
}

void test_solenoid_led() {
  SolenoidLedInputs inputs;
  inputs.powered = false;
  inputs.voltage_low = true;
  inputs.dob_flash = true;
  assert_color(LED_OFF, solenoid_led_color(inputs));

  inputs.powered = true;
  // A missing supply wins over the DOB flashes.
  assert_color(LED_RED, solenoid_led_color(inputs));

  inputs.voltage_low = false;
  assert_color(LED_BLUE, solenoid_led_color(inputs));

  inputs.dob_flash = false;
  assert_color(LED_GREEN, solenoid_led_color(inputs));
}

void test_pc_led_line_missing() {
  // A line that came too late: red blinking, over every other state.
  PcLedInputs inputs = idle_inputs();
  inputs.ayab_connected = true;
  inputs.line_missing_error = true;
  assert_color(LED_RED, pc_led_color(inputs, BLINK_ON_MS));
  assert_color(LED_OFF, pc_led_color(inputs, BLINK_OFF_MS));
}

void run_module_status_display_tests() {
  RUN_TEST(test_led_blink_on);
  RUN_TEST(test_pc_led_knitting_states);
  RUN_TEST(test_pc_led_connection);
  RUN_TEST(test_solenoid_led);
  RUN_TEST(test_pc_led_line_missing);
}
