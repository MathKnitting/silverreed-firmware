#include "test_knitting.h"

#include "Arduino.h"
#include "communication/ayab.h"
#include "config.h"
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
  digitalWrite(pins::HOK, LOW);

  // Provide pattern data
  uint8_t confline_buffer[] = {0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0,
                               0xc7, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x71};
  Ayab.receive(confline_buffer, sizeof(confline_buffer));

  // Enter pattern section
  digitalWrite(pins::KSL, HIGH);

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
  digitalWrite(pins::KSL, LOW);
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
  digitalWrite(pins::CCP, LOW);
  digitalWrite(pins::HOK, LOW);
  KnittingProcess.knitting_loop();

  // CCP rising edges before the last one needed: nothing is sent.
  // The solenoid power is turned on together with the direction message
  // (indState), so it shows when the message is sent.
  for (uint8_t i = 1; i < START_CCP_RISING_EDGES; i++) {
    new_needle();
    TEST_ASSERT_EQUAL(LOW, digitalRead(pins::SOLENOID_POWER));
  }

  // Last rising edge needed: the direction is sent
  new_needle();
  TEST_ASSERT_EQUAL(HIGH, digitalRead(pins::SOLENOID_POWER));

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

  digitalWrite(pins::HOK, LOW);
  digitalWrite(pins::KSL, LOW);
  digitalWrite(pins::CCP, LOW);
  digitalWrite(pins::DOB, LOW);
  KnittingProcess.knitting_loop();  // Requests row 0

  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());

  // Enter the pattern section
  digitalWrite(pins::KSL, HIGH);
}

// Put the pins back to LOW, as the next tests expect.
static void reset_pins() {
  KnittingProcess.reset();
  digitalWrite(pins::KSL, LOW);
  digitalWrite(pins::CCP, LOW);
  digitalWrite(pins::DOB, LOW);
}

// Captures what Ayab sends.
class SentBytes : public Stream {
 public:
  uint8_t data[64] = {};
  size_t len = 0;
  size_t write(uint8_t byte) override {
    if (len < sizeof(data)) {
      data[len++] = byte;
    }
    return 1;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
};

// cnfLine of a row with 25 bytes of pixel data (200 needles): needle 0 only.
static void send_line(uint8_t row) {
  uint8_t msg[CNF_LINE_HEADER_LEN + 25U + 1U] = {};
  msg[0] = static_cast<uint8_t>(AYAB_API::cnfLine);
  msg[1] = row;
  msg[CNF_LINE_HEADER_LEN] = 0x01;
  msg[sizeof(msg) - 1U] = Ayab.crc8(msg, sizeof(msg) - 1U);
  Ayab.receive(msg, sizeof(msg));
}

void test_knitting_line_missing_stops() {
  // Row 0 has not come when the carriage enters the pattern section: the
  // knitting stops and AYAB gets an indState error (issue #65).
  start_knitting_without_line();
  TEST_ASSERT_TRUE(KnittingProcess.is_line_requested());

  digitalWrite(pins::CCP, HIGH);
  KnittingProcess.on_ccp_rising();
  TEST_ASSERT_EQUAL(LOW, digitalRead(pins::DOB));
  TEST_ASSERT_EQUAL(CARRIAGE_OFF_PATTERN,
                    KnittingProcess.get_current_needle_index());
  // The next needles are not counted while the stop is pending.
  KnittingProcess.on_ccp_rising();
  TEST_ASSERT_EQUAL(CARRIAGE_OFF_PATTERN,
                    KnittingProcess.get_current_needle_index());

  // knitting_loop() stops and sends indState with the error.
  SentBytes sent;
  Stream* previous = Ayab.get_stream();
  Ayab.set_stream(&sent);
  KnittingProcess.knitting_loop();
  Ayab.set_stream(previous);

  TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());
  TEST_ASSERT_TRUE(KnittingProcess.has_line_missing_error());
  TEST_ASSERT_FALSE(KnittingProcess.is_solenoid_powered());
  TEST_ASSERT_EQUAL(LOW, digitalRead(pins::SOLENOID_POWER));
  // SLIP: END, indState, error, ...
  TEST_ASSERT_GREATER_OR_EQUAL(3U, sent.len);
  TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(AYAB_API::indState),
                         sent.data[1]);
  TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(ErrorCode::RECOVERABLE_ERROR),
                         sent.data[2]);

  // The line that comes too late is ignored.
  send_line(0);
  TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());
  TEST_ASSERT_NULL(KnittingProcess.get_pattern().get_buffer());

  // The error stays until the next reqInit.
  KnittingProcess.knitting_loop();
  TEST_ASSERT_TRUE(KnittingProcess.has_line_missing_error());
  uint8_t init_buffer[] = {0x05, 0x04, 0x9e};
  Ayab.receive(init_buffer, sizeof(init_buffer));
  TEST_ASSERT_FALSE(KnittingProcess.has_line_missing_error());
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());

  reset_pins();
}

