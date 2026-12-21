/**
 * @file wifi_link.cpp
 * @brief AYAB protocol over a WebSocket, see wifi_link.h.
 */
#include "wifi_link.h"

// Not built in the simavr test environment (AVR).
#if defined(ARDUINO_ARCH_ESP32)

#include <lwip/sockets.h>

#include "ayab.h"
#include "debug.h"
#include "knitting.h"

namespace {
struct OutgoingFrame {
  httpd_handle_t server;
  int fd;
  size_t len;
  uint8_t data[WIFI_LINK_TX_BUFFER_LEN];
};
}  // namespace

WifiLink_& WifiLink = WifiLink_::get_instance();

WifiLink_& WifiLink_::get_instance() {
  static WifiLink_ instance;
  return instance;
}

void WifiLink_::attach(httpd_handle_t server) {
  /**
   * Register the WebSocket on the HTTP server. Called once, by WifiManager.
   */
  m_server = server;
  if (m_rx == nullptr) {
    m_rx = xStreamBufferCreate(WIFI_LINK_RX_BUFFER_LEN, 1);
  }
  httpd_uri_t uri = {};
  uri.uri = WIFI_LINK_PATH;
  uri.method = HTTP_GET;
  uri.handler = WifiLink_::handle_websocket;
  uri.is_websocket = true;
  httpd_register_uri_handler(server, &uri);
}

esp_err_t WifiLink_::handle_websocket(httpd_req_t* req) {
  /**
   * HTTP server task: a frame from a client (or the handshake, GET, with the
   * ESP-IDF versions that call the handler for it).
   *
   * The client becomes the AYAB client with its first binary frame: the
   * ESP-IDF of the Arduino core used does not call the handler for the
   * handshake. One AYAB client at a time, and none while knitting over USB:
   * a refused client is closed.
   */
  WifiLink_& self = WifiLink_::get_instance();
  const int fd = httpd_req_to_sockfd(req);

  if (req->method == HTTP_GET) {
    return ESP_OK;  // handshake: nothing to do until a binary frame arrives
  }

  static uint8_t payload[WIFI_LINK_RX_BUFFER_LEN];  // server task only
  httpd_ws_frame_t frame = {};
  esp_err_t err = httpd_ws_recv_frame(req, &frame, 0);  // length only
  if (err != ESP_OK) {
    self.m_last_error = err;
    return err;
  }
  if (frame.len == 0) {
    return ESP_OK;
  }
  if (frame.len > sizeof(payload)) {
    return ESP_FAIL;  // far larger than any AYAB message: close
  }
  frame.payload = payload;
  err = httpd_ws_recv_frame(req, &frame, frame.len);
  if (err != ESP_OK) {
    self.m_last_error = err;
    return err;
  }
  self.m_rx_frames++;
  if (frame.type != HTTPD_WS_TYPE_BINARY) {
    self.m_rx_ignored++;
    return ESP_OK;  // text frames (ayab-esp32 JSON API) are not used
  }
  if (fd != self.m_client_fd) {
    if (self.m_client_fd >= 0 ||
        KnittingProcess.get_knitting_state() != KnittingState::Idle) {
      self.m_refused++;
      httpd_sess_trigger_close(req->handle, fd);
      return ESP_OK;
    }
    self.m_handshakes++;
    int nodelay = 1;  // small packets: do not wait to group them
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof(nodelay));
    xStreamBufferReset(self.m_rx);
    self.m_client_fd = fd;
  }
  // A frame that does not fit is dropped whole: AYAB then gets no answer and
  // retries.
  if (xStreamBufferSpacesAvailable(self.m_rx) >= frame.len) {
    xStreamBufferSend(self.m_rx, payload, frame.len, 0);
    self.m_rx_bytes += frame.len;
  } else {
    self.m_rx_dropped++;
  }
  return ESP_OK;
}

void WifiLink_::on_socket_close(httpd_handle_t server, int sockfd) {
  /**
   * HTTP server task: a connection closed (by the client, or by the TCP
   * keep-alive when the client is lost). As a custom close callback, it must
   * close the socket itself.
   */
  WifiLink_& self = WifiLink_::get_instance();
  int expected = sockfd;
  if (self.m_client_fd.compare_exchange_strong(expected, -1)) {
    self.m_client_lost = true;
  }
  close(sockfd);
}

void WifiLink_::update() {
  /**
   * loop(): switch the AYAB communicator between USB and the WebSocket.
   */
  if (m_client_lost.exchange(false) && m_active) {
    m_active = false;
    m_tx_len = 0;
    Ayab.set_stream(m_usb_stream);
    // AYAB cannot send the next lines any more: stop knitting (solenoids
    // off) rather than knit without a pattern. Resuming after a reconnection
    // needs AYAB's help, see issue #82.
    if (KnittingProcess.get_knitting_state() != KnittingState::Idle) {
      KnittingProcess.reset();
    }
  }
  if (m_client_fd >= 0 && !m_active) {
    m_active = true;
    m_peeked = -1;
    m_tx_len = 0;
    m_usb_stream = Ayab.get_stream();
    Ayab.set_stream(this);
  }
  m_ayab_on_link = Ayab.get_stream() == this;
}

