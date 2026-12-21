/**
 * @file improv_protocol.cpp
 * @brief Improv Serial packets, see improv_protocol.h.
 */
#include "improv_protocol.h"

namespace improv {

size_t encode_packet(uint8_t type, const uint8_t* data, uint8_t length,
                     uint8_t* packet) {
  memcpy(packet, HEADER, HEADER_LEN);
  packet[HEADER_LEN] = VERSION;
  packet[HEADER_LEN + 1U] = type;
  packet[HEADER_LEN + 2U] = length;
  if (length > 0U) {
    memcpy(packet + HEADER_LEN + 3U, data, length);
  }
  const size_t checksum_index = HEADER_LEN + 3U + length;
  uint8_t checksum = 0;
  for (size_t i = 0; i < checksum_index; i++) {
    checksum += packet[i];
  }
  packet[checksum_index] = checksum;
  return checksum_index + 1U;
}

uint8_t encode_result(uint8_t command, const String* strings, size_t count,
                      uint8_t* data) {
  constexpr size_t DATA_LEN = 255U;
  size_t pos = 2;
  for (size_t i = 0; i < count && pos < DATA_LEN; i++) {
    const size_t room = DATA_LEN - pos - 1U;
    const size_t string_len = strings[i].length();
    const size_t len = string_len < room ? string_len : room;
    data[pos++] = static_cast<uint8_t>(len);
    memcpy(data + pos, strings[i].c_str(), len);
    pos += len;
  }
  data[0] = command;
  data[1] = static_cast<uint8_t>(pos - 2U);
  return static_cast<uint8_t>(pos);
}

bool parse_wifi_settings(const uint8_t* data, uint8_t length, String& ssid,
                         String& password) {
  if (length < 1U) {
    return false;
  }
  const uint8_t ssid_len = data[0];
  if (1U + ssid_len + 1U > length) {
    return false;
  }
  const uint8_t password_len = data[1U + ssid_len];
  if (2U + ssid_len + password_len > length) {
    return false;
  }
  ssid = String(reinterpret_cast<const char*>(data + 1), ssid_len);
  password =
      String(reinterpret_cast<const char*>(data + 2 + ssid_len), password_len);
  return true;
}

}  // namespace improv

using improv::HEADER;
using improv::HEADER_LEN;

ImprovReceiver::Event ImprovReceiver::feed(uint8_t byte, uint32_t now_ms) {
  m_last_byte_ms = now_ms;
  if (m_skip_newline) {  // Improv clients may end a packet with a newline
    m_skip_newline = false;
    if (byte == '\n') {
      return Event::None;
    }
  }

  if (m_packet_len < HEADER_LEN) {
    if (byte == static_cast<uint8_t>(HEADER[m_packet_len])) {
      m_packet[m_packet_len++] = byte;
      return Event::None;
    }
    this->release_packet();
    if (byte == static_cast<uint8_t>(HEADER[0])) {
      m_packet[m_packet_len++] = byte;
    } else {
      this->pass_through(byte);
    }
    return Event::None;
  }

  m_packet[m_packet_len++] = byte;
  if (m_packet_len == HEADER_LEN + 1U && byte != improv::VERSION) {
    this->release_packet();
    return Event::None;
  }
  if (m_packet_len < HEADER_LEN + 3U) {
    return Event::None;  // type and length not received yet
  }
  const size_t total_len = HEADER_LEN + 3U + m_packet[HEADER_LEN + 2U] + 1U;
  if (m_packet_len < total_len) {
    return Event::None;
  }

  uint8_t checksum = 0;
  for (size_t i = 0; i < total_len - 1U; i++) {
    checksum += m_packet[i];
  }
  if (checksum != m_packet[total_len - 1U]) {
    this->release_packet();
    return Event::None;
  }
  m_packet_len = 0;
  m_skip_newline = true;

  const uint8_t type = m_packet[HEADER_LEN + 1U];
  const uint8_t length = m_packet[HEADER_LEN + 2U];
  if (type != improv::TYPE_RPC_COMMAND) {
    return Event::None;  // the other types are sent by the device
  }
  // Command, data length, data.
  if (length < 2U || this->command_length() > length - 2U) {
    return Event::InvalidCommand;
  }
  return Event::Command;
}

void ImprovReceiver::check_timeout(uint32_t now_ms) {
  if (m_packet_len > 0 && now_ms - m_last_byte_ms > improv::PACKET_TIMEOUT_MS) {
    this->release_packet();
  }
}

void ImprovReceiver::pass_through(uint8_t byte) {
  if (m_rx_len == USB_LINK_RX_BUFFER_LEN) {
    return;  // AYAB is not reading (e.g. it uses the WiFi): drop
  }
  m_rx[(m_rx_head + m_rx_len) % USB_LINK_RX_BUFFER_LEN] = byte;
  m_rx_len++;
}

void ImprovReceiver::release_packet() {
  for (size_t i = 0; i < m_packet_len; i++) {
    this->pass_through(m_packet[i]);
  }
  m_packet_len = 0;
}

int ImprovReceiver::peek() const {
  return m_rx_len == 0 ? -1 : m_rx[m_rx_head];
}

int ImprovReceiver::read() {
  if (m_rx_len == 0) {
    return -1;
  }
  const uint8_t byte = m_rx[m_rx_head];
  m_rx_head = (m_rx_head + 1) % USB_LINK_RX_BUFFER_LEN;
  m_rx_len--;
  return byte;
}
