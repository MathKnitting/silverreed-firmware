/**
 * @file ota_update.cpp
 * @brief Firmware update over WiFi, see ota_update.h.
 */
#include "ota_update.h"

// Not built in the simavr test environment (AVR).
#if defined(ARDUINO_ARCH_ESP32)

#include <esp_app_desc.h>
#include <esp_app_format.h>
#include <esp_ota_ops.h>

#include <memory>
#include <new>

#include "knitting.h"
#include "version.h"

/**
 * Hook of the Arduino core: unless it returns true, the core marks a new
 * image valid before setup(), and the bootloader could never go back to the
 * previous firmware. OtaUpdate marks it valid later, see update().
 */
// NOLINTNEXTLINE(readability-identifier-naming): name set by the core
extern "C" bool verifyRollbackLater() { return true; }

namespace {
constexpr size_t CHUNK_LEN = 4096U;
// httpd_req_recv() waits recv_wait_timeout (5 s) each time.
constexpr int RECV_TIMEOUT_RETRIES = 3;
// An application image starts with the image header, the header of the
// first segment, then the application description (esp_app_desc_t).
constexpr size_t APP_DESC_OFFSET =
    sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t);
constexpr size_t IMAGE_CHECK_LEN = APP_DESC_OFFSET + sizeof(uint32_t);

bool recv_exactly(httpd_req_t* req, uint8_t* buffer, size_t len) {
  /**
   * Receive len bytes of the request body.
   *
   * @return false if the client is lost.
   */
  size_t received = 0;
  int timeouts = 0;
  while (received < len) {
    const int n = httpd_req_recv(
        req, reinterpret_cast<char*>(buffer) + received, len - received);
    if (n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts <= RECV_TIMEOUT_RETRIES) {
      continue;
    }
    if (n <= 0) {
      return false;
    }
    timeouts = 0;
    received += n;
  }
  return true;
}

void discard(httpd_req_t* req, uint8_t* buffer, size_t len) {
  /**
   * Read and drop the rest of the body, so that the browser receives the
   * answer instead of a reset connection.
   */
  while (len > 0) {
    const size_t n = len < CHUNK_LEN ? len : CHUNK_LEN;
    if (!recv_exactly(req, buffer, n)) {
      return;
    }
    len -= n;
  }
}

esp_err_t send_text(httpd_req_t* req, const char* status, const char* text) {
  httpd_resp_set_status(req, status);
  httpd_resp_set_type(req, "text/plain");
  const esp_err_t err = httpd_resp_sendstr(req, text);
  httpd_sess_trigger_close(req->handle, httpd_req_to_sockfd(req));
  return err;
}

const char* check_image_start(const uint8_t* data) {
  /**
   * Check the first IMAGE_CHECK_LEN bytes of the file, before writing
   * anything. ESP-IDF checks the whole image at the end (esp_ota_end()).
   *
   * @return nullptr for an application image for this chip, otherwise the
   * reason to refuse it.
   */
  esp_image_header_t header;
  memcpy(&header, data, sizeof(header));
  if (header.magic != ESP_IMAGE_HEADER_MAGIC) {
    return "This file is not an ESP32 firmware.";
  }
  if (header.chip_id != CONFIG_IDF_FIRMWARE_CHIP_ID) {
    return "This firmware is for another chip than the ESP32-C3.";
  }
  uint32_t magic = 0;
  memcpy(&magic, data + APP_DESC_OFFSET, sizeof(magic));
  if (magic != ESP_APP_DESC_MAGIC_WORD) {
    // The whole flash image starts with the bootloader.
    return "This file is not an update: choose firmware-esp32c3-ota.bin, not "
           "firmware-esp32c3.bin.";
  }
  return nullptr;
}
}  // namespace

OtaUpdate_& OtaUpdate = OtaUpdate_::get_instance();

OtaUpdate_& OtaUpdate_::get_instance() {
  static OtaUpdate_ instance;
  return instance;
}

void OtaUpdate_::attach(httpd_handle_t server) {
  /**
   * Register POST /update on the HTTP server. Called once, by WifiManager.
   */
  httpd_uri_t uri = {};
  uri.uri = OTA_UPDATE_PATH;
  uri.method = HTTP_POST;
  uri.handler = OtaUpdate_::handle_update;
  httpd_register_uri_handler(server, &uri);
  m_attached = true;
}

void OtaUpdate_::update() {
  /**
   * Mark a new firmware valid once it has run long enough, and restart after
   * an update. Called from loop(), by WifiManager.
   */
  if (!m_validated && m_attached && millis() >= OTA_VALIDATE_AFTER_MS) {
    this->validate_running_app();
  }
  if (m_restart_pending &&
      static_cast<int32_t>(millis() - m_restart_at_ms) >= 0) {
    esp_restart();
  }
}

