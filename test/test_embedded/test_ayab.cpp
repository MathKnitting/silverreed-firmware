#include "test_ayab.h"

#include <Arduino.h>
#include <unity.h>

#include "communication/ayab.h"
#include "config.h"
#include "knitting.h"
#include "version.h"

void test_CRC8_calculation() {
  Ayab_& ayab_instance = Ayab_::get_instance();

  // Test known CRC8 values from the protocol
  // Example from reqStart: {0x01, 0x54, 0x74, 0x02} -> CRC = 0x5b
  uint8_t buffer1[] = {0x01, 0x54, 0x74, 0x02};
  uint8_t expected_crc1 = 0x5b;
  uint8_t calculated_crc1 = ayab_instance.crc8(buffer1, sizeof(buffer1));
  TEST_ASSERT_EQUAL_HEX8(expected_crc1, calculated_crc1);

  // Test from reqInit: {0x05, 0x04} -> CRC = 0x9e
  uint8_t buffer2[] = {0x05, 0x04};
  uint8_t expected_crc2 = 0x9e;
  uint8_t calculated_crc2 = ayab_instance.crc8(buffer2, sizeof(buffer2));
  TEST_ASSERT_EQUAL_HEX8(expected_crc2, calculated_crc2);

  // Test from cnfLine: first 29 bytes -> CRC = 0x71
  uint8_t buffer3[] = {0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0,
                       0xc7, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                       0x00, 0x00, 0x00, 0x00, 0x00};
  uint8_t expected_crc3 = 0x71;
  uint8_t calculated_crc3 = ayab_instance.crc8(buffer3, sizeof(buffer3));
  TEST_ASSERT_EQUAL_HEX8(expected_crc3, calculated_crc3);

  // Test empty buffer
  uint8_t buffer4[] = {};
  uint8_t expected_crc4 = 0x00;
  uint8_t calculated_crc4 = ayab_instance.crc8(buffer4, 0);
  TEST_ASSERT_EQUAL_HEX8(expected_crc4, calculated_crc4);

  // Test single byte
  uint8_t buffer5[] = {0xFF};
  uint8_t calculated_crc5 = ayab_instance.crc8(buffer5, sizeof(buffer5));
  TEST_ASSERT_NOT_EQUAL(0x00, calculated_crc5);
}

void test_reqStart_valid_checksum() {
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));

  // Valid reqStart packet: start=84, end=116, flags=0x02, CRC=0x5b
  uint8_t buffer[] = {0x01, 0x54, 0x74, 0x02, 0x5b};
  Ayab.receive(buffer, sizeof(buffer));

  // Should transition to Knitting state
  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());
  TEST_ASSERT_EQUAL(84, KnittingProcess.get_start_needle());
  TEST_ASSERT_EQUAL(116, KnittingProcess.get_end_needle());
}

void test_reqStart_invalid_checksum() {
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));

  // Invalid reqStart packet: correct data but wrong CRC (0xFF instead of 0x5b)
  uint8_t buffer[] = {0x01, 0x54, 0x74, 0x02, 0xFF};
  Ayab.receive(buffer, sizeof(buffer));

  // Should NOT transition to Knitting state due to CRC error
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
}

void test_reqStart_insufficient_buffer() {
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));

  // Too short buffer (only 4 bytes, need 5)
  uint8_t buffer[] = {0x01, 0x54, 0x74, 0x02};
  Ayab.receive(buffer, sizeof(buffer));

  // Should NOT transition to Knitting state due to buffer size
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
}

void test_cnfLine_valid_checksum() {
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));

  // Start knitting first
  uint8_t start_buffer[] = {0x01, 0x54, 0x74, 0x02, 0x5b};
  Ayab.receive(start_buffer, sizeof(start_buffer));

  // Valid cnfLine packet with correct CRC
  uint8_t confline_buffer[] = {0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0,
                               0xc7, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x71};
  Ayab.receive(confline_buffer, sizeof(confline_buffer));

  // Pattern buffer should be set (non-NULL)
  TEST_ASSERT_NOT_NULL(KnittingProcess.get_pattern().get_buffer());
}

