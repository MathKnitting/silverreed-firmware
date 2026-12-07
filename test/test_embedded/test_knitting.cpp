#include "test_knitting.h"

#include "Arduino.h"
#include "communication/ayab.h"
#include "config.h"
#include "knitting.h"
#include "unity.h"

void test_knitting_state_transitions() {
  KnittingProcess.reset();

  // Initial state should be Idle
  TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());

  // After init, should be WaitingStart
  bool init_result = KnittingProcess.init();
  TEST_ASSERT_TRUE(init_result);
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());

  // Calling init again should reset the knitting process
  init_result = KnittingProcess.init();
  TEST_ASSERT_TRUE(init_result);
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());

  // Start knitting should transition to Knitting state
  bool start_result = KnittingProcess.start_knitting(50, 100, false, false);
  TEST_ASSERT_TRUE(start_result);
  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());
  TEST_ASSERT_EQUAL(50, KnittingProcess.get_start_needle());
  TEST_ASSERT_EQUAL(100, KnittingProcess.get_end_needle());
}

void test_knitting_needle_index_tracking() {
  KnittingProcess.reset();

  // Initialize and start knitting
  uint8_t init_buffer[] = {0x05, 0x01, 0xa1};
  Ayab.receive(init_buffer, sizeof(init_buffer));

  uint8_t start_buffer[] = {0x01, 0x54, 0x74, 0x02, 0x5b};
  Ayab.receive(start_buffer, sizeof(start_buffer));

  // Set carriage direction to right
  digitalWrite(PinsCorrespondance::HOK, LOW);

  // Provide pattern data
  uint8_t confline_buffer[] = {0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0,
                               0xc7, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x71};
  Ayab.receive(confline_buffer, sizeof(confline_buffer));

  // Enter pattern section
  digitalWrite(PinsCorrespondance::KSL, HIGH);

  // Needle index should start at -1
  TEST_ASSERT_EQUAL(-1, KnittingProcess.get_current_needle_index());

  // Simulate needle transitions
  digitalWrite(PinsCorrespondance::CCP, LOW);
  KnittingProcess.knitting_loop();
  digitalWrite(PinsCorrespondance::CCP, HIGH);
  KnittingProcess.knitting_loop();

  // Should increment to 0
  TEST_ASSERT_EQUAL(0, KnittingProcess.get_current_needle_index());

  // Another needle
  digitalWrite(PinsCorrespondance::CCP, LOW);
  KnittingProcess.knitting_loop();
  digitalWrite(PinsCorrespondance::CCP, HIGH);
  KnittingProcess.knitting_loop();

  TEST_ASSERT_EQUAL(1, KnittingProcess.get_current_needle_index());

  digitalWrite(PinsCorrespondance::CCP, LOW);
  KnittingProcess.knitting_loop();

  // Exit pattern section - should reset to -1
  digitalWrite(PinsCorrespondance::KSL, LOW);
  digitalWrite(PinsCorrespondance::CCP, HIGH);
  KnittingProcess.knitting_loop();

  TEST_ASSERT_EQUAL(-1, KnittingProcess.get_current_needle_index());
}

void test_knitting_edge_cases() {
  KnittingProcess.reset();

  // Test start_needle == end_needle (single needle)
  KnittingProcess.init();
  bool result = KnittingProcess.start_knitting(100, 100, false, false);
  TEST_ASSERT_TRUE(result);
  TEST_ASSERT_EQUAL(100, KnittingProcess.get_start_needle());
  TEST_ASSERT_EQUAL(100, KnittingProcess.get_end_needle());

  // Reset and test maximum range
  KnittingProcess.reset();
  KnittingProcess.init();
  result = KnittingProcess.start_knitting(0, 199, false, false);
  TEST_ASSERT_TRUE(result);
  TEST_ASSERT_EQUAL(0, KnittingProcess.get_start_needle());
  TEST_ASSERT_EQUAL(199, KnittingProcess.get_end_needle());
}