void test_knitting_next_line_in_time() {
  // Row 0 is knitted, then row 1 comes before the carriage enters the
  // pattern section again: the knitting goes on.
  start_knitting_without_line();
  send_line(0);
  TEST_ASSERT_FALSE(KnittingProcess.is_line_requested());

  digitalWrite(pins::CCP, HIGH);
  KnittingProcess.on_ccp_rising();  // needle 0, selected
  TEST_ASSERT_EQUAL(0, KnittingProcess.get_current_needle_index());
  TEST_ASSERT_EQUAL(HIGH, digitalRead(pins::DOB));

  // Out of the pattern section: row 1 is requested.
  digitalWrite(pins::KSL, LOW);
  KnittingProcess.on_ccp_rising();
  KnittingProcess.knitting_loop();
  TEST_ASSERT_TRUE(KnittingProcess.is_line_requested());
  send_line(1);
  TEST_ASSERT_FALSE(KnittingProcess.is_line_requested());

  digitalWrite(pins::KSL, HIGH);
  KnittingProcess.on_ccp_rising();
  KnittingProcess.knitting_loop();
  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());
  TEST_ASSERT_FALSE(KnittingProcess.has_line_missing_error());
  TEST_ASSERT_EQUAL(0, KnittingProcess.get_current_needle_index());

  reset_pins();
}

void test_knitting_next_line_late() {
  // Row 1 has been requested but has not come when the carriage enters the
  // pattern section again: the knitting stops, even before knitting_loop()
  // sends the request.
  start_knitting_without_line();
  send_line(0);
  digitalWrite(pins::CCP, HIGH);
  KnittingProcess.on_ccp_rising();

  digitalWrite(pins::KSL, LOW);
  KnittingProcess.on_ccp_rising();  // request pending, not sent yet
  digitalWrite(pins::KSL, HIGH);
  KnittingProcess.on_ccp_rising();
  TEST_ASSERT_EQUAL(LOW, digitalRead(pins::DOB));

  KnittingProcess.knitting_loop();
  TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());
  TEST_ASSERT_TRUE(KnittingProcess.has_line_missing_error());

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

  digitalWrite(pins::HOK, LOW);
  digitalWrite(pins::KSL, LOW);
  digitalWrite(pins::CCP, LOW);
  KnittingProcess.knitting_loop();  // Requests row 0

  uint8_t confline_buffer[] = {0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0,
                               0xc7, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x71};
  Ayab.receive(confline_buffer, sizeof(confline_buffer));

  // Knit in the pattern section until a needle sets DOB HIGH
  digitalWrite(pins::KSL, HIGH);
  for (int needle = 0; needle <= 32; needle++) {
    new_needle();
    if (digitalRead(pins::DOB) == HIGH) {
      break;
    }
  }
  TEST_ASSERT_EQUAL(HIGH, digitalRead(pins::DOB));

  // AYAB is restarted and sends reqInit: the knitting process is reset
  Ayab.receive(init_buffer, sizeof(init_buffer));
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
  TEST_ASSERT_EQUAL(LOW, digitalRead(pins::DOB));

  reset_pins();
}

void test_knitting_waiting_start_power_timeout() {
  // The carriage moves after reqInit, then stops and reqStart never arrives:
  // the solenoid power must turn off after the inactivity timeout, and turn
  // on again when the carriage moves (issue #64).
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));

  digitalWrite(pins::CCP, LOW);
  digitalWrite(pins::HOK, LOW);
  KnittingProcess.knitting_loop();

  for (uint8_t i = 0; i < START_CCP_RISING_EDGES; i++) {
    new_needle();
  }
  TEST_ASSERT_EQUAL(HIGH, digitalRead(pins::SOLENOID_POWER));

  // The carriage stops
  delay(SOLENOID_INACTIVITY_TIMEOUT_MS + 100);
  KnittingProcess.knitting_loop();
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
  TEST_ASSERT_EQUAL(LOW, digitalRead(pins::SOLENOID_POWER));

  // The carriage moves again
  new_needle();
  TEST_ASSERT_EQUAL(HIGH, digitalRead(pins::SOLENOID_POWER));

  reset_pins();
}

void test_knitting_restart_after_last_line() {
  // A pattern finishes normally (last-line flag), then a second pattern is
  // started without rebooting: it must start from row 0 again (issue #60).
  KnittingProcess.reset();
  digitalWrite(pins::HOK, LOW);
  digitalWrite(pins::KSL, LOW);
  digitalWrite(pins::CCP, LOW);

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
  digitalWrite(pins::KSL, HIGH);
  for (int needle = 0; needle <= 32; needle++) {
    new_needle();
    TEST_ASSERT_EQUAL(LOW, digitalRead(pins::DOB));
  }

  reset_pins();
}

void run_module_knitting_tests() {
  RUN_TEST(test_knitting_line_too_short_ignored);
  RUN_TEST(test_knitting_state_transitions);
  RUN_TEST(test_knitting_needle_index_tracking);
  RUN_TEST(test_knitting_edge_cases);
  RUN_TEST(test_knitting_waiting_start_carriage_detection);
  RUN_TEST(test_knitting_line_missing_stops);
  RUN_TEST(test_knitting_next_line_in_time);
  RUN_TEST(test_knitting_next_line_late);
  RUN_TEST(test_knitting_reset_sets_DOB_low);
  RUN_TEST(test_knitting_waiting_start_power_timeout);
  RUN_TEST(test_knitting_restart_after_last_line);
}