void test_cnfLine_invalid_checksum() {
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));

  // Start knitting first
  uint8_t start_buffer[] = {0x01, 0x54, 0x74, 0x02, 0x5b};
  Ayab.receive(start_buffer, sizeof(start_buffer));

  // A valid line
  uint8_t valid_line[] = {0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                          0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0,
                          0xc7, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                          0x00, 0x00, 0x00, 0x00, 0x00, 0x71};
  Ayab.receive(valid_line, sizeof(valid_line));
  const uint8_t* line = KnittingProcess.get_pattern().get_buffer();
  TEST_ASSERT_NOT_NULL(line);
  uint8_t line_before[MAX_LINE_BUFFER_LEN];
  memcpy(line_before, line, sizeof(line_before));

  // Other data with a wrong CRC: the current line must not change (issue #62)
  uint8_t bad_line[sizeof(valid_line)];
  memcpy(bad_line, valid_line, sizeof(bad_line));
  bad_line[1] = 0x01;  // line number
  for (size_t i = CNF_LINE_HEADER_LEN; i < sizeof(bad_line) - 1U; i++) {
    bad_line[i] = 0x55;
  }
  bad_line[sizeof(bad_line) - 1U] = Ayab.crc8(bad_line, sizeof(bad_line) - 1U);
  bad_line[sizeof(bad_line) - 1U] ^= 0xFF;
  Ayab.receive(bad_line, sizeof(bad_line));

  TEST_ASSERT_EQUAL_PTR(line, KnittingProcess.get_pattern().get_buffer());
  TEST_ASSERT_EQUAL_MEMORY(line_before, line, sizeof(line_before));
  KnittingProcess.reset();
}

// Build a cnfLine message with data_len bytes of pixel data (byte i = i + 1)
// and its CRC. Returns the message length.
static size_t make_cnf_line(uint8_t* msg, uint8_t data_len) {
  msg[0] = static_cast<uint8_t>(AYAB_API::cnfLine);
  msg[1] = 0x00;  // line number
  msg[2] = 0x00;  // color
  msg[3] = 0x00;  // flags
  for (uint8_t i = 0U; i < data_len; i++) {
    msg[CNF_LINE_HEADER_LEN + i] = i + 1U;
  }
  msg[CNF_LINE_HEADER_LEN + data_len] =
      Ayab.crc8(msg, CNF_LINE_HEADER_LEN + data_len);
  return data_len + CNF_LINE_OVERHEAD_LEN;
}

// Send a reqStart for the needle range: 0 if knitting started, 1 if not.
static uint8_t send_reqStart(uint8_t start_needle, uint8_t end_needle) {
  uint8_t msg[] = {static_cast<uint8_t>(AYAB_API::reqStart), start_needle,
                   end_needle, 0x02, 0x00};
  msg[4] = Ayab.crc8(msg, 4);
  Ayab.receive(msg, sizeof(msg));
  return KnittingProcess.get_knitting_state() == Knitting ? 0 : 1;
}

void test_reqStart_range_of_machine_type() {
  // The needle range must fit in the needle count of the machine type
  const MachineType machine_types[] = {
      MachineType::SK500, MachineType::SK_STANDARD_GAUGE,
      MachineType::SK_FINE_GAUGE, MachineType::SK_MID_GAUGE,
      MachineType::SK_BULKY};
  for (MachineType machine_type : machine_types) {
    uint8_t needles = machine_needle_count(machine_type);
    KnittingProcess.reset();
    KnittingProcess.init(static_cast<uint8_t>(machine_type));
    TEST_ASSERT_EQUAL(1, send_reqStart(0, needles));
    TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
    TEST_ASSERT_EQUAL(0, send_reqStart(0, needles - 1U));
  }
  KnittingProcess.reset();
}