void test_knitting_waiting_start_carriage_detection() {
  KnittingProcess.reset();
  KnittingProcess.init();

  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());

  // Initialize carriage position
  digitalWrite(PinsCorrespondance::CCP, LOW);
  digitalWrite(PinsCorrespondance::HOK, LOW);
  KnittingProcess.knitting_loop();

  // CCP rising edges before the last one needed: nothing is sent.
  // The solenoid power is turned on together with the direction message
  // (indState), so it shows when the message is sent.
  for (uint8_t i = 1; i < START_CCP_RISING_EDGES; i++) {
    digitalWrite(PinsCorrespondance::CCP, HIGH);
    KnittingProcess.knitting_loop();
    digitalWrite(PinsCorrespondance::CCP, LOW);
    KnittingProcess.knitting_loop();
    TEST_ASSERT_EQUAL(LOW, digitalRead(PinsCorrespondance::SOLENOID_POWER));
  }

  // Last rising edge needed: the direction is sent
  digitalWrite(PinsCorrespondance::CCP, HIGH);
  KnittingProcess.knitting_loop();
  TEST_ASSERT_EQUAL(HIGH, digitalRead(PinsCorrespondance::SOLENOID_POWER));

  // Should still be in WaitingStart but carriage movement detected
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());

  // Now start knitting properly
  uint8_t start_buffer[] = {0x01, 0x54, 0x74, 0x02, 0x5b};
  Ayab.receive(start_buffer, sizeof(start_buffer));

  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());
}

// Start knitting and let knitting_loop() request row 0, without sending the
// line: the pattern buffer is still not set (issue #59).
static void start_knitting_without_line() {
  KnittingProcess.reset();

  uint8_t init_buffer[] = {0x05, 0x01, 0xa1};
  Ayab.receive(init_buffer, sizeof(init_buffer));
  uint8_t start_buffer[] = {0x01, 0x54, 0x74, 0x02, 0x5b};
  Ayab.receive(start_buffer, sizeof(start_buffer));

  digitalWrite(PinsCorrespondance::HOK, LOW);
  digitalWrite(PinsCorrespondance::KSL, LOW);
  digitalWrite(PinsCorrespondance::CCP, LOW);
  digitalWrite(PinsCorrespondance::DOB, LOW);
  KnittingProcess.knitting_loop();  // Requests row 0

  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());

  // Enter the pattern section
  digitalWrite(PinsCorrespondance::KSL, HIGH);
}

// Put the pins back to LOW, as the next tests expect.
static void reset_pins() {
  KnittingProcess.reset();
  digitalWrite(PinsCorrespondance::KSL, LOW);
  digitalWrite(PinsCorrespondance::CCP, LOW);
  digitalWrite(PinsCorrespondance::DOB, LOW);
}

void test_knitting_no_line_polling() {
  // Needles reached before the first line (polling): DOB stays LOW, but the
  // needles are still counted.
  start_knitting_without_line();

  for (int needle = 0; needle <= 32; needle++) {
    digitalWrite(PinsCorrespondance::CCP, LOW);
    KnittingProcess.knitting_loop();
    digitalWrite(PinsCorrespondance::CCP, HIGH);
    KnittingProcess.knitting_loop();

    TEST_ASSERT_EQUAL(needle, KnittingProcess.get_current_needle_index());
    TEST_ASSERT_EQUAL(LOW, digitalRead(PinsCorrespondance::DOB));
  }
  reset_pins();
}

void test_knitting_no_line_interrupt() {
  // Same as test_knitting_no_line_polling, with the CCP interrupt handler
  // used on the ESP32.
  start_knitting_without_line();
  digitalWrite(PinsCorrespondance::CCP, HIGH);

  for (int needle = 0; needle <= 32; needle++) {
    KnittingProcess.on_ccp_rising();

    TEST_ASSERT_EQUAL(needle, KnittingProcess.get_current_needle_index());
    TEST_ASSERT_EQUAL(LOW, digitalRead(PinsCorrespondance::DOB));
  }
  reset_pins();
}