void OtaUpdate_::validate_running_app() {
  /**
   * Cancel the rollback of a firmware installed by OTA: the bootloader keeps
   * it from now on.
   */
  if (m_validated.exchange(true)) {
    return;
  }
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) ==
          ESP_OK &&
      state == ESP_OTA_IMG_PENDING_VERIFY) {
    esp_ota_mark_app_valid_cancel_rollback();
  }
}

bool OtaUpdate_::can_update() {
  return KnittingProcess.get_knitting_state() == KnittingState::Idle;
}

size_t OtaUpdate_::get_max_size() const {
  const esp_partition_t* partition = esp_ota_get_next_update_partition(nullptr);
  return partition != nullptr ? partition->size : 0U;
}

String OtaUpdate_::status_text() const {
  const esp_partition_t* running = esp_ota_get_running_partition();
  String text = "firmware_version: " FIRMWARE_VERSION "\n";
  text += "running_partition: ";
  text += running != nullptr ? running->label : "unknown";
  text += "\n";
  return text;
}

esp_err_t OtaUpdate_::handle_update(httpd_req_t* req) {
  /**
   * HTTP server task: the body is the application image. It is written to
   * the next OTA partition as it arrives, then checked by ESP-IDF; the board
   * restarts on it about one second after the answer (update()).
   */
  OtaUpdate_& self = OtaUpdate_::get_instance();
  const size_t len = req->content_len;
  const esp_partition_t* partition = esp_ota_get_next_update_partition(nullptr);
  if (partition == nullptr) {
    return send_text(req, "500 Internal Server Error",
                     "No update partition: install the firmware over USB.");
  }
  if (len > partition->size) {
    return send_text(req, "413 Payload Too Large",
                     "This file is too large for the board.");
  }
  std::unique_ptr<uint8_t[]> buffer(new (std::nothrow) uint8_t[CHUNK_LEN]);
  if (!buffer) {
    return send_text(req, "500 Internal Server Error", "Out of memory.");
  }
  if (len < IMAGE_CHECK_LEN) {
    discard(req, buffer.get(), len);
    return send_text(req, "400 Bad Request",
                     "This file is not an ESP32 firmware.");
  }
  if (self.m_restart_pending) {
    discard(req, buffer.get(), len);
    return send_text(req, "503 Service Unavailable",
                     "The board restarts with the new firmware.");
  }
  if (!can_update()) {
    discard(req, buffer.get(), len);
    return send_text(req, "409 Conflict",
                     "Knitting in progress: the firmware cannot be updated "
                     "now.");
  }

  // The first chunk is checked before anything is written.
  size_t chunk = len < CHUNK_LEN ? len : CHUNK_LEN;
  if (!recv_exactly(req, buffer.get(), chunk)) {
    return ESP_FAIL;
  }
  size_t remaining = len - chunk;
  const char* refused = check_image_start(buffer.get());
  if (refused != nullptr) {
    discard(req, buffer.get(), remaining);
    return send_text(req, "400 Bad Request", refused);
  }

  // ESP-IDF refuses to update a firmware that is still pending verification:
  // it works well enough to receive this one.
  self.validate_running_app();
  esp_ota_handle_t handle = 0;
  // Sequential writes: each sector is erased when it is reached, instead of
  // the whole partition at once.
  esp_err_t err = esp_ota_begin(partition, OTA_WITH_SEQUENTIAL_WRITES, &handle);
  if (err != ESP_OK) {
    discard(req, buffer.get(), remaining);
    return send_text(req, "500 Internal Server Error", esp_err_to_name(err));
  }

  const char* failure = nullptr;
  const char* failure_status = "500 Internal Server Error";
  while (true) {
    err = esp_ota_write(handle, buffer.get(), chunk);
    if (err != ESP_OK) {
      failure = esp_err_to_name(err);
      break;
    }
    if (remaining == 0) {
      break;
    }
    if (!can_update()) {
      failure_status = "409 Conflict";
      failure = "Knitting started: the update was abandoned.";
      break;
    }
    chunk = remaining < CHUNK_LEN ? remaining : CHUNK_LEN;
    if (!recv_exactly(req, buffer.get(), chunk)) {
      esp_ota_abort(handle);
      return ESP_FAIL;  // client lost
    }
    remaining -= chunk;
  }
  if (failure != nullptr) {
    esp_ota_abort(handle);
    discard(req, buffer.get(), remaining);
    return send_text(req, failure_status, failure);
  }

  err = esp_ota_end(handle);  // checks the chip, checksum and SHA-256
  if (err == ESP_OK) {
    err = esp_ota_set_boot_partition(partition);
  }
  if (err == ESP_ERR_OTA_VALIDATE_FAILED) {
    return send_text(req, "400 Bad Request",
                     "The file is damaged or incomplete: download it again.");
  }
  if (err != ESP_OK) {
    return send_text(req, "500 Internal Server Error", esp_err_to_name(err));
  }

  self.m_restart_at_ms = millis() + OTA_RESTART_DELAY_MS;
  self.m_restart_pending = true;
  return send_text(req, "200 OK",
                   "Firmware installed. The board restarts with it.");
}

#endif  // ARDUINO_ARCH_ESP32
