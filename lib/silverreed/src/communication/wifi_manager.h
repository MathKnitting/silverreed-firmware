/**
 * @file wifi_manager.h
 * @brief WiFi connection and configuration (ESP32 only).
 *
 * The WiFi network is stored in the NVS flash, so it survives power cuts.
 *
 * - With a stored network, the board joins it (station mode). If the first
 *   connection fails within WIFI_CONNECT_TIMEOUT_MS, it opens its own access
 *   point instead. Once it has been connected, it keeps trying to reconnect.
 * - Without a stored network, or after a failed first connection, the board
 *   opens an open access point named "AYAB-SilverReed-XXXX". Its DNS answers
 *   every name with the board's address, so phones and computers show the
 *   configuration page by themselves (captive portal). If a network is
 *   stored, the board tries it again every WIFI_AP_RETRY_MS while no device
 *   is connected to the access point.
 *
 * In both modes the board serves, on port 80, a configuration page
 * (http://ayab-silverreed.local/ or http://192.168.4.1/ on the access point),
 * the AYAB WebSocket on /ws (wifi_link.h), like ayab-esp32, and the firmware
 * update on /update (ota_update.h). It announces the page and the WebSocket
 * with mDNS. The network can also be set over USB with Improv
 * (improv_serial.h).
 *
 * The network cannot be changed while knitting: writing to the flash and
 * leaving the network would interrupt it.
 *
 * The HTTP server (ESP-IDF esp_http_server) runs in its own task. Its
 * handlers only read shared data under m_mutex or atomics, and leave the
 * changes (storing a network, starting a scan) to update(), in loop().
 */
#ifndef WIFI_MANAGER_H_
#define WIFI_MANAGER_H_

// Not built in the simavr test environment (AVR).
#if defined(ARDUINO_ARCH_ESP32)

#include <Arduino.h>
#include <DNSServer.h>
#include <esp_http_server.h>

#include <atomic>
#include <mutex>

constexpr char WIFI_HOSTNAME[] = "ayab-silverreed";  // ayab-silverreed.local
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 20000U;
constexpr uint32_t WIFI_AP_RETRY_MS = 5U * 60U * 1000U;

enum class WifiState : uint8_t {
  Connecting,   // joining the stored network
  Connected,    // joined the stored network
  AccessPoint,  // own access point open
};

class WifiManager_ {
 public:
  static WifiManager_& get_instance();

  WifiManager_(const WifiManager_&) = delete;
  WifiManager_& operator=(const WifiManager_&) = delete;

  /**
   * Read the stored network and join it, or open the access point if there
   * is none. Does not wait for the connection: see update().
   */
  void init();

  /**
   * Follow the connection, and apply the requests of the configuration
   * page. Called from loop().
   */
  void update();

  bool can_change_network() const;

  /**
   * Store a network in the flash and join it about one second later.
   *
   * @return false if the network is invalid, cannot be stored, or the
   * machine is knitting.
   */
  bool save_and_connect(const String& ssid, const String& password);

  WifiState get_state() const { return m_state; }
  bool is_connect_pending() const { return m_connect_pending; }
  bool last_connect_failed() const { return m_last_connect_failed; }
  String get_ssid() const;

  /**
   * Name of the access point: the prefix and the last two bytes of the access
   * point's MAC address (…:3A:7F gives AYAB-SilverReed-3A7F), so that two
   * boards can be told apart. esp_read_mac() works before the WiFi starts.
   */
  String get_access_point_name() const;

  /**
   * Address of the configuration page, empty while connecting.
   */
  String get_url() const;

  // Network scan, shared by the configuration page and Improv.

  /**
   * Start a network scan in the background. Not possible while joining a
   * network.
   */
  bool start_scan();
  bool is_scanning() const;
  int16_t get_scan_count() const;  // -1 when no result

 private:
  WifiManager_() = default;

  /**
   * Close the access point and join the stored network.
   */
  void start_station();

  /**
   * Stop joining the stored network and open the access point, with a DNS
   * server that sends every name to the board (captive portal).
   */
  void start_access_point();
  void set_state(WifiState state);

  /**
   * Start the configuration page and the AYAB WebSocket, and announce them
   * with mDNS. Called when the first network interface is up; the servers
   * listen on every interface, so this is done once.
   */
  void start_services();

  /**
   * Do what the configuration page asked for, in loop(): storing a network
   * writes to the flash and changes the WiFi mode.
   */
  void apply_requests();
  static bool is_valid_network(const String& ssid, const String& password);

  // HTTP server task.
  static esp_err_t handle_root(httpd_req_t* req);
  static esp_err_t handle_save(httpd_req_t* req);
  static esp_err_t handle_scan(httpd_req_t* req);

  /**
   * Diagnostic counters, as plain text. Read only.
   */
  static esp_err_t handle_status(httpd_req_t* req);

  /**
   * On the access point, send every unknown page to the configuration page,
   * so that the captive portal detection of phones and computers opens it.
   */
  static esp_err_t handle_not_found(httpd_req_t* req, httpd_err_code_t error);
  String status_html(const String& ssid) const;

  // Shared with the HTTP server task. m_mutex guards the strings and the
  // network scan results.
  mutable std::mutex m_mutex;
  String m_ssid;  // stored network, empty if none
  String m_password;
  String m_request_ssid;  // network sent by the configuration page
  String m_request_password;
  std::atomic<bool> m_save_requested{false};
  std::atomic<bool> m_scan_requested{false};
  std::atomic<WifiState> m_state{WifiState::AccessPoint};
  std::atomic<bool> m_last_connect_failed{false};
  std::atomic<bool> m_connect_pending{false};

  // loop() only.
  uint32_t m_state_since_ms = 0;
  bool m_connected_once = false;  // since the network was last changed
  bool m_services_started = false;
  uint32_t m_connect_at_ms = 0;  // delayed switch after the page answered

  httpd_handle_t m_http = nullptr;
  DNSServer m_dns;
  bool m_dns_started = false;
};

extern WifiManager_& WifiManager;

#endif  // ARDUINO_ARCH_ESP32
#endif  // WIFI_MANAGER_H_
