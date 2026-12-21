/**
 * @file ota_update.h
 * @brief Firmware update over WiFi (OTA, ESP32 only).
 *
 * The configuration page of WifiManager (wifi_manager.h) sends the
 * application image (firmware-esp32c3-ota.bin, the firmware.bin of the build)
 * as the raw body of POST /update: either a file chosen by the user, or the
 * latest release, that the browser downloads from the docs site
 * (OTA_MANIFEST_URL). The image is written to the other OTA
 * partition (app0 or app1), checked by ESP-IDF (chip, checksum, SHA-256),
 * then the board restarts on it. The bootloader, the partition table and the
 * NVS (WiFi network) are not touched.
 *
 * Refused while knitting: writing to the flash delays the interrupts. An
 * update in progress is abandoned if knitting starts.
 *
 * Rollback: the bootloader of the Arduino core has
 * CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE. A new image starts in the "pending
 * verify" state; update() marks it valid once the HTTP server runs and the
 * firmware has run OTA_VALIDATE_AFTER_MS. If the board restarts before (a
 * crash in setup(), for example), the bootloader goes back to the previous
 * firmware.
 *
 * The upload handler runs in the HTTP server task; the restart and the
 * validation are done by update(), in loop().
 */
#ifndef OTA_UPDATE_H_
#define OTA_UPDATE_H_

// Not built in the simavr test environment (AVR).
#if defined(ARDUINO_ARCH_ESP32)

#include <Arduino.h>
#include <esp_http_server.h>

#include <atomic>

constexpr char OTA_UPDATE_PATH[] = "/update";
// Manifest of the browser installer, on the docs site (site_url of
// zensical.toml, written by scripts/web_installer.py at each release). The
// configuration page reads it to offer the latest version: the browser
// downloads the image ("ota" entry) and sends it to POST /update. GitHub
// Pages allows it (Access-Control-Allow-Origin: *).
constexpr char OTA_MANIFEST_URL[] =
    "https://mathknitting.github.io/silverreed-firmware/web-installer/"
    "manifest.json";
constexpr uint32_t OTA_VALIDATE_AFTER_MS = 10000U;
// Delay between the answer to the upload and the restart.
constexpr uint32_t OTA_RESTART_DELAY_MS = 1000U;

class OtaUpdate_ {
 public:
  static OtaUpdate_& get_instance();

  OtaUpdate_(const OtaUpdate_&) = delete;
  OtaUpdate_& operator=(const OtaUpdate_&) = delete;

  /**
   * Register POST /update on the HTTP server. Called once, by WifiManager.
   */
  void attach(httpd_handle_t server);

  /**
   * Mark a new firmware valid once it has run long enough, and restart after
   * an update. Called from loop(), by WifiManager.
   */
  void update();

  static bool can_update();
  size_t get_max_size() const;  // size of the partition that receives it
  String status_text() const;   // diagnostic lines, see /status

 private:
  OtaUpdate_() = default;

  /**
   * Cancel the rollback of a firmware installed by OTA: the bootloader keeps
   * it from now on.
   */
  void validate_running_app();

  /**
   * HTTP server task: the body is the application image. It is written to
   * the next OTA partition as it arrives, then checked by ESP-IDF; the board
   * restarts on it about one second after the answer (update()).
   */
  static esp_err_t handle_update(httpd_req_t* req);

  bool m_attached = false;  // loop() only

  // Shared with the HTTP server task.
  std::atomic<bool> m_validated{false};  // running app checked, marked valid
  std::atomic<bool> m_restart_pending{false};
  std::atomic<uint32_t> m_restart_at_ms{0};
};

extern OtaUpdate_& OtaUpdate;

#endif  // ARDUINO_ARCH_ESP32
#endif  // OTA_UPDATE_H_
