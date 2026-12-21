/**
 * @file wifi_link.h
 * @brief AYAB protocol over a WebSocket (ESP32 only).
 *
 * WifiLink serves a WebSocket on ws://<board>/ws, port 80, on the HTTP server
 * of WifiManager (see wifi_manager.h). Binary frames carry the same
 * SLIP-encoded bytes as the serial port. This is the convention of AYAB 1.1,
 * ayab-webapp and ayab-esp32; the board is announced with mDNS by
 * WifiManager. Text frames (the JSON API of ayab-esp32) are ignored.
 *
 * WifiLink is a Stream: while a WebSocket client is connected, the AYAB
 * communicator reads and writes through it instead of USB, and goes back to
 * USB when the client leaves. One client at a time, and none while the
 * machine knits over USB. A client becomes the AYAB client with its first
 * binary frame.
 *
 * The HTTP server runs in its own task. The WebSocket handler only fills a
 * FreeRTOS stream buffer and sets flags; update(), called from loop(), does
 * the rest. Frames are sent from the server task with httpd_queue_work().
 */
#ifndef WIFI_LINK_H_
#define WIFI_LINK_H_

// Not built in the simavr test environment (AVR).
#if defined(ARDUINO_ARCH_ESP32)

#include <Arduino.h>
#include <esp_http_server.h>
#include <freertos/FreeRTOS.h>
#include <freertos/stream_buffer.h>

#include <atomic>

constexpr char WIFI_LINK_PATH[] = "/ws";
constexpr size_t WIFI_LINK_RX_BUFFER_LEN = 256U;
// Largest SLIP packet sent by the firmware: every byte of a 64-byte message
// escaped, plus the END markers.
constexpr size_t WIFI_LINK_TX_BUFFER_LEN = 2U * 64U + 2U;

class WifiLink_ : public Stream {
 public:
  static WifiLink_& get_instance();

  WifiLink_(const WifiLink_&) = delete;
  WifiLink_& operator=(const WifiLink_&) = delete;

  // Called by WifiManager when it starts the HTTP server.
  void attach(httpd_handle_t server);
  static void on_socket_close(httpd_handle_t server, int sockfd);

  void update();
  bool has_client() const { return m_client_fd >= 0; }
  String status_text() const;  // diagnostic counters, see /status

  // Stream interface, used by PacketSerial.
  int available() override;
  int read() override;
  int peek() override;
  size_t write(uint8_t byte) override;
  size_t write(const uint8_t* buffer, size_t size) override;
  void flush() override;

 private:
  WifiLink_() = default;

  static esp_err_t handle_websocket(httpd_req_t* req);
  static void send_frame(void* arg);

  httpd_handle_t m_server = nullptr;
  StreamBufferHandle_t m_rx = nullptr;  // bytes received from the client
  int m_peeked = -1;                    // byte read by peek(), or -1

  // Shared with the HTTP server task.
  std::atomic<int> m_client_fd{-1};  // client using the AYAB protocol
  std::atomic<bool> m_client_lost{false};

  // Diagnostic counters (/status page).
  std::atomic<uint32_t> m_handshakes{0};  // clients accepted
  std::atomic<uint32_t> m_refused{0};
  std::atomic<uint32_t> m_rx_frames{0};
  std::atomic<uint32_t> m_rx_bytes{0};
  std::atomic<uint32_t> m_rx_ignored{0};
  std::atomic<uint32_t> m_rx_dropped{0};
  std::atomic<uint32_t> m_tx_queued{0};
  std::atomic<uint32_t> m_tx_sent{0};
  std::atomic<uint32_t> m_tx_errors{0};
  std::atomic<int> m_last_error{0};
  std::atomic<bool> m_ayab_on_link{false};

  // loop() side.
  bool m_active = false;           // AYAB reads and writes through this link
  Stream* m_usb_stream = nullptr;  // AYAB stream to restore when it leaves

  // Bytes written by PacketSerial, sent as one frame per SLIP packet.
  uint8_t m_tx[WIFI_LINK_TX_BUFFER_LEN] = {};
  size_t m_tx_len = 0;
};

extern WifiLink_& WifiLink;

#endif  // ARDUINO_ARCH_ESP32
#endif  // WIFI_LINK_H_
