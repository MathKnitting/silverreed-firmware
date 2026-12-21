/**
 * @file improv_serial.cpp
 * @brief WiFi configuration over USB with Improv Serial, see improv_serial.h.
 */
#include "improv_serial.h"

// Not built in the simavr test environment (AVR).
#if defined(ARDUINO_ARCH_ESP32)

#include <WiFi.h>

#include "version.h"
#include "wifi_manager.h"

namespace {
constexpr char HEADER[] = "IMPROV";
constexpr size_t HEADER_LEN = 6U;
constexpr uint8_t VERSION = 1U;
// A packet that stops arriving for this long is not an Improv packet: its
// bytes are passed to AYAB.
constexpr uint32_t PACKET_TIMEOUT_MS = 100U;

// Packet types
constexpr uint8_t TYPE_CURRENT_STATE = 0x01;
constexpr uint8_t TYPE_ERROR_STATE = 0x02;
constexpr uint8_t TYPE_RPC_COMMAND = 0x03;
constexpr uint8_t TYPE_RPC_RESULT = 0x04;

// Current states
constexpr uint8_t STATE_STOPPED = 0x00;  // knitting: the network is locked
constexpr uint8_t STATE_READY = 0x02;
constexpr uint8_t STATE_PROVISIONING = 0x03;
constexpr uint8_t STATE_PROVISIONED = 0x04;

// Error states
constexpr uint8_t ERROR_NONE = 0x00;
constexpr uint8_t ERROR_INVALID_RPC = 0x01;
constexpr uint8_t ERROR_UNKNOWN_RPC = 0x02;
constexpr uint8_t ERROR_UNABLE_TO_CONNECT = 0x03;
constexpr uint8_t ERROR_UNKNOWN = 0xFF;

// RPC commands
constexpr uint8_t COMMAND_WIFI_SETTINGS = 0x01;
constexpr uint8_t COMMAND_GET_STATE = 0x02;
constexpr uint8_t COMMAND_GET_INFO = 0x03;
constexpr uint8_t COMMAND_SCAN = 0x04;

constexpr char FIRMWARE_NAME[] = "AYAB Silver Reed";
constexpr char CHIP_NAME[] = "ESP32-C3";
}  // namespace

UsbLink_& UsbLink = UsbLink_::get_instance();

UsbLink_& UsbLink_::get_instance() {
  static UsbLink_ instance;
  return instance;
}

void UsbLink_::update() {
  /**
   * Read the USB port, and follow the Improv requests that take time.
   * Called from loop().
   */
  while (Serial.available() > 0) {
    this->feed(static_cast<uint8_t>(Serial.read()));
  }
  if (m_packet_len > 0 && millis() - m_last_byte_ms > PACKET_TIMEOUT_MS) {
    this->release_packet();
  }
  this->follow_provisioning();
  this->follow_scan();
}

void UsbLink_::feed(uint8_t byte) {
  /**
   * Sort one byte from USB: part of an Improv packet, or for AYAB.
   */
  m_last_byte_ms = millis();
  if (m_skip_newline) {  // Improv clients may end a packet with a newline
    m_skip_newline = false;
    if (byte == '\n') {
      return;
    }
  }

  if (m_packet_len < HEADER_LEN) {
    if (byte == static_cast<uint8_t>(HEADER[m_packet_len])) {
      m_packet[m_packet_len++] = byte;
      return;
    }
    this->release_packet();
    if (byte == static_cast<uint8_t>(HEADER[0])) {
      m_packet[m_packet_len++] = byte;
    } else {
      this->pass_through(byte);
    }
    return;
  }

  m_packet[m_packet_len++] = byte;
  if (m_packet_len == HEADER_LEN + 1U && byte != VERSION) {
    this->release_packet();
    return;
  }
  if (m_packet_len < HEADER_LEN + 3U) {
    return;  // type and length not received yet
  }
  const size_t total_len = HEADER_LEN + 3U + m_packet[HEADER_LEN + 2U] + 1U;
  if (m_packet_len < total_len) {
    return;
  }

  uint8_t checksum = 0;
  for (size_t i = 0; i < total_len - 1U; i++) {
    checksum += m_packet[i];
  }
  if (checksum != m_packet[total_len - 1U]) {
    this->release_packet();
    return;
  }
  this->handle_packet();
  m_packet_len = 0;
  m_skip_newline = true;
}

