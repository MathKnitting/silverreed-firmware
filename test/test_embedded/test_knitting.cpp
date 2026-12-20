#include "test_knitting.h"

#include "Arduino.h"
#include "communication/ayab.h"
#include "config.h"
#include "interrupt_lock.h"
#include "knitting.h"
#include "test_integration.h"
#include "unity.h"

void test_knitting_state_transitions() {
  KnittingProcess.reset();

  // Initial state should be Idle
  TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());

  // After init, should be WaitingStart
  bool init_result = KnittingProcess.init(
      static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));
  TEST_ASSERT_TRUE(init_result);
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());

  // Calling init again should reset the knitting process
  init_result = KnittingProcess.init(
      static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));
  TEST_ASSERT_TRUE(init_result);
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());

  // Start knitting should transition to Knitting state
  TEST_ASSERT_EQUAL(StartResult::Started,
                    KnittingProcess.start_knitting(50, 100, false, false));
  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());
  TEST_ASSERT_EQUAL(50, KnittingProcess.get_start_needle());
  TEST_ASSERT_EQUAL(100, KnittingProcess.get_end_needle());
}

void test_knitting_needle_index_tracking() {
  KnittingProcess.reset();

  // Initialize and start knitting
  uint8_t init_buffer[] = {0x05, 0x04, 0x9e};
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
  new_needle();

  // Should increment to 0
  TEST_ASSERT_EQUAL(0, KnittingProcess.get_current_needle_index());

  // Another needle
  new_needle();

  TEST_ASSERT_EQUAL(1, KnittingProcess.get_current_needle_index());

  // Exit pattern section - should reset to -1 at the next needle
  digitalWrite(PinsCorrespondance::KSL, LOW);
  new_needle();

  TEST_ASSERT_EQUAL(-1, KnittingProcess.get_current_needle_index());
}

void test_knitting_edge_cases() {
  KnittingProcess.reset();

  // Test start_needle == end_needle (single needle)
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));
  TEST_ASSERT_EQUAL(StartResult::Started,
                    KnittingProcess.start_knitting(100, 100, false, false));
  TEST_ASSERT_EQUAL(100, KnittingProcess.get_start_needle());
  TEST_ASSERT_EQUAL(100, KnittingProcess.get_end_needle());

  // Reset and test maximum range
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));
  TEST_ASSERT_EQUAL(StartResult::Started,
                    KnittingProcess.start_knitting(0, 199, false, false));
  TEST_ASSERT_EQUAL(0, KnittingProcess.get_start_needle());
  TEST_ASSERT_EQUAL(199, KnittingProcess.get_end_needle());

  // The range is limited by the needle count of the machine type
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));
  TEST_ASSERT_EQUAL(StartResult::InvalidNeedleRange,
                    KnittingProcess.start_knitting(0, 200, false, false));
  TEST_ASSERT_EQUAL(StartResult::InvalidNeedleRange,
                    KnittingProcess.start_knitting(101, 100, false, false));

  // Without a valid reqInit, the state is checked first
  KnittingProcess.reset();
  TEST_ASSERT_EQUAL(StartResult::WrongState,
                    KnittingProcess.start_knitting(0, 200, false, false));

  // 250-needle machines (SK570, SK830)
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_FINE_GAUGE));
  TEST_ASSERT_EQUAL(StartResult::Started,
                    KnittingProcess.start_knitting(0, 249, false, false));
  TEST_ASSERT_EQUAL(249, KnittingProcess.get_end_needle());
}

void test_knitting_line_too_short_ignored() {
  // A line must hold end_needle: 14 bytes hold needles 0 to 111 only.
  uint8_t line[MAX_LINE_BUFFER_LEN] = {0};
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));
  KnittingProcess.start_knitting(0, 199, false, false);
  KnittingProcess.set_next_line(0, false, line, 14);
  TEST_ASSERT_NULL(KnittingProcess.get_pattern().get_buffer());

  // 25 bytes hold needles 0 to 199
  KnittingProcess.set_next_line(0, false, line, 25);
  TEST_ASSERT_NOT_NULL(KnittingProcess.get_pattern().get_buffer());

  // 14 bytes are enough on a 110-needle machine (SK890)
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_BULKY));
  KnittingProcess.start_knitting(0, 109, false, false);
  KnittingProcess.set_next_line(0, false, line, 14);
  TEST_ASSERT_NOT_NULL(KnittingProcess.get_pattern().get_buffer());
  KnittingProcess.reset();
}