String WifiLink_::status_text() const {
  String text;
  text += "client_fd: " + String(m_client_fd.load()) + "\n";
  text += "ayab_on_websocket: " + String(m_ayab_on_link ? "yes" : "no") + "\n";
  text += "clients_accepted: " + String(m_handshakes.load()) + "\n";
  text += "refused: " + String(m_refused.load()) + "\n";
  text += "rx_frames: " + String(m_rx_frames.load()) + "\n";
  text += "rx_bytes: " + String(m_rx_bytes.load()) + "\n";
  text += "rx_ignored: " + String(m_rx_ignored.load()) + "\n";
  text += "rx_dropped: " + String(m_rx_dropped.load()) + "\n";
  text += "rx_buffered: " +
          String(m_rx != nullptr ? xStreamBufferBytesAvailable(m_rx) : 0) +
          "\n";
  text += "tx_queued: " + String(m_tx_queued.load()) + "\n";
  text += "tx_sent: " + String(m_tx_sent.load()) + "\n";
  text += "tx_errors: " + String(m_tx_errors.load()) + "\n";
  text += "last_error: " + String(m_last_error.load()) + "\n";
  text += "knitting_state: " +
          String(static_cast<int>(KnittingProcess.get_knitting_state())) + "\n";
  text += "uptime_s: " + String(millis() / 1000U) + "\n";
  text += "free_heap: " + String(ESP.getFreeHeap()) + "\n";
  return text;
}

int WifiLink_::available() {
  if (m_rx == nullptr) {
    return 0;
  }
  return static_cast<int>(xStreamBufferBytesAvailable(m_rx)) +
         (m_peeked >= 0 ? 1 : 0);
}

int WifiLink_::peek() {
  if (m_peeked < 0) {
    uint8_t byte;
    if (m_rx != nullptr && xStreamBufferReceive(m_rx, &byte, 1, 0) == 1) {
      m_peeked = byte;
    }
  }
  return m_peeked;
}

int WifiLink_::read() {
  const int byte = this->peek();
  m_peeked = -1;
  return byte;
}

size_t WifiLink_::write(uint8_t byte) { return this->write(&byte, 1); }

size_t WifiLink_::write(const uint8_t* buffer, size_t size) {
  /**
   * Collect the bytes of a SLIP packet and send them as one binary frame when
   * the END marker arrives (PacketSerial writes the encoded packet, then the
   * marker). SLIP escapes END inside a packet, so END only ends packets. The
   * encoder also starts each packet with an END: it stays in the buffer and
   * goes out with the packet.
   */
  for (size_t i = 0; i < size; i++) {
    if (m_tx_len == WIFI_LINK_TX_BUFFER_LEN) {
      this->flush();  // should not happen, see WIFI_LINK_TX_BUFFER_LEN
    }
    m_tx[m_tx_len++] = buffer[i];
    if (buffer[i] == SLIP::END && m_tx_len > 1) {
      this->flush();
    }
  }
  return size;
}

void WifiLink_::flush() {
  /**
   * Hand the collected bytes to the HTTP server task, which sends them to the
   * client as one binary frame.
   */
  const int fd = m_client_fd;
  if (m_tx_len > 0 && fd >= 0 && m_server != nullptr) {
    auto* frame = static_cast<OutgoingFrame*>(malloc(sizeof(OutgoingFrame)));
    if (frame != nullptr) {
      frame->server = m_server;
      frame->fd = fd;
      frame->len = m_tx_len;
      memcpy(frame->data, m_tx, m_tx_len);
      const esp_err_t err =
          httpd_queue_work(m_server, WifiLink_::send_frame, frame);
      if (err == ESP_OK) {
        m_tx_queued++;
      } else {
        m_tx_errors++;
        m_last_error = err;
        free(frame);
      }
    }
  }
  m_tx_len = 0;
}

void WifiLink_::send_frame(void* arg) {
  /**
   * HTTP server task: send a frame queued by flush().
   */
  auto* frame = static_cast<OutgoingFrame*>(arg);
  httpd_ws_frame_t ws_frame = {};
  ws_frame.final = true;
  ws_frame.type = HTTPD_WS_TYPE_BINARY;
  ws_frame.payload = frame->data;
  ws_frame.len = frame->len;
  const esp_err_t err =
      httpd_ws_send_frame_async(frame->server, frame->fd, &ws_frame);
  WifiLink_& self = WifiLink_::get_instance();
  if (err == ESP_OK) {
    self.m_tx_sent++;
  } else {
    self.m_tx_errors++;
    self.m_last_error = err;
  }
  free(frame);
}

#endif  // ARDUINO_ARCH_ESP32