void test_knitting_reset_sets_DOB_low() {
  // Cancel knitting while DOB is HIGH, then restart: reqInit must set the DOB
  // pin to LOW (issue #63).
  KnittingProcess.reset();

  uint8_t init_buffer[] = {0x05, 0x01, 0xa1};
  Ayab.receive(init_buffer, sizeof(init_buffer));
  uint8_t start_buffer[] = {0x01, 0x54, 0x74, 0x02, 0x5b};
  Ayab.receive(start_buffer, sizeof(start_buffer));

  digitalWrite(PinsCorrespondance::HOK, LOW);
  digitalWrite(PinsCorrespondance::KSL, LOW);
  digitalWrite(PinsCorrespondance::CCP, LOW);
  KnittingProcess.knitting_loop();  // Requests row 0

  uint8_t confline_buffer[] = {0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0,
                               0xc7, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x71};
  Ayab.receive(confline_buffer, sizeof(confline_buffer));

  // Knit in the pattern section until a needle sets DOB HIGH
  digitalWrite(PinsCorrespondance::KSL, HIGH);
  for (int needle = 0; needle <= 32; needle++) {
    digitalWrite(PinsCorrespondance::CCP, LOW);
    KnittingProcess.knitting_loop();
    digitalWrite(PinsCorrespondance::CCP, HIGH);
    KnittingProcess.knitting_loop();
    if (digitalRead(PinsCorrespondance::DOB) == HIGH) {
      break;
    }
  }
  TEST_ASSERT_EQUAL(HIGH, digitalRead(PinsCorrespondance::DOB));

  // AYAB is restarted and sends reqInit: the knitting process is reset
  Ayab.receive(init_buffer, sizeof(init_buffer));
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
  TEST_ASSERT_EQUAL(LOW, digitalRead(PinsCorrespondance::DOB));

  reset_pins();
}

void test_knitting_waiting_start_power_timeout() {
  // The carriage moves after reqInit, then stops and reqStart never arrives:
  // the solenoid power must turn off after the inactivity timeout, and turn
  // on again when the carriage moves (issue #64).
  KnittingProcess.reset();
  KnittingProcess.init();

  digitalWrite(PinsCorrespondance::CCP, LOW);
  digitalWrite(PinsCorrespondance::HOK, LOW);
  KnittingProcess.knitting_loop();

  for (uint8_t i = 0; i < START_CCP_RISING_EDGES; i++) {
    digitalWrite(PinsCorrespondance::CCP, HIGH);
    KnittingProcess.knitting_loop();
    digitalWrite(PinsCorrespondance::CCP, LOW);
    KnittingProcess.knitting_loop();
  }
  TEST_ASSERT_EQUAL(HIGH, digitalRead(PinsCorrespondance::SOLENOID_POWER));

  // The carriage stops
  delay(SOLENOID_INACTIVITY_TIMEOUT_MS + 100);
  KnittingProcess.knitting_loop();
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
  TEST_ASSERT_EQUAL(LOW, digitalRead(PinsCorrespondance::SOLENOID_POWER));

  // The carriage moves again
  digitalWrite(PinsCorrespondance::CCP, HIGH);
  KnittingProcess.knitting_loop();
  TEST_ASSERT_EQUAL(HIGH, digitalRead(PinsCorrespondance::SOLENOID_POWER));

  reset_pins();
}

void run_module_knitting_tests() {
  RUN_TEST(test_knitting_state_transitions);
  RUN_TEST(test_knitting_needle_index_tracking);
  RUN_TEST(test_knitting_edge_cases);
  RUN_TEST(test_knitting_waiting_start_carriage_detection);
  RUN_TEST(test_knitting_no_line_polling);
  RUN_TEST(test_knitting_no_line_interrupt);
  RUN_TEST(test_knitting_reset_sets_DOB_low);
  RUN_TEST(test_knitting_waiting_start_power_timeout);
}