// Init the knitting process and send a reqStart for the needle range.
static void start_needles(MachineType machine_type, uint8_t start_needle,
                          uint8_t end_needle) {
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(machine_type));
  uint8_t msg[] = {static_cast<uint8_t>(AYAB_API::reqStart), start_needle,
                   end_needle, 0x02, 0x00};
  msg[4] = Ayab.crc8(msg, 4);
  Ayab.receive(msg, sizeof(msg));
  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());
}

void test_cnfLine_machine_widths() {
  // ceil(needle count / 8) bytes for each Silver Reed width
  const MachineType machine_types[] = {
      MachineType::SK_BULKY, MachineType::SK_MID_GAUGE,
      MachineType::SK_STANDARD_GAUGE, MachineType::SK_FINE_GAUGE};
  const uint8_t data_lens[] = {14, 19, 25, 32};
  for (uint8_t w = 0U; w < sizeof(data_lens); w++) {
    start_needles(machine_types[w], 0,
                  machine_needle_count(machine_types[w]) - 1U);
    uint8_t msg[MAX_LINE_BUFFER_LEN + CNF_LINE_OVERHEAD_LEN];
    size_t size = make_cnf_line(msg, data_lens[w]);
    Ayab.receive(msg, size);

    const uint8_t* line = KnittingProcess.get_pattern().get_buffer();
    TEST_ASSERT_NOT_NULL_MESSAGE(line, "line of this width not accepted");
    for (uint8_t i = 0U; i < MAX_LINE_BUFFER_LEN; i++) {
      // inverted data, then 0 (not selected) past the data
      uint8_t expected = i < data_lens[w] ? static_cast<uint8_t>(~(i + 1U)) : 0;
      TEST_ASSERT_EQUAL_HEX8(expected, line[i]);
    }
  }
  KnittingProcess.reset();
}

void test_cnfLine_too_long() {
  start_needles(MachineType::SK_STANDARD_GAUGE, 0, 199);
  uint8_t msg[MAX_LINE_BUFFER_LEN + 1U + CNF_LINE_OVERHEAD_LEN];
  size_t size = make_cnf_line(msg, MAX_LINE_BUFFER_LEN + 1U);
  Ayab.receive(msg, size);
  TEST_ASSERT_NULL(KnittingProcess.get_pattern().get_buffer());
  KnittingProcess.reset();
}

void test_cnfLine_without_data() {
  start_needles(MachineType::SK_STANDARD_GAUGE, 0, 0);
  uint8_t msg[CNF_LINE_OVERHEAD_LEN];
  size_t size = make_cnf_line(msg, 0);
  Ayab.receive(msg, size);
  TEST_ASSERT_NULL(KnittingProcess.get_pattern().get_buffer());
  KnittingProcess.reset();
}

void test_cnfLine_too_short_for_range() {
  // 19 bytes (150 needles) cannot hold needle 199
  start_needles(MachineType::SK_STANDARD_GAUGE, 0, 199);
  uint8_t msg[MAX_LINE_BUFFER_LEN + CNF_LINE_OVERHEAD_LEN];
  size_t size = make_cnf_line(msg, 19);
  Ayab.receive(msg, size);
  TEST_ASSERT_NULL(KnittingProcess.get_pattern().get_buffer());
  KnittingProcess.reset();
}

// Stream that gives the bytes of a buffer, to feed PacketSerial in tests.
class BufferStream : public Stream {
 public:
  BufferStream(const uint8_t* data, size_t len) : m_data(data), m_len(len) {}
  int available() override { return static_cast<int>(m_len - m_pos); }
  int read() override { return m_pos < m_len ? m_data[m_pos++] : -1; }
  int peek() override { return m_pos < m_len ? m_data[m_pos] : -1; }
  size_t write(uint8_t) override { return 1; }

