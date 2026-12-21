/**
 * @file improv_protocol.h
 * @brief Improv Serial packets, without I/O.
 *
 * Packet: "IMPROV", version (1), type, data length, data, checksum (the sum
 * of all the previous bytes). See https://www.improv-wifi.com/serial/.
 *
 * ImprovReceiver sorts the bytes received on USB: it takes out the Improv
 * packets and keeps every other byte for AYAB. The encoding functions build
 * the packets the board sends. UsbLink (improv_serial.h) does the I/O and
 * answers the commands. Built in the native tests.
 */
#ifndef IMPROV_PROTOCOL_H_
#define IMPROV_PROTOCOL_H_

#include <Arduino.h>

namespace improv {

constexpr char HEADER[] = "IMPROV";
constexpr size_t HEADER_LEN = 6U;
constexpr uint8_t VERSION = 1U;
// "IMPROV", version, type, length, up to 255 data bytes, checksum.
constexpr size_t MAX_PACKET_LEN = HEADER_LEN + 3U + 255U + 1U;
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

/**
 * Build a packet in packet (MAX_PACKET_LEN bytes), without the newline that
 * may follow it.
 *
 * @return The length of the packet.
 */
size_t encode_packet(uint8_t type, const uint8_t* data, uint8_t length,
                     uint8_t* packet);

/**
 * Build the data of an RPC result in data (255 bytes): the command, the data
 * length, then each string preceded by its length. Strings that do not fit
 * are cut.
 *
 * @return The length of the data.
 */
uint8_t encode_result(uint8_t command, const String* strings, size_t count,
                      uint8_t* data);

/**
 * Read the data of a WiFi settings command: SSID length, SSID, password
 * length, password.
 *
 * @return false if the lengths do not fit in the data.
 */
bool parse_wifi_settings(const uint8_t* data, uint8_t length, String& ssid,
                         String& password);

}  // namespace improv

constexpr size_t USB_LINK_RX_BUFFER_LEN = 512U;

class ImprovReceiver {
 public:
  // What a byte completed.
  enum class Event : uint8_t {
    None,
    Command,         // an RPC command: see command(), command_data()
    InvalidCommand,  // an RPC command whose data length is wrong
  };

  /**
   * Sort one byte received on USB: part of an Improv packet, or for AYAB.
   * Bytes that start like an Improv packet but turn out not to be one (wrong
   * version or checksum) are given to AYAB, so AYAB packets are never lost.
   *
   * @param now_ms millis(), for check_timeout().
   */
  Event feed(uint8_t byte, uint32_t now_ms);

  /**
   * Give to AYAB the bytes of a packet that stopped arriving for
   * PACKET_TIMEOUT_MS.
   */
  void check_timeout(uint32_t now_ms);

  // Command received by the last feed() that returned Command. The data stays
  // valid until the next feed().
  uint8_t command() const { return m_packet[improv::HEADER_LEN + 3U]; }
  const uint8_t* command_data() const {
    return &m_packet[improv::HEADER_LEN + 5U];
  }
  uint8_t command_length() const { return m_packet[improv::HEADER_LEN + 4U]; }

  // Bytes for AYAB, read like a Stream. They are dropped when the buffer is
  // full (AYAB is not reading, e.g. it uses the WiFi).
  int available() const { return static_cast<int>(m_rx_len); }
  int read();
  int peek() const;

 private:
  void pass_through(uint8_t byte);

  /**
   * The bytes held as a possible Improv packet were not one: give them to
   * AYAB.
   */
  void release_packet();

  // Bytes for AYAB (ring buffer).
  uint8_t m_rx[USB_LINK_RX_BUFFER_LEN] = {};
  size_t m_rx_head = 0;
  size_t m_rx_len = 0;

  // Possible Improv packet being received.
  uint8_t m_packet[improv::MAX_PACKET_LEN] = {};
  size_t m_packet_len = 0;
  uint32_t m_last_byte_ms = 0;
  bool m_skip_newline = false;
};

#endif  // IMPROV_PROTOCOL_H_
