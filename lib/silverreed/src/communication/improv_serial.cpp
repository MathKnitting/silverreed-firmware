/**
 * @file improv_serial.cpp
 * @brief WiFi configuration over USB with Improv Serial, see improv_serial.h.
 */
#include "improv_serial.h"

// Not built in the native tests (env:native).
#if defined(ARDUINO_ARCH_ESP32)

#include <WiFi.h>

#include "version.h"
#include "wifi_manager.h"

using namespace improv;

namespace {
constexpr char FIRMWARE_NAME[] = "AYAB Silver Reed";
constexpr char CHIP_NAME[] = "ESP32-C3";
}  // namespace

UsbLink_& UsbLink = UsbLink_::get_instance();

UsbLink_& UsbLink_::get_instance() {
  static UsbLink_ instance;
  return instance;
}

void UsbLink_::update() {
  while (Serial.available() > 0) {
    const auto byte = static_cast<uint8_t>(Serial.read());
    switch (m_receiver.feed(byte, millis())) {
      case ImprovReceiver::Event::Command:
        this->handle_rpc(m_receiver.command(), m_receiver.command_data(),
                         m_receiver.command_length());
        break;
      case ImprovReceiver::Event::InvalidCommand:
        this->send_error(ERROR_INVALID_RPC);
        break;
      case ImprovReceiver::Event::None:
      default:
        break;
    }
  }
  m_receiver.check_timeout(millis());
  this->follow_provisioning();
  this->follow_scan();
}

void UsbLink_::handle_rpc(uint8_t command, const uint8_t* data,
                          uint8_t length) {
  this->send_error(ERROR_NONE);
  switch (command) {
    case COMMAND_WIFI_SETTINGS: {
      String ssid;
      String password;
      if (!parse_wifi_settings(data, length, ssid, password)) {
        this->send_error(ERROR_INVALID_RPC);
        return;
      }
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
  uint8_t packet[MAX_PACKET_LEN];
  const size_t packet_len = encode_packet(type, data, length, packet);
  Serial.write(packet, packet_len);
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
  uint8_t data[255];
  const uint8_t length = encode_result(command, strings, count, data);
  this->send_packet(TYPE_RPC_RESULT, data, length);
}

void UsbLink_::send_provisioned_result(uint8_t command) {
  const String url[] = {WifiManager.get_url()};
  this->send_result(command, url, 1);
}

int UsbLink_::available() { return m_receiver.available(); }

int UsbLink_::peek() { return m_receiver.peek(); }

int UsbLink_::read() { return m_receiver.read(); }

size_t UsbLink_::write(uint8_t byte) { return Serial.write(byte); }

size_t UsbLink_::write(const uint8_t* buffer, size_t size) {
  return Serial.write(buffer, size);
}

void UsbLink_::flush() { Serial.flush(); }

#endif  // ARDUINO_ARCH_ESP32