 private:
  const uint8_t* m_data;
  size_t m_len;
  size_t m_pos = 0;
};

void test_cnfLine_escaped_through_packet_serial() {
  // A 250-needle line full of SLIP END (0xC0) and ESC (0xDB) bytes doubles in
  // size once encoded: PacketSerial must keep all of it (74 bytes).
  start_needles(MachineType::SK_FINE_GAUGE, 0, 249);
  const uint8_t data_len = MAX_LINE_BUFFER_LEN;
  uint8_t msg[MAX_MSG_LEN];
  msg[0] = static_cast<uint8_t>(AYAB_API::cnfLine);
  msg[1] = SLIP::END;  // line number
  msg[2] = SLIP::ESC;  // color
  msg[3] = 0x00;       // flags
  for (uint8_t i = 0U; i < data_len; i++) {
    msg[CNF_LINE_HEADER_LEN + i] = (i % 2U == 0U) ? SLIP::END : SLIP::ESC;
  }
  msg[CNF_LINE_HEADER_LEN + data_len] =
      Ayab.crc8(msg, CNF_LINE_HEADER_LEN + data_len);

  uint8_t encoded[2U * MAX_MSG_LEN + 2U];
  size_t encoded_len = SLIP::encode(msg, sizeof(msg), encoded);
  encoded[encoded_len++] = SLIP::END;
  // the leading END of SLIP::encode is not stored in the receive buffer
  TEST_ASSERT_GREATER_THAN(64U, encoded_len - 2U);

  BufferStream stream(encoded, encoded_len);
  Ayab.init();  // sets the packet handler, and the USB serial port as stream
  Ayab.set_stream(&stream);
  Ayab.update();
  Ayab.set_stream(&Serial);

  const uint8_t* line = KnittingProcess.get_pattern().get_buffer();
  TEST_ASSERT_NOT_NULL_MESSAGE(line, "escaped line truncated by PacketSerial");
  for (uint8_t i = 0U; i < data_len; i++) {
    // the firmware inverts the data of AYAB
    TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(~msg[CNF_LINE_HEADER_LEN + i]),
                           line[i]);
  }
  KnittingProcess.reset();
}

void test_reqInit_valid() {
  KnittingProcess.reset();

  // Valid reqInit packet
  uint8_t buffer[] = {0x05, 0x04, 0x9e};
  Ayab.receive(buffer, sizeof(buffer));

  // Should transition to WaitingStart
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
}

void test_reqInit_when_not_idle() {
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));

  // Already in WaitingStart state
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());

  // Send reqInit again - should auto-reset and re-initialize
  uint8_t buffer[] = {0x05, 0x04, 0x9e};
  Ayab.receive(buffer, sizeof(buffer));

  // Should successfully reset and transition to WaitingStart again
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
}

void test_reqInit_during_active_knitting() {
  // Simulate user canceling AYAB during active knitting and restarting
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));

  // Start knitting
  uint8_t start_buffer[] = {0x01, 0x54, 0x74, 0x02, 0x5b};
  Ayab.receive(start_buffer, sizeof(start_buffer));
  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());

  // Send a line to ensure we're fully in knitting mode
  uint8_t confline_buffer[] = {0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0,
                               0xc7, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x71};
  Ayab.receive(confline_buffer, sizeof(confline_buffer));

  // Verify we're actively knitting
  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());

  // User closes AYAB (connection drops) and restarts it
  // AYAB sends reqInit when restarted
  uint8_t init_buffer[] = {0x05, 0x04, 0x9e};
  Ayab.receive(init_buffer, sizeof(init_buffer));

  // Should auto-reset from Knitting state and successfully initialize
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());

  // Verify needle range was also reset
  TEST_ASSERT_EQUAL(0, KnittingProcess.get_start_needle());
  TEST_ASSERT_EQUAL(0, KnittingProcess.get_end_needle());
}