void UsbLink_::pass_through(uint8_t byte) {
  if (m_rx_len == USB_LINK_RX_BUFFER_LEN) {
    return;  // AYAB is not reading (e.g. it uses the WiFi): drop
  }
  m_rx[(m_rx_head + m_rx_len) % USB_LINK_RX_BUFFER_LEN] = byte;
  m_rx_len++;
}

void UsbLink_::release_packet() {
  /**
   * The bytes held as a possible Improv packet were not one: give them to
   * AYAB.
   */
  for (size_t i = 0; i < m_packet_len; i++) {
    this->pass_through(m_packet[i]);
  }
  m_packet_len = 0;
}

void UsbLink_::handle_packet() {
  const uint8_t type = m_packet[HEADER_LEN + 1U];
  const uint8_t length = m_packet[HEADER_LEN + 2U];
  const uint8_t* data = &m_packet[HEADER_LEN + 3U];
  if (type != TYPE_RPC_COMMAND) {
    return;  // the other types are sent by the device
  }
  if (length < 2U || data[1] > length - 2U) {
    this->send_error(ERROR_INVALID_RPC);
    return;
  }
  this->handle_rpc(data[0], data + 2, data[1]);
}

void UsbLink_::handle_rpc(uint8_t command, const uint8_t* data,
                          uint8_t length) {
  this->send_error(ERROR_NONE);
  switch (command) {
    case COMMAND_WIFI_SETTINGS: {
      // SSID length, SSID, password length, password
      if (length < 1U) {
        this->send_error(ERROR_INVALID_RPC);
        return;
      }
      const uint8_t ssid_len = data[0];
      if (1U + ssid_len + 1U > length) {
        this->send_error(ERROR_INVALID_RPC);
        return;
      }
      const uint8_t password_len = data[1U + ssid_len];
      if (2U + ssid_len + password_len > length) {
        this->send_error(ERROR_INVALID_RPC);
        return;
      }
      const String ssid(reinterpret_cast<const char*>(data + 1), ssid_len);
      const String password(reinterpret_cast<const char*>(data + 2 + ssid_len),
                            password_len);
      if (!WifiManager.save_and_connect(ssid, password)) {
        // Invalid network, or knitting in progress.
        this->send_error(ERROR_UNKNOWN);
        return;
      }
      m_provisioning = true;
      this->send_state(STATE_PROVISIONING);
      break;
    }

    case COMMAND_GET_STATE: {
      const uint8_t state = this->current_state();
      this->send_state(state);
      if (state == STATE_PROVISIONED) {
        this->send_provisioned_result(COMMAND_GET_STATE);
      }
      break;
    }

    case COMMAND_GET_INFO: {
      const String info[] = {FIRMWARE_NAME, FIRMWARE_VERSION, CHIP_NAME,
                             WIFI_HOSTNAME};
      this->send_result(COMMAND_GET_INFO, info, 4);
      break;
    }

    case COMMAND_SCAN:
      if (WifiManager.start_scan()) {
        m_scan_command = COMMAND_SCAN;  // answered by follow_scan()
      } else {
        this->send_result(COMMAND_SCAN, nullptr, 0);  // no network
      }
      break;

    default:
      this->send_error(ERROR_UNKNOWN_RPC);
      break;
  }
}

uint8_t UsbLink_::current_state() const {
  if (m_provisioning || WifiManager.is_connect_pending()) {
    return STATE_PROVISIONING;
  }
  if (WifiManager.get_state() == WifiState::Connected) {
    return STATE_PROVISIONED;
  }
  if (!WifiManager.can_change_network()) {
    return STATE_STOPPED;
  }
  return STATE_READY;
}