void test_knitting_waiting_start_carriage_detection() {
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));

  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());

  // Initialize carriage position
  digitalWrite(PinsCorrespondance::CCP, LOW);
  digitalWrite(PinsCorrespondance::HOK, LOW);
  KnittingProcess.knitting_loop();

  // CCP rising edges before the last one needed: nothing is sent.
  // The solenoid power is turned on together with the direction message
  // (indState), so it shows when the message is sent.
  for (uint8_t i = 1; i < START_CCP_RISING_EDGES; i++) {
    new_needle();
    TEST_ASSERT_EQUAL(LOW, digitalRead(PinsCorrespondance::SOLENOID_POWER));
  }

  // Last rising edge needed: the direction is sent
  new_needle();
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

  uint8_t init_buffer[] = {0x05, 0x04, 0x9e};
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

void test_knitting_no_line() {
  // Needles reached before the first line: DOB stays LOW, but the needles are
  // still counted.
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

  uint8_t init_buffer[] = {0x05, 0x04, 0x9e};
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
    new_needle();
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
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));

  digitalWrite(PinsCorrespondance::CCP, LOW);
  digitalWrite(PinsCorrespondance::HOK, LOW);
  KnittingProcess.knitting_loop();

  for (uint8_t i = 0; i < START_CCP_RISING_EDGES; i++) {
    new_needle();
  }
  TEST_ASSERT_EQUAL(HIGH, digitalRead(PinsCorrespondance::SOLENOID_POWER));

  // The carriage stops
  delay(SOLENOID_INACTIVITY_TIMEOUT_MS + 100);
  KnittingProcess.knitting_loop();
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
  TEST_ASSERT_EQUAL(LOW, digitalRead(PinsCorrespondance::SOLENOID_POWER));

  // The carriage moves again
  new_needle();
  TEST_ASSERT_EQUAL(HIGH, digitalRead(PinsCorrespondance::SOLENOID_POWER));

  reset_pins();
}

void test_knitting_restart_after_last_line() {
  // A pattern finishes normally (last-line flag), then a second pattern is
  // started without rebooting: it must start from row 0 again (issue #60).
  KnittingProcess.reset();
  digitalWrite(PinsCorrespondance::HOK, LOW);
  digitalWrite(PinsCorrespondance::KSL, LOW);
  digitalWrite(PinsCorrespondance::CCP, LOW);

  uint8_t line[MAX_LINE_BUFFER_LEN] = {0};
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));
  KnittingProcess.start_knitting(84, 116, false, false);
  KnittingProcess.knitting_loop();  // Requests row 0
  KnittingProcess.set_next_line(0, false, line, MAX_LINE_BUFFER_LEN);
  KnittingProcess.set_next_line(1, true, line, MAX_LINE_BUFFER_LEN);
  TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());
  TEST_ASSERT_FALSE(KnittingProcess.is_solenoid_powered());

  // Second pattern: row 0 must be requested at the first loop
  TEST_ASSERT_TRUE(KnittingProcess.init(
      static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE)));
  TEST_ASSERT_EQUAL(StartResult::Started,
                    KnittingProcess.start_knitting(84, 116, false, false));
  TEST_ASSERT_FALSE(KnittingProcess.is_line_requested());
  KnittingProcess.knitting_loop();
  TEST_ASSERT_TRUE(KnittingProcess.is_line_requested());

  // No line of the first pattern is left: no needle is selected
  digitalWrite(PinsCorrespondance::KSL, HIGH);
  for (int needle = 0; needle <= 32; needle++) {
    new_needle();
    TEST_ASSERT_EQUAL(LOW, digitalRead(PinsCorrespondance::DOB));
  }

  reset_pins();
}

void test_interrupt_lock_nests() {
  // reset() takes a lock and is called from init() and set_next_line(): the
  // inner lock must not enable the interrupts when it ends.
  const uint8_t sreg = SREG;
  sei();
  {
    InterruptLock outer;
    TEST_ASSERT_FALSE(bit_is_set(SREG, SREG_I));
    {
      InterruptLock inner;
      TEST_ASSERT_FALSE(bit_is_set(SREG, SREG_I));
    }
    TEST_ASSERT_FALSE(bit_is_set(SREG, SREG_I));
  }
  TEST_ASSERT_TRUE(bit_is_set(SREG, SREG_I));

  // Interrupts disabled before the lock stay disabled after it.
  cli();
  {
    InterruptLock lock;
  }
  TEST_ASSERT_FALSE(bit_is_set(SREG, SREG_I));
  SREG = sreg;
}

void run_module_knitting_tests() {
  RUN_TEST(test_interrupt_lock_nests);
  RUN_TEST(test_knitting_line_too_short_ignored);
  RUN_TEST(test_knitting_state_transitions);
  RUN_TEST(test_knitting_needle_index_tracking);
  RUN_TEST(test_knitting_edge_cases);
  RUN_TEST(test_knitting_waiting_start_carriage_detection);
  RUN_TEST(test_knitting_no_line);
  RUN_TEST(test_knitting_reset_sets_DOB_low);
  RUN_TEST(test_knitting_waiting_start_power_timeout);
  RUN_TEST(test_knitting_restart_after_last_line);
}