// Captures what Ayab sends, to read its replies.
class CaptureStream : public Stream {
 public:
  uint8_t data[64];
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
  void flush() override {}
};

static size_t send_and_get_reply(const uint8_t* buffer, size_t size,
                                 uint8_t* reply, size_t reply_max) {
  /**
   * Send a packet to Ayab and return the length of the decoded SLIP reply
   * written to reply (0 if Ayab sent nothing).
   */
  CaptureStream capture;
  Stream* previous = Ayab.get_stream();
  Ayab.set_stream(&capture);
  Ayab.receive(buffer, size);
  Ayab.set_stream(previous);

  size_t reply_len = 0;
  for (size_t i = 0; i < capture.len && reply_len < reply_max; i++) {
    uint8_t byte = capture.data[i];
    if (byte == SLIP::END) {
      continue;
    }
    if (byte == SLIP::ESC && i + 1 < capture.len) {
      i++;
      byte = capture.data[i] == SLIP::ESC_END ? SLIP::END : SLIP::ESC;
    }
    reply[reply_len++] = byte;
  }
  return reply_len;
}

static uint8_t send_and_get_error(const uint8_t* buffer, size_t size,
                                  AYAB_API expected_reply) {
  /**
   * Send a packet and return the error code of its 2-byte reply (cnfInit or
   * cnfStart).
   */
  uint8_t reply[4];
  size_t reply_len = send_and_get_reply(buffer, size, reply, sizeof(reply));
  TEST_ASSERT_EQUAL(2, reply_len);
  TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(expected_reply), reply[0]);
  return reply[1];
}

static uint8_t send_reqInit_and_get_error(const uint8_t* buffer, size_t size) {
  return send_and_get_error(buffer, size, AYAB_API::cnfInit);
}

void test_reqInit_sk500() {
  KnittingProcess.reset();
  uint8_t buffer[] = {0x05, 0x03, 0x1d};
  TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(InitErrorCode::SUCCESS),
                         send_reqInit_and_get_error(buffer, sizeof(buffer)));
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
  TEST_ASSERT_EQUAL(MachineType::SK500, KnittingProcess.get_machine_type());
}

void test_reqInit_standard_gauge() {
  KnittingProcess.reset();
  uint8_t buffer[] = {0x05, 0x04, 0x9e};
  TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(InitErrorCode::SUCCESS),
                         send_reqInit_and_get_error(buffer, sizeof(buffer)));
  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
  TEST_ASSERT_EQUAL(MachineType::SK_STANDARD_GAUGE,
                    KnittingProcess.get_machine_type());
}

void test_reqInit_other_gauges() {
  const MachineType machine_types[] = {MachineType::SK_FINE_GAUGE,
                                       MachineType::SK_MID_GAUGE,
                                       MachineType::SK_BULKY};
  for (MachineType machine_type : machine_types) {
    KnittingProcess.reset();
    uint8_t buffer[] = {0x05, static_cast<uint8_t>(machine_type), 0x00};
    buffer[2] = Ayab.crc8(buffer, 2);
    TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(InitErrorCode::SUCCESS),
                           send_reqInit_and_get_error(buffer, sizeof(buffer)));
    TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
    TEST_ASSERT_EQUAL(machine_type, KnittingProcess.get_machine_type());
  }
}

void test_machine_needle_count() {
  TEST_ASSERT_EQUAL(200, machine_needle_count(MachineType::SK500));
  TEST_ASSERT_EQUAL(200, machine_needle_count(MachineType::SK_STANDARD_GAUGE));
  TEST_ASSERT_EQUAL(250, machine_needle_count(MachineType::SK_FINE_GAUGE));
  TEST_ASSERT_EQUAL(150, machine_needle_count(MachineType::SK_MID_GAUGE));
  TEST_ASSERT_EQUAL(110, machine_needle_count(MachineType::SK_BULKY));
}

