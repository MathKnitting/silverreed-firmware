#include "test_improv.h"

#include <unity.h>

#include <cstring>
#include <string>

#include "communication/improv_protocol.h"

namespace {

using Event = ImprovReceiver::Event;

#define ASSERT_EVENT(expected, actual) \
  TEST_ASSERT_EQUAL(static_cast<int>(expected), static_cast<int>(actual))

// Receiver fed by the tests: a large object, so not on the stack.
ImprovReceiver receiver;

// Feed bytes at now_ms and return the event of the last one.
Event feed_all(const uint8_t* bytes, size_t len, uint32_t now_ms = 0U) {
  Event event = Event::None;
  for (size_t i = 0; i < len; i++) {
    event = receiver.feed(bytes[i], now_ms);
  }
  return event;
}

// RPC command packet: command, data length, data.
size_t make_command(uint8_t command, const uint8_t* data, uint8_t data_len,
                    uint8_t* packet) {
  uint8_t rpc[255];
  rpc[0] = command;
  rpc[1] = data_len;
  if (data_len > 0U) {
    memcpy(rpc + 2, data, data_len);
  }
  return improv::encode_packet(improv::TYPE_RPC_COMMAND, rpc,
                               static_cast<uint8_t>(data_len + 2U), packet);
}

// Bytes given to AYAB since the last call.
size_t read_ayab(uint8_t* bytes, size_t max_len) {
  size_t len = 0;
  while (receiver.available() > 0 && len < max_len) {
    bytes[len++] = static_cast<uint8_t>(receiver.read());
  }
  return len;
}

void reset_receiver() { receiver = ImprovReceiver(); }

}  // namespace

void test_improv_encode_packet() {
  // Current state "ready", as sent by the board: the checksum is the sum of
  // the previous bytes, modulo 256.
  const uint8_t state = improv::STATE_READY;
  uint8_t packet[improv::MAX_PACKET_LEN];
  const size_t len =
      improv::encode_packet(improv::TYPE_CURRENT_STATE, &state, 1U, packet);
  const uint8_t expected[] = {'I',  'M',  'P',  'R',  'O', 'V',
                              0x01, 0x01, 0x01, 0x02, 0xE2};
  TEST_ASSERT_EQUAL(sizeof(expected), len);
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, packet, sizeof(expected));
}

void test_improv_encode_result() {
  const String strings[] = {"AYAB", "1.2.3"};
  uint8_t data[255];
  const uint8_t len =
      improv::encode_result(improv::COMMAND_GET_INFO, strings, 2, data);
  const uint8_t expected[] = {improv::COMMAND_GET_INFO,
                              11,
                              4,
                              'A',
                              'Y',
                              'A',
                              'B',
                              5,
                              '1',
                              '.',
                              '2',
                              '.',
                              '3'};
  TEST_ASSERT_EQUAL(sizeof(expected), len);
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, data, sizeof(expected));

  // No string: the end of a scan.
  TEST_ASSERT_EQUAL(
      2, improv::encode_result(improv::COMMAND_SCAN, nullptr, 0, data));
  TEST_ASSERT_EQUAL(0, data[1]);
}

void test_improv_encode_result_cut() {
  // A string longer than the data is cut, so that the result fits in 255
  // bytes; the strings after it are left out.
  const std::string long_text(300, 'x');
  const String strings[] = {String(long_text.c_str()), "lost"};
  uint8_t data[255];
  const uint8_t len =
      improv::encode_result(improv::COMMAND_SCAN, strings, 2, data);
  TEST_ASSERT_EQUAL(255, len);
  TEST_ASSERT_EQUAL(253, data[1]);
  TEST_ASSERT_EQUAL(252, data[2]);
}

void test_improv_parse_wifi_settings() {
  const uint8_t data[] = {4,   'h', 'o', 'm', 'e', 8,   'p',
                          'a', 's', 's', 'w', 'o', 'r', 'd'};
  String ssid;
  String password;
  TEST_ASSERT_TRUE(
      improv::parse_wifi_settings(data, sizeof(data), ssid, password));
  TEST_ASSERT_EQUAL_STRING("home", ssid.c_str());
  TEST_ASSERT_EQUAL_STRING("password", password.c_str());

  // Open network: empty password.
  const uint8_t open[] = {4, 'h', 'o', 'm', 'e', 0};
  TEST_ASSERT_TRUE(
      improv::parse_wifi_settings(open, sizeof(open), ssid, password));
  TEST_ASSERT_EQUAL_STRING("home", ssid.c_str());
  TEST_ASSERT_EQUAL_STRING("", password.c_str());
}