void UsbLink_::follow_provisioning() {
  /**
   * Report the result of a new network once the board joined it, or once it
   * gave up and opened its access point.
   */
  if (!m_provisioning || WifiManager.is_connect_pending()) {
    return;
  }
  if (WifiManager.get_state() == WifiState::Connected) {
    m_provisioning = false;
    this->send_state(STATE_PROVISIONED);
    this->send_provisioned_result(COMMAND_WIFI_SETTINGS);
  } else if (WifiManager.get_state() == WifiState::AccessPoint &&
             WifiManager.last_connect_failed()) {
    m_provisioning = false;
    this->send_error(ERROR_UNABLE_TO_CONNECT);
    this->send_state(STATE_READY);
  }
}

void UsbLink_::follow_scan() {
  /**
   * Send the networks found by a scan: one result per network, then an empty
   * result.
   */
  if (m_scan_command == 0U || WifiManager.is_scanning()) {
    return;
  }
  const int16_t count = WifiManager.get_scan_count();
  for (int16_t i = 0; i < count; i++) {
    if (WiFi.SSID(i).isEmpty()) {
      continue;  // hidden network
    }
    const String network[] = {
        WiFi.SSID(i), String(WiFi.RSSI(i)),
        WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "NO" : "YES"};
    this->send_result(m_scan_command, network, 3);
  }
  this->send_result(m_scan_command, nullptr, 0);
  m_scan_command = 0;
}

void UsbLink_::send_packet(uint8_t type, const uint8_t* data, uint8_t length) {
  uint8_t packet[IMPROV_MAX_PACKET_LEN];
  memcpy(packet, HEADER, HEADER_LEN);
  packet[HEADER_LEN] = VERSION;
  packet[HEADER_LEN + 1U] = type;
  packet[HEADER_LEN + 2U] = length;
  memcpy(packet + HEADER_LEN + 3U, data, length);
  const size_t checksum_index = HEADER_LEN + 3U + length;
  uint8_t checksum = 0;
  for (size_t i = 0; i < checksum_index; i++) {
    checksum += packet[i];
  }
  packet[checksum_index] = checksum;
  Serial.write(packet, checksum_index + 1U);
  Serial.write('\n');
}

void UsbLink_::send_state(uint8_t state) {
  this->send_packet(TYPE_CURRENT_STATE, &state, 1);
}

void UsbLink_::send_error(uint8_t error) {
  this->send_packet(TYPE_ERROR_STATE, &error, 1);
}

void UsbLink_::send_result(uint8_t command, const String* strings,
                           size_t count) {
  /**
   * Send an RPC result: the command, the data length, then each string
   * preceded by its length. Strings that do not fit in 255 bytes are cut.
   */
  uint8_t data[255];
  size_t pos = 2;
  for (size_t i = 0; i < count && pos < sizeof(data); i++) {
    const size_t room = sizeof(data) - pos - 1U;
    const size_t len = min(static_cast<size_t>(strings[i].length()), room);
    data[pos++] = static_cast<uint8_t>(len);
    memcpy(data + pos, strings[i].c_str(), len);
    pos += len;
  }
  data[0] = command;
  data[1] = static_cast<uint8_t>(pos - 2U);
  this->send_packet(TYPE_RPC_RESULT, data, static_cast<uint8_t>(pos));
}

void UsbLink_::send_provisioned_result(uint8_t command) {
  const String url[] = {WifiManager.get_url()};
  this->send_result(command, url, 1);
}

int UsbLink_::available() { return static_cast<int>(m_rx_len); }

int UsbLink_::peek() { return m_rx_len == 0 ? -1 : m_rx[m_rx_head]; }

int UsbLink_::read() {
  if (m_rx_len == 0) {
    return -1;
  }
  uint8_t byte = m_rx[m_rx_head];
  m_rx_head = (m_rx_head + 1) % USB_LINK_RX_BUFFER_LEN;
  m_rx_len--;
  return byte;
}

size_t UsbLink_::write(uint8_t byte) { return Serial.write(byte); }

size_t UsbLink_::write(const uint8_t* buffer, size_t size) {
  return Serial.write(buffer, size);
}

void UsbLink_::flush() { Serial.flush(); }

#endif  // ARDUINO_ARCH_ESP32