void test_reqInit_brother_machine_accepted_for_now() {
  // ayab-desktop only sends Brother types (0 to 2) for now: they are knitted
  // as standard gauge until it can select a Silver Reed machine (issue #95).
  if (!ACCEPT_BROTHER_MACHINE_TYPES) {
    TEST_IGNORE_MESSAGE("Brother machine types are refused");
  }
  const uint8_t machine_types[] = {0, 1, 2};
  for (uint8_t machine_type : machine_types) {
    KnittingProcess.reset();
    uint8_t buffer[] = {0x05, machine_type, 0x00};
    buffer[2] = Ayab.crc8(buffer, 2);
    TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(InitErrorCode::SUCCESS),
                           send_reqInit_and_get_error(buffer, sizeof(buffer)));
    TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
    TEST_ASSERT_EQUAL(MachineType::SK_STANDARD_GAUGE,
                      KnittingProcess.get_machine_type());
  }
}

void test_reqInit_brother_machine_rejected() {
  // Brother types (0 to 2), once ACCEPT_BROTHER_MACHINE_TYPES is false, and
  // unknown types (8 and more) are refused.
  const uint8_t machine_types[] = {0, 1, 2, 8, 0xFF};
  for (uint8_t machine_type : machine_types) {
    if (ACCEPT_BROTHER_MACHINE_TYPES &&
        machine_type <= LAST_BROTHER_MACHINE_TYPE) {
      continue;
    }
    KnittingProcess.reset();
    uint8_t buffer[] = {0x05, machine_type, 0x00};
    buffer[2] = Ayab.crc8(buffer, 2);
    TEST_ASSERT_EQUAL_HEX8(
        static_cast<uint8_t>(InitErrorCode::INVALID_ARGUMENTS),
        send_reqInit_and_get_error(buffer, sizeof(buffer)));
    TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());
  }
}

void test_reqInit_invalid_machine_stops_knitting() {
  // A rejected reqInit still ends the previous knitting: solenoids off.
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));
  KnittingProcess.start_knitting(50, 100, false, false);
  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());

  uint8_t buffer[] = {0x05, 0x08, 0x00};
  buffer[2] = Ayab.crc8(buffer, 2);
  TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(InitErrorCode::INVALID_ARGUMENTS),
                         send_reqInit_and_get_error(buffer, sizeof(buffer)));
  TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());
  TEST_ASSERT_FALSE(KnittingProcess.is_solenoid_powered());
}

void test_reqInit_bad_crc() {
  KnittingProcess.reset();
  uint8_t buffer[] = {0x05, 0x04, 0x9f};
  TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(InitErrorCode::CHECKSUM_ERROR),
                         send_reqInit_and_get_error(buffer, sizeof(buffer)));
  TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());
}

void test_reqInit_bad_length() {
  KnittingProcess.reset();
  // Old reqInit without machine type, and a message one byte too long
  uint8_t short_buffer[] = {0x05, 0x04};
  TEST_ASSERT_EQUAL_HEX8(
      static_cast<uint8_t>(InitErrorCode::INCORRECT_LENGTH),
      send_reqInit_and_get_error(short_buffer, sizeof(short_buffer)));
  TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());

  uint8_t long_buffer[] = {0x05, 0x04, 0x9e, 0x00};
  TEST_ASSERT_EQUAL_HEX8(
      static_cast<uint8_t>(InitErrorCode::INCORRECT_LENGTH),
      send_reqInit_and_get_error(long_buffer, sizeof(long_buffer)));
  TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());
}

void test_empty_packet_ignored() {
  KnittingProcess.reset();

  // Empty packet should be ignored (as per receive() function line 46-48)
  uint8_t buffer[] = {};
  Ayab.receive(buffer, 0);

  // State should remain Idle
  TEST_ASSERT_EQUAL(Idle, KnittingProcess.get_knitting_state());
}