void test_improv_parse_wifi_settings_invalid() {
  String ssid;
  String password;
  const uint8_t data[] = {4, 'h', 'o', 'm', 'e', 8, 'p', 'a', 's', 's'};
  // No data.
  TEST_ASSERT_FALSE(improv::parse_wifi_settings(data, 0, ssid, password));
  // SSID longer than the data.
  const uint8_t ssid_too_long[] = {20, 'h', 'o', 'm', 'e'};
  TEST_ASSERT_FALSE(improv::parse_wifi_settings(
      ssid_too_long, sizeof(ssid_too_long), ssid, password));
  // No password length.
  TEST_ASSERT_FALSE(improv::parse_wifi_settings(data, 5, ssid, password));
  // Password longer than the data.
  TEST_ASSERT_FALSE(
      improv::parse_wifi_settings(data, sizeof(data), ssid, password));
}

void test_improv_ayab_bytes_pass_through() {
  reset_receiver();
  // A SLIP-encoded reqInfo: not an Improv packet.
  const uint8_t ayab[] = {0xC0, 0x03, 0xC0};
  ASSERT_EVENT(Event::None, feed_all(ayab, sizeof(ayab)));
  TEST_ASSERT_EQUAL(3, receiver.available());
  TEST_ASSERT_EQUAL(0xC0, receiver.peek());
  uint8_t out[16];
  TEST_ASSERT_EQUAL(3U, read_ayab(out, sizeof(out)));
  TEST_ASSERT_EQUAL_HEX8_ARRAY(ayab, out, sizeof(ayab));
  TEST_ASSERT_EQUAL(-1, receiver.read());
  TEST_ASSERT_EQUAL(-1, receiver.peek());
}

void test_improv_command_received() {
  reset_receiver();
  uint8_t packet[improv::MAX_PACKET_LEN];
  const uint8_t data[] = {4, 'h', 'o', 'm', 'e', 0};
  const size_t len =
      make_command(improv::COMMAND_WIFI_SETTINGS, data, sizeof(data), packet);

  // Nothing before the last byte, and nothing for AYAB.
  ASSERT_EVENT(Event::None, feed_all(packet, len - 1U));
  ASSERT_EVENT(Event::Command, receiver.feed(packet[len - 1U], 0U));
  TEST_ASSERT_EQUAL(0, receiver.available());
  TEST_ASSERT_EQUAL(improv::COMMAND_WIFI_SETTINGS, receiver.command());
  TEST_ASSERT_EQUAL(sizeof(data), receiver.command_length());
  TEST_ASSERT_EQUAL_HEX8_ARRAY(data, receiver.command_data(), sizeof(data));
}

void test_improv_newline_after_packet() {
  // The newline that may end a packet is dropped; the next one is for AYAB.
  reset_receiver();
  uint8_t packet[improv::MAX_PACKET_LEN];
  const size_t len =
      make_command(improv::COMMAND_GET_STATE, nullptr, 0, packet);
  ASSERT_EVENT(Event::Command, feed_all(packet, len));
  receiver.feed('\n', 0U);
  TEST_ASSERT_EQUAL(0, receiver.available());
  receiver.feed('\n', 0U);
  TEST_ASSERT_EQUAL(1, receiver.available());
  TEST_ASSERT_EQUAL('\n', receiver.read());
}

void test_improv_packets_in_a_row() {
  reset_receiver();
  uint8_t packet[improv::MAX_PACKET_LEN];
  const size_t len = make_command(improv::COMMAND_GET_INFO, nullptr, 0, packet);
  ASSERT_EVENT(Event::Command, feed_all(packet, len));
  ASSERT_EVENT(Event::Command, feed_all(packet, len));
  TEST_ASSERT_EQUAL(improv::COMMAND_GET_INFO, receiver.command());
  TEST_ASSERT_EQUAL(0, receiver.available());
}

void test_improv_bad_checksum_given_to_ayab() {
  reset_receiver();
  uint8_t packet[improv::MAX_PACKET_LEN];
  const size_t len = make_command(improv::COMMAND_GET_INFO, nullptr, 0, packet);
  packet[len - 1U]++;
  ASSERT_EVENT(Event::None, feed_all(packet, len));
  uint8_t out[improv::MAX_PACKET_LEN];
  TEST_ASSERT_EQUAL(len, read_ayab(out, sizeof(out)));
  TEST_ASSERT_EQUAL_HEX8_ARRAY(packet, out, len);
}

void test_improv_bad_version_given_to_ayab() {
  reset_receiver();
  const uint8_t bytes[] = {'I', 'M', 'P', 'R', 'O', 'V', 0x02};
  ASSERT_EVENT(Event::None, feed_all(bytes, sizeof(bytes)));
  uint8_t out[16];
  TEST_ASSERT_EQUAL(sizeof(bytes), read_ayab(out, sizeof(out)));
  TEST_ASSERT_EQUAL_HEX8_ARRAY(bytes, out, sizeof(bytes));
}

