#include "test_integration.h"

#include <Arduino.h>
#include <unity.h>

#include "communication/ayab.h"
#include "config.h"
#include "knitting.h"
#include "machine/carriage.h"

void new_needle() {
  digitalWrite(PinsCorrespondance::CCP, LOW);
  KnittingProcess.knitting_loop();
  digitalWrite(PinsCorrespondance::CCP, HIGH);
  KnittingProcess.on_ccp_rising();
  KnittingProcess.knitting_loop();
}

void read_buffer(int number_of_bytes, bool* buffer) {
  for (int i = 0; i < number_of_bytes; i++) {
    new_needle();
    TEST_ASSERT_EQUAL(KnittingProcess.get_current_needle_index(), i);
    buffer[i] = digitalRead(PinsCorrespondance::DOB);
  }
}

void test_pattern_reading() {
  KnittingProcess.reset();

  // Initialize the knitting process
  uint8_t init_buffer[] = {0x05, 0x04, 0x9e};  // reqInit packet
  Ayab.receive(init_buffer, sizeof(init_buffer));

  // Set the carriage to knit to the right
  digitalWrite(PinsCorrespondance::HOK, LOW);
  KnittingProcess.knitting_loop();

  // Start the knitting process
  // req start b'\xc0\x01Tt\x02[\xc0'
  uint8_t start_buffer[] = {0x01, 0x54, 0x74, 0x02, 0x5b};  // reqStart packet
  Ayab.receive(start_buffer, sizeof(start_buffer));
  TEST_ASSERT_EQUAL(84, KnittingProcess.get_start_needle());
  TEST_ASSERT_EQUAL(116, KnittingProcess.get_end_needle());
  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());

  // cnf line from AYAB desktop (without SLIP delimiters 0xc0)
  // b'\xc0B\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\xe0\xc7\x0f\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00q\xc0'
  uint8_t confline_buffer[] = {
      0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0xe0, 0xc7, 0x0f, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x71};  // cnfLine packet
  Ayab.receive(confline_buffer, sizeof(confline_buffer));

  KnittingProcess.knitting_loop();
  TEST_ASSERT_EQUAL(LOW, digitalRead(PinsCorrespondance::DOB));

  // test not being in pattern
  for (int i = 0; i < 20; i++) {
    new_needle();
    TEST_ASSERT_EQUAL(LOW, digitalRead(PinsCorrespondance::DOB));
  }

  // set in pattern flag
  digitalWrite(PinsCorrespondance::KSL, HIGH);

  bool pattern_buffer[33];
  bool expected_buffer[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1,
                            1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1};
  read_buffer(33, pattern_buffer);

  for (int i = 0; i < 33; i++) {
    TEST_ASSERT_EQUAL_MESSAGE(
        expected_buffer[i], pattern_buffer[i],
        "Pattern mismatch - check debug output for index");
  }
}

// Knit one row of a 250-needle machine (SK570, SK830) in the given direction,
// with a 32-byte line. The pattern section is one needle wider than the
// range: that needle must not be selected.
static void knit_250_needles(uint8_t hok) {
  const uint8_t needles = 250;
  const uint8_t data_len = 32;
  KnittingProcess.reset();
  digitalWrite(PinsCorrespondance::KSL, LOW);
  digitalWrite(PinsCorrespondance::HOK, hok);

  uint8_t init_msg[] = {0x05, static_cast<uint8_t>(MachineType::SK_FINE_GAUGE),
                        0x00};
  init_msg[2] = Ayab.CRC8(init_msg, 2);
  Ayab.receive(init_msg, sizeof(init_msg));
  KnittingProcess.knitting_loop();

  uint8_t start_msg[] = {0x01, 0x00, needles - 1, 0x02, 0x00};
  start_msg[4] = Ayab.CRC8(start_msg, 4);
  Ayab.receive(start_msg, sizeof(start_msg));
  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());
  KnittingProcess.knitting_loop();

  uint8_t line_msg[data_len + CNF_LINE_OVERHEAD_LEN];
  line_msg[0] = 0x42;
  line_msg[1] = 0x00;
  line_msg[2] = 0x00;
  line_msg[3] = 0x00;
  for (uint8_t i = 0; i < data_len; i++) {
    line_msg[CNF_LINE_HEADER_LEN + i] = static_cast<uint8_t>(i * 37U + 11U);
  }
  line_msg[CNF_LINE_HEADER_LEN + data_len] =
      Ayab.CRC8(line_msg, CNF_LINE_HEADER_LEN + data_len);
  Ayab.receive(line_msg, sizeof(line_msg));
  KnittingProcess.knitting_loop();

  digitalWrite(PinsCorrespondance::KSL, HIGH);
  for (int i = 0; i <= needles; i++) {
    new_needle();
    int needle = hok == HIGH ? needles - 1 - i : i;
    bool expected = false;  // needle outside the range
    if (i < needles) {
      uint8_t data = line_msg[CNF_LINE_HEADER_LEN + (needle >> 3)];
      // the firmware inverts the data of AYAB
      expected = !bitRead(data, needle & 0x07);
    }
    TEST_ASSERT_EQUAL_MESSAGE(expected, digitalRead(PinsCorrespondance::DOB),
                              "250-needle pattern mismatch");
  }

  digitalWrite(PinsCorrespondance::KSL, LOW);
  digitalWrite(PinsCorrespondance::HOK, LOW);
  KnittingProcess.reset();
}

void test_250_needles_to_right() { knit_250_needles(LOW); }

void test_250_needles_to_left() { knit_250_needles(HIGH); }

void run_module_integration_tests() {
  RUN_TEST(test_pattern_reading);
  RUN_TEST(test_250_needles_to_right);
  RUN_TEST(test_250_needles_to_left);
}