void test_reqInfo_response() {
  // This test verifies that reqInfo sends a valid cnfInfo response
  // We can't directly capture the serial output in the test, but we can
  // verify the version parsing logic and constants

  // Verify API_VERSION constant
  TEST_ASSERT_EQUAL(6, API_VERSION);

  // Test that version parsing functions work correctly with FIRMWARE_VERSION
  uint8_t major = parse_version_major(FIRMWARE_VERSION);
  uint8_t minor = parse_version_minor(FIRMWARE_VERSION);
  uint8_t patch = parse_version_patch(FIRMWARE_VERSION);

  // Verify parsed values are in valid range (0-255)
  TEST_ASSERT_LESS_OR_EQUAL(255, major);
  TEST_ASSERT_LESS_OR_EQUAL(255, minor);
  TEST_ASSERT_LESS_OR_EQUAL(255, patch);

  // If FIRMWARE_VERSION is a semantic version (contains dots), verify parsing
  const char* version = FIRMWARE_VERSION;
  bool has_dots = false;
  for (const char* p = version; *p; ++p) {
    if (*p == '.') {
      has_dots = true;
      break;
    }
  }

  if (has_dots) {
    // For semantic versions like "1.3.2" or "1.3.2-dirty",
    // at least one version number should be non-zero
    TEST_ASSERT_TRUE(major > 0 || minor > 0 || patch > 0);
  } else {
    // For non-semantic versions like "indev", all should be zero
    TEST_ASSERT_EQUAL(0, major);
    TEST_ASSERT_EQUAL(0, minor);
    TEST_ASSERT_EQUAL(0, patch);
  }

  // Verify reqInfo executes without crashing
  uint8_t buffer[] = {0x03};
  Ayab.receive(buffer, sizeof(buffer));
  // If we get here without crashing, the test passes
}

static uint8_t send_reqStart_and_get_error(uint8_t start_needle,
                                           uint8_t end_needle) {
  uint8_t msg[] = {static_cast<uint8_t>(AYAB_API::reqStart), start_needle,
                   end_needle, 0x02, 0x00};
  msg[4] = Ayab.crc8(msg, 4);
  return send_and_get_error(msg, sizeof(msg), AYAB_API::cnfStart);
}

void test_reqStart_error_codes() {
  // Same values as ayab-firmware (src/ayab/fsm.h)
  KnittingProcess.reset();
  TEST_ASSERT_EQUAL_HEX8(0xEF, send_reqStart_and_get_error(84, 116));

  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));
  TEST_ASSERT_EQUAL_HEX8(0x11, send_reqStart_and_get_error(0, 200));
  TEST_ASSERT_EQUAL_HEX8(0x11, send_reqStart_and_get_error(116, 84));

  uint8_t bad_crc[] = {0x01, 0x54, 0x74, 0x02, 0xFF};
  TEST_ASSERT_EQUAL_HEX8(
      0x04, send_and_get_error(bad_crc, sizeof(bad_crc), AYAB_API::cnfStart));
  uint8_t too_short[] = {0x01, 0x54, 0x74, 0x02};
  TEST_ASSERT_EQUAL_HEX8(0x01, send_and_get_error(too_short, sizeof(too_short),
                                                  AYAB_API::cnfStart));

  TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
  TEST_ASSERT_EQUAL_HEX8(0x00, send_reqStart_and_get_error(84, 116));
  TEST_ASSERT_EQUAL(Knitting, KnittingProcess.get_knitting_state());
  KnittingProcess.reset();
}