void test_improv_partial_header_given_to_ayab() {
  reset_receiver();
  // "IMP" then a byte that does not continue the header: all for AYAB, in
  // order.
  const uint8_t bytes[] = {'I', 'M', 'P', 0xC0};
  feed_all(bytes, sizeof(bytes));
  uint8_t out[16];
  TEST_ASSERT_EQUAL(sizeof(bytes), read_ayab(out, sizeof(out)));
  TEST_ASSERT_EQUAL_HEX8_ARRAY(bytes, out, sizeof(bytes));

  // "II": the second 'I' may start a packet, the first one is for AYAB.
  uint8_t packet[improv::MAX_PACKET_LEN];
  packet[0] = 'I';
  const size_t len =
      make_command(improv::COMMAND_GET_STATE, nullptr, 0, packet + 1);
  ASSERT_EVENT(Event::Command, feed_all(packet, len + 1U));
  TEST_ASSERT_EQUAL(1U, read_ayab(out, sizeof(out)));
  TEST_ASSERT_EQUAL('I', out[0]);
}

void test_improv_timeout() {
  reset_receiver();
  const uint8_t bytes[] = {'I', 'M', 'P'};
  feed_all(bytes, sizeof(bytes), 1000U);
  receiver.check_timeout(1000U + improv::PACKET_TIMEOUT_MS);
  TEST_ASSERT_EQUAL(0, receiver.available());
  receiver.check_timeout(1000U + improv::PACKET_TIMEOUT_MS + 1U);
  uint8_t out[16];
  TEST_ASSERT_EQUAL(sizeof(bytes), read_ayab(out, sizeof(out)));
  TEST_ASSERT_EQUAL_HEX8_ARRAY(bytes, out, sizeof(bytes));
  // Nothing held: nothing more to give.
  receiver.check_timeout(5000U);
  TEST_ASSERT_EQUAL(0, receiver.available());
}

void test_improv_other_types_ignored() {
  // The current state, error and result types are sent by the board: one
  // received is dropped, not given to AYAB.
  reset_receiver();
  const uint8_t state = improv::STATE_READY;
  uint8_t packet[improv::MAX_PACKET_LEN];
  const size_t len =
      improv::encode_packet(improv::TYPE_CURRENT_STATE, &state, 1U, packet);
  ASSERT_EVENT(Event::None, feed_all(packet, len));
  TEST_ASSERT_EQUAL(0, receiver.available());
}

void test_improv_invalid_command() {
  reset_receiver();
  uint8_t packet[improv::MAX_PACKET_LEN];
  // Only the command byte, no data length.
  const uint8_t short_rpc[] = {improv::COMMAND_GET_INFO};
  size_t len = improv::encode_packet(improv::TYPE_RPC_COMMAND, short_rpc,
                                     sizeof(short_rpc), packet);
  ASSERT_EVENT(Event::InvalidCommand, feed_all(packet, len));

  // Data length larger than the packet.
  const uint8_t long_rpc[] = {improv::COMMAND_WIFI_SETTINGS, 5, 1, 'a'};
  len = improv::encode_packet(improv::TYPE_RPC_COMMAND, long_rpc,
                              sizeof(long_rpc), packet);
  receiver.feed('\n', 0U);
  ASSERT_EVENT(Event::InvalidCommand, feed_all(packet, len));
  TEST_ASSERT_EQUAL(0, receiver.available());
}

void test_improv_ayab_buffer_full() {
  // When AYAB does not read, the bytes beyond the buffer are dropped.
  reset_receiver();
  for (size_t i = 0; i < USB_LINK_RX_BUFFER_LEN + 10U; i++) {
    receiver.feed(static_cast<uint8_t>(i), 0U);
  }
  TEST_ASSERT_EQUAL(USB_LINK_RX_BUFFER_LEN, receiver.available());
  TEST_ASSERT_EQUAL(0x00, receiver.read());
  // Room for one byte again, kept after the others (ring buffer).
  receiver.feed(0xAB, 0U);
  uint8_t out[USB_LINK_RX_BUFFER_LEN];
  TEST_ASSERT_EQUAL(USB_LINK_RX_BUFFER_LEN, read_ayab(out, sizeof(out)));
  TEST_ASSERT_EQUAL(0x01, out[0]);
  TEST_ASSERT_EQUAL(0xAB, out[USB_LINK_RX_BUFFER_LEN - 1U]);
}

void run_module_improv_tests() {
  RUN_TEST(test_improv_encode_packet);
  RUN_TEST(test_improv_encode_result);
  RUN_TEST(test_improv_encode_result_cut);
  RUN_TEST(test_improv_parse_wifi_settings);
  RUN_TEST(test_improv_parse_wifi_settings_invalid);
  RUN_TEST(test_improv_ayab_bytes_pass_through);
  RUN_TEST(test_improv_command_received);
  RUN_TEST(test_improv_newline_after_packet);
  RUN_TEST(test_improv_packets_in_a_row);
  RUN_TEST(test_improv_bad_checksum_given_to_ayab);
  RUN_TEST(test_improv_bad_version_given_to_ayab);
  RUN_TEST(test_improv_partial_header_given_to_ayab);
  RUN_TEST(test_improv_timeout);
  RUN_TEST(test_improv_other_types_ignored);
  RUN_TEST(test_improv_invalid_command);
  RUN_TEST(test_improv_ayab_buffer_full);
}
