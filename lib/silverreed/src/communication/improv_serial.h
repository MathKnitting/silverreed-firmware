/**
 * @file improv_serial.h
 * @brief WiFi configuration over USB with Improv Serial (ESP32 only).
 *
 * Improv Serial (https://www.improv-wifi.com/serial/) is an open protocol to
 * send WiFi credentials to a device over its serial port. It is used by
 * scripts/wifi_setup.py and by web pages based on ESP Web Tools.
 *
 * The USB port also carries the AYAB protocol. UsbLink sits between the USB
 * serial port and the AYAB communicator: it is the Stream PacketSerial reads,
 * it takes out the Improv packets (they start with the ASCII text "IMPROV"
 * and end with a checksum) and passes every other byte through unchanged.
 * Bytes that start like an Improv packet but turn out not to be one are
 * passed through too, so AYAB packets are never lost.
 */
#ifndef IMPROV_SERIAL_H_
#define IMPROV_SERIAL_H_

// Not built in the simavr test environment (AVR).
#if defined(ARDUINO_ARCH_ESP32)

#include <Arduino.h>

constexpr size_t USB_LINK_RX_BUFFER_LEN = 512U;
// "IMPROV", version, type, length, up to 255 data bytes, checksum.
constexpr size_t IMPROV_MAX_PACKET_LEN = 6U + 3U + 255U + 1U;

class UsbLink_ : public Stream {
 public:
  static UsbLink_& get_instance();

  UsbLink_(const UsbLink_&) = delete;
  UsbLink_& operator=(const UsbLink_&) = delete;

  /**
   * Read the USB port, and follow the Improv requests that take time.
   * Called from loop().
   */
  void update();

  // Stream interface, used by PacketSerial. Writes go straight to USB.
  int available() override;
  int read() override;
  int peek() override;
  size_t write(uint8_t byte) override;
  size_t write(const uint8_t* buffer, size_t size) override;
  void flush() override;

 private:
  UsbLink_() = default;

  /**
   * Sort one byte from USB: part of an Improv packet, or for AYAB.
   */
  void feed(uint8_t byte);
  void pass_through(uint8_t byte);

  /**
   * The bytes held as a possible Improv packet were not one: give them to
   * AYAB.
   */
  void release_packet();
  void handle_packet();
  void handle_rpc(uint8_t command, const uint8_t* data, uint8_t length);

  /**
   * Report the result of a new network once the board joined it, or once it
   * gave up and opened its access point.
   */
  void follow_provisioning();

  /**
   * Send the networks found by a scan: one result per network, then an empty
   * result.
   */
  void follow_scan();

  void send_packet(uint8_t type, const uint8_t* data, uint8_t length);
  void send_state(uint8_t state);
  void send_error(uint8_t error);

  /**
   * Send an RPC result: the command, the data length, then each string
   * preceded by its length. Strings that do not fit in 255 bytes are cut.
   */
  void send_result(uint8_t command, const String* strings, size_t count);
  void send_provisioned_result(uint8_t command);
  uint8_t current_state() const;

  // Bytes for AYAB (ring buffer).
  uint8_t m_rx[USB_LINK_RX_BUFFER_LEN] = {};
  size_t m_rx_head = 0;
  size_t m_rx_len = 0;

  // Possible Improv packet being received.
  uint8_t m_packet[IMPROV_MAX_PACKET_LEN] = {};
  size_t m_packet_len = 0;
  uint32_t m_last_byte_ms = 0;
  bool m_skip_newline = false;

  bool m_provisioning = false;  // waiting for the result of a new network
  uint8_t m_scan_command = 0;   // Improv command waiting for a scan, or 0
};

extern UsbLink_& UsbLink;

#endif  // ARDUINO_ARCH_ESP32
#endif  // IMPROV_SERIAL_H_