void test_unimplemented_commands_ignored() {
  // The test commands are not implemented: no reply, no state change. quitCmd
  // was handled as reqStart (issue #98).
  const AYAB_API commands[] = {AYAB_API::reqTest,     AYAB_API::helpCmd,
                               AYAB_API::sendCmd,     AYAB_API::beepCmd,
                               AYAB_API::autoReadCmd, AYAB_API::autoTestCmd,
                               AYAB_API::quitCmd,     AYAB_API::setAllCmd};
  KnittingProcess.reset();
  KnittingProcess.init(static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE));
  for (AYAB_API command : commands) {
    // Long enough to be taken for a valid reqStart by a wrong handler.
    uint8_t msg[] = {static_cast<uint8_t>(command), 0x54, 0x74, 0x02, 0x00};
    msg[4] = Ayab.crc8(msg, 4);
    uint8_t reply[4];
    TEST_ASSERT_EQUAL(
        0, send_and_get_reply(msg, sizeof(msg), reply, sizeof(reply)));
    TEST_ASSERT_EQUAL(WaitingStart, KnittingProcess.get_knitting_state());
  }
  KnittingProcess.reset();
}

void test_cnfInfo_reply() {
  uint8_t request[] = {static_cast<uint8_t>(AYAB_API::reqInfo)};
  uint8_t reply[32];
  size_t reply_len =
      send_and_get_reply(request, sizeof(request), reply, sizeof(reply));
  TEST_ASSERT_EQUAL(22, reply_len);
  TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(AYAB_API::cnfInfo), reply[0]);
  TEST_ASSERT_EQUAL(API_VERSION, reply[1]);
  TEST_ASSERT_EQUAL(parse_version_major(FIRMWARE_VERSION), reply[2]);
  TEST_ASSERT_EQUAL(parse_version_minor(FIRMWARE_VERSION), reply[3]);
  TEST_ASSERT_EQUAL(parse_version_patch(FIRMWARE_VERSION), reply[4]);
  // The suffix, then zeros up to the last byte. A release build (on a tag)
  // has no suffix: Unity refuses to compare 0 bytes.
  const char* suffix = get_version_suffix(FIRMWARE_VERSION);
  size_t suffix_len = strlen(suffix) < 16U ? strlen(suffix) : 16U;
  if (suffix_len > 0U) {
    TEST_ASSERT_EQUAL_MEMORY(suffix, reply + 5, suffix_len);
  }
  for (size_t i = 5U + suffix_len; i < 22U; i++) {
    TEST_ASSERT_EQUAL_HEX8(0x00, reply[i]);
  }
}

void run_module_ayab_tests() {
  RUN_TEST(test_CRC8_calculation);
  RUN_TEST(test_reqStart_valid_checksum);
  RUN_TEST(test_reqStart_invalid_checksum);
  RUN_TEST(test_reqStart_insufficient_buffer);
  RUN_TEST(test_cnfLine_valid_checksum);
  RUN_TEST(test_cnfLine_invalid_checksum);
  RUN_TEST(test_cnfLine_machine_widths);
  RUN_TEST(test_cnfLine_too_long);
  RUN_TEST(test_cnfLine_without_data);
  RUN_TEST(test_cnfLine_too_short_for_range);
  RUN_TEST(test_cnfLine_escaped_through_packet_serial);
  RUN_TEST(test_reqInit_valid);
  RUN_TEST(test_reqInit_when_not_idle);
  RUN_TEST(test_reqInit_during_active_knitting);
  RUN_TEST(test_reqInit_sk500);
  RUN_TEST(test_reqInit_standard_gauge);
  RUN_TEST(test_reqInit_other_gauges);
  RUN_TEST(test_machine_needle_count);
  RUN_TEST(test_reqStart_range_of_machine_type);
  RUN_TEST(test_reqInit_brother_machine_accepted_for_now);
  RUN_TEST(test_reqInit_brother_machine_rejected);
  RUN_TEST(test_reqInit_invalid_machine_stops_knitting);
  RUN_TEST(test_reqInit_bad_crc);
  RUN_TEST(test_reqInit_bad_length);
  RUN_TEST(test_empty_packet_ignored);
  RUN_TEST(test_reqInfo_response);
  RUN_TEST(test_reqStart_error_codes);
  RUN_TEST(test_unimplemented_commands_ignored);
  RUN_TEST(test_cnfInfo_reply);
}
