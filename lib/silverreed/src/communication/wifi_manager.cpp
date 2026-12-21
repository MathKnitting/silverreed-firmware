/**
 * @file wifi_manager.cpp
 * @brief WiFi connection and configuration, see wifi_manager.h.
 */
#include "wifi_manager.h"

// Not built in the simavr test environment (AVR).
#if defined(ARDUINO_ARCH_ESP32)

#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_mac.h>

#include "knitting.h"
#include "ota_update.h"
#include "version.h"
#include "wifi_link.h"

namespace {
// Where the WiFi network is stored in the NVS flash.
constexpr char NVS_NAMESPACE[] = "ayab-wifi";
constexpr char NVS_KEY_SSID[] = "ssid";
constexpr char NVS_KEY_PASSWORD[] = "password";

constexpr char ACCESS_POINT_PREFIX[] = "AYAB-SilverReed-";
constexpr char BOARD_ID[] = "SilverReedESP32C3";
constexpr uint16_t HTTP_PORT = 80U;
constexpr uint16_t DNS_PORT = 53U;
// TCP keep-alive on every connection: a WebSocket client lost with the WiFi
// is closed after about 5 + 2 x 3 = 11 s without answer.
constexpr int KEEP_ALIVE_IDLE_S = 5;
constexpr int KEEP_ALIVE_INTERVAL_S = 3;
constexpr int KEEP_ALIVE_COUNT = 2;
constexpr size_t FORM_MAX_LEN = 512U;
constexpr size_t FORM_VALUE_MAX_LEN = 200U;  // 63 characters, URL-encoded
// Delay between saving a network and leaving the current one, so that the
// configuration page can still send its answer.
constexpr uint32_t SWITCH_DELAY_MS = 1000U;

constexpr size_t SSID_MAX_LEN = 32U;
constexpr size_t PASSWORD_MIN_LEN = 8U;  // WPA2; 0 for an open network
constexpr size_t PASSWORD_MAX_LEN = 63U;

String html_escape(const String& text) {
  /**
   * Escape text for HTML content and attribute values: network names come
   * from the neighbourhood and must not inject markup.
   */
  String escaped;
  escaped.reserve(text.length());
  for (char c : text) {
    switch (c) {
      case '&':
        escaped += F("&amp;");
        break;
      case '<':
        escaped += F("&lt;");
        break;
      case '>':
        escaped += F("&gt;");
        break;
      case '"':
        escaped += F("&quot;");
        break;
      case '\'':
        escaped += F("&#39;");
        break;
      default:
        escaped += c;
    }
  }
  return escaped;
}

String url_decode(const char* text) {
  /**
   * Decode a value of an application/x-www-form-urlencoded form.
   */
  String decoded;
  for (const char* c = text; *c != '\0'; c++) {
    if (*c == '+') {
      decoded += ' ';
    } else if (*c == '%' && isxdigit(c[1]) && isxdigit(c[2])) {
      const char hex[3] = {c[1], c[2], '\0'};
      decoded += static_cast<char>(strtol(hex, nullptr, 16));
      c += 2;
    } else {
      decoded += *c;
    }
  }
  return decoded;
}

String form_value(const char* form, const char* key) {
  char value[FORM_VALUE_MAX_LEN + 1] = {};
  if (httpd_query_key_value(form, key, value, sizeof(value)) != ESP_OK) {
    return String();
  }
  return url_decode(value);
}

esp_err_t send_page(httpd_req_t* req, const char* status, const String& page) {
  /**
   * Send an HTML page and close the connection, so that browsers do not keep
   * idle connections that would take the sockets of the server.
   */
  httpd_resp_set_status(req, status);
  httpd_resp_set_type(req, "text/html");
  const esp_err_t err = httpd_resp_send(req, page.c_str(), page.length());
  httpd_sess_trigger_close(req->handle, httpd_req_to_sockfd(req));
  return err;
}

esp_err_t send_redirect(httpd_req_t* req, const String& location) {
  httpd_resp_set_status(req, "302 Found");
  httpd_resp_set_hdr(req, "Location", location.c_str());
  const esp_err_t err = httpd_resp_send(req, nullptr, 0);
  httpd_sess_trigger_close(req->handle, httpd_req_to_sockfd(req));
  return err;
}

const char PAGE_HEAD[] PROGMEM =
    "<!DOCTYPE html><html><head><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>AYAB Silver Reed</title><style>"
    "body{font-family:sans-serif;max-width:28em;margin:2em auto;padding:0 1em}"
    "input,button{font-size:1em;padding:.4em;width:100%;box-sizing:border-box;"
    "margin:.2em 0 .8em}</style>";

// Firmware update (ota_update.h). The page reads the manifest of the docs
// site to offer the latest version; the browser downloads it, or the user
// chooses a file. The image is checked in the browser, then sent as the raw
// body of POST /update, with a progress message. Without internet (on the
// access point, the DNS of the board answers every name), only the file is
// possible.
const char OTA_SCRIPT[] PROGMEM =
    "<script>{const d=document.getElementById('ota'),"
    "m=document.getElementById('otamsg'),l=document.getElementById('otanew'),"
    "g=document.getElementById('otaget'),f=document.getElementById('otafile'),"
    "busy=v=>d.querySelectorAll('button').forEach(b=>b.disabled=v);"
    "async function send(file){"
    "const h=new DataView(await file.slice(0,36).arrayBuffer());"
    "if(file.size>+d.dataset.max){m.textContent='This file is too large for "
    "the board.';return}"
    "if(h.byteLength<36||h.getUint8(0)!=0xE9||h.getUint16(12,true)!=5||"
    "h.getUint32(32,true)!=0xABCD5432){m.textContent='This file is not an "
    "update: choose firmware-esp32c3-ota.bin, not firmware-esp32c3.bin.';"
    "return}"
    "busy(true);const x=new XMLHttpRequest();"
    "x.upload.onprogress=p=>{m.textContent='Sending: '+"
    "Math.round(100*p.loaded/p.total)+' %'};"
    "x.upload.onload=()=>{m.textContent='Checking and installing\\u2026'};"
    "x.onload=()=>{m.textContent=x.responseText;if(x.status==200){"
    "m.textContent+=' This page reloads in 15 seconds.';"
    "setTimeout(()=>location.reload(),15000)}else busy(false)};"
    "x.onerror=()=>{m.textContent='Connection lost: the update failed, the "
    "board keeps its firmware. Try again.';busy(false)};"
    "x.open('POST','/update');x.send(file)}"
    "f.onsubmit=e=>{e.preventDefault();"
    "send(f.querySelector('input').files[0])};"
    "(async()=>{try{const u=d.dataset.manifest,"
    "r=await fetch(u,{cache:'no-store',signal:AbortSignal.timeout(8000)});"
    "if(!r.ok)throw 0;const j=await r.json(),v=j.version,"
    "o=new URL(j.builds.find(b=>b.chipFamily=='ESP32-C3').ota.path,u);"
    "if(v==d.dataset.version){l.textContent='This is the latest version.';"
    "return}"
    "l.textContent='Version '+v+' is available.';"
    "g.textContent='Install version '+v;g.hidden=false;"
    "g.onclick=async()=>{busy(true);m.textContent='Downloading version '+v+"
    "'\\u2026';let b;try{const r=await fetch(o,{cache:'no-store'});"
    "if(!r.ok)throw 0;b=await r.blob()}catch(e){busy(false);"
    "m.textContent='Download failed: try again, or install from a file.';"
    "return}busy(false);send(b)}"
    "}catch(e){l.textContent='Cannot check for a new version: this device "
    "has no internet access (for example on the access point of the board). "
    "Install from a file instead.'}})()}</script>";
}  // namespace

WifiManager_& WifiManager = WifiManager_::get_instance();

WifiManager_& WifiManager_::get_instance() {
  static WifiManager_ instance;
  return instance;
}

void WifiManager_::init() {
  /**
   * Read the stored network and join it, or open the access point if there
   * is none. Does not wait for the connection: see update().
   */
  Preferences preferences;
  if (preferences.begin(NVS_NAMESPACE, /*readOnly=*/true)) {
    m_ssid = preferences.getString(NVS_KEY_SSID, "");
    m_password = preferences.getString(NVS_KEY_PASSWORD, "");
    preferences.end();
  }

  WiFi.persistent(false);  // the network is stored by this class
  WiFi.setHostname(WIFI_HOSTNAME);

  if (m_ssid.isEmpty()) {
    this->start_access_point();
  } else {
    this->start_station();
  }
}

void WifiManager_::start_station() {
  /**
   * Close the access point and join the stored network.
   */
  if (m_dns_started) {
    m_dns.stop();
    m_dns_started = false;
  }
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // power saving adds tens of ms of latency
  WiFi.setAutoReconnect(true);
  WiFi.begin(m_ssid.c_str(), m_password.c_str());
  this->set_state(WifiState::Connecting);
}

void WifiManager_::start_access_point() {
  /**
   * Stop joining the stored network and open the access point, with a DNS
   * server that sends every name to the board (captive portal).
   */
  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
  WiFi.mode(WIFI_AP_STA);  // the station interface is used for scans
  WiFi.softAP(this->get_access_point_name().c_str());  // open network
  m_dns.start(DNS_PORT, "*", WiFi.softAPIP());
  m_dns_started = true;
  this->set_state(WifiState::AccessPoint);
  this->start_services();
}

void WifiManager_::set_state(WifiState state) {
  m_state = state;
  m_state_since_ms = millis();
}

void WifiManager_::start_services() {
  /**
   * Start the configuration page and the AYAB WebSocket, and announce them
   * with mDNS. Called when the first network interface is up; the servers
   * listen on every interface, so this is done once.
   */
  if (m_services_started) {
    return;
  }
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = HTTP_PORT;
  config.stack_size = 6144;  // the page is built with Strings
  config.keep_alive_enable = true;
  config.keep_alive_idle = KEEP_ALIVE_IDLE_S;
  config.keep_alive_interval = KEEP_ALIVE_INTERVAL_S;
  config.keep_alive_count = KEEP_ALIVE_COUNT;
  config.close_fn = WifiLink_::on_socket_close;
  if (httpd_start(&m_http, &config) == ESP_OK) {
    httpd_uri_t root = {};
    root.uri = "/";
    root.method = HTTP_GET;
    root.handler = WifiManager_::handle_root;
    httpd_register_uri_handler(m_http, &root);

    httpd_uri_t save = {};
    save.uri = "/wifi";
    save.method = HTTP_POST;
    save.handler = WifiManager_::handle_save;
    httpd_register_uri_handler(m_http, &save);

    httpd_uri_t scan = {};
    scan.uri = "/scan";
    scan.method = HTTP_GET;
    scan.handler = WifiManager_::handle_scan;
    httpd_register_uri_handler(m_http, &scan);

    httpd_uri_t status = {};
    status.uri = "/status";
    status.method = HTTP_GET;
    status.handler = WifiManager_::handle_status;
    httpd_register_uri_handler(m_http, &status);

    httpd_register_err_handler(m_http, HTTPD_404_NOT_FOUND,
                               WifiManager_::handle_not_found);
    WifiLink.attach(m_http);
    OtaUpdate.attach(m_http);
  }
  if (MDNS.begin(WIFI_HOSTNAME)) {
    MDNS.addService("http", "tcp", HTTP_PORT);
    MDNS.addService("ayab", "tcp", HTTP_PORT);
    MDNS.addServiceTxt("ayab", "tcp", "path", WIFI_LINK_PATH);
    MDNS.addServiceTxt("ayab", "tcp", "board_id", BOARD_ID);
  }
  m_services_started = true;
}

void WifiManager_::update() {
  /**
   * Follow the connection, and apply the requests of the configuration
   * page. Called from loop().
   */
  this->apply_requests();
  if (m_connect_pending &&
      static_cast<int32_t>(millis() - m_connect_at_ms) >= 0) {
    m_connect_pending = false;
    this->start_station();
  }

  const bool linked = WiFi.status() == WL_CONNECTED;
  const uint32_t elapsed_ms = millis() - m_state_since_ms;
  switch (m_state) {
    case WifiState::Connecting:
      if (linked) {
        m_connected_once = true;
        m_last_connect_failed = false;
        this->set_state(WifiState::Connected);
        this->start_services();
      } else if (!m_connected_once && elapsed_ms > WIFI_CONNECT_TIMEOUT_MS) {
        m_last_connect_failed = true;
        this->start_access_point();
      }
      break;

    case WifiState::Connected:
      if (!linked) {
        this->set_state(WifiState::Connecting);  // the driver reconnects
      }
      break;

    case WifiState::AccessPoint:
      if (WiFi.softAPgetStationNum() > 0 || this->is_scanning()) {
        m_state_since_ms = millis();  // someone is using the access point
      } else if (!m_ssid.isEmpty() && !m_connect_pending &&
                 elapsed_ms > WIFI_AP_RETRY_MS) {
        this->start_station();
      }
      break;
  }

  WifiLink.update();
  OtaUpdate.update();
}

void WifiManager_::apply_requests() {
  /**
   * Do what the configuration page asked for, in loop(): storing a network
   * writes to the flash and changes the WiFi mode.
   */
  if (m_save_requested.exchange(false)) {
    String ssid;
    String password;
    {
      std::lock_guard<std::mutex> lock(m_mutex);
      ssid = m_request_ssid;
      password = m_request_password;
      m_request_password = String();
    }
    this->save_and_connect(ssid, password);
  }
  if (m_scan_requested.exchange(false)) {
    this->start_scan();
  }
}

bool WifiManager_::can_change_network() const {
  return KnittingProcess.get_knitting_state() == KnittingState::Idle;
}

bool WifiManager_::save_and_connect(const String& ssid,
                                    const String& password) {
  /**
   * Store a network in the flash and join it about one second later.
   *
   * @return false if the network is invalid, cannot be stored, or the
   * machine is knitting.
   */
  if (!this->can_change_network() || !is_valid_network(ssid, password)) {
    return false;
  }

  Preferences preferences;
  if (!preferences.begin(NVS_NAMESPACE, /*readOnly=*/false)) {
    return false;
  }
  const bool stored =
      preferences.putString(NVS_KEY_SSID, ssid) > 0 &&
      preferences.putString(NVS_KEY_PASSWORD, password) == password.length();
  preferences.end();
  if (!stored) {
    return false;
  }

  {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_ssid = ssid;
    m_password = password;
  }
  m_connected_once = false;
  m_last_connect_failed = false;
  m_connect_pending = true;
  m_connect_at_ms = millis() + SWITCH_DELAY_MS;
  return true;
}

bool WifiManager_::is_valid_network(const String& ssid,
                                    const String& password) {
  if (ssid.isEmpty() || ssid.length() > SSID_MAX_LEN) {
    return false;
  }
  return password.isEmpty() || (password.length() >= PASSWORD_MIN_LEN &&
                                password.length() <= PASSWORD_MAX_LEN);
}

String WifiManager_::get_ssid() const {
  std::lock_guard<std::mutex> lock(m_mutex);
  return m_ssid;
}

String WifiManager_::get_access_point_name() const {
  /**
   * Name of the access point: the prefix and the last two bytes of the access
   * point's MAC address (…:3A:7F gives AYAB-SilverReed-3A7F), so that two
   * boards can be told apart. esp_read_mac() works before the WiFi starts.
   */
  uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
  char suffix[5];
  // 4 hexadecimal digits: always fits.
  (void)snprintf(suffix, sizeof(suffix), "%02X%02X", mac[4], mac[5]);
  return String(ACCESS_POINT_PREFIX) + suffix;
}

String WifiManager_::get_url() const {
  /**
   * Address of the configuration page, empty while connecting.
   */
  switch (m_state) {
    case WifiState::Connected:
      return String("http://") + WIFI_HOSTNAME + ".local/";
    case WifiState::AccessPoint:
      return String("http://") + WiFi.softAPIP().toString() + "/";
    default:
      return String();
  }
}

bool WifiManager_::start_scan() {
  /**
   * Start a network scan in the background. Not possible while joining a
   * network.
   */
  if (m_state == WifiState::Connecting || m_connect_pending) {
    return false;
  }
  if (this->is_scanning()) {
    return true;
  }
  std::lock_guard<std::mutex> lock(m_mutex);  // the page reads the results
  WiFi.scanDelete();
  return WiFi.scanNetworks(/*async=*/true) == WIFI_SCAN_RUNNING;
}

bool WifiManager_::is_scanning() const {
  return WiFi.scanComplete() == WIFI_SCAN_RUNNING;
}

int16_t WifiManager_::get_scan_count() const {
  const int16_t count = WiFi.scanComplete();
  return count >= 0 ? count : -1;
}

// --- Configuration page (HTTP server task) ---

String WifiManager_::status_html(const String& ssid_text) const {
  const String ssid = "<b>" + html_escape(ssid_text) + "</b>";
  switch (m_state.load()) {
    case WifiState::Connected:
      return "Connected to " + ssid + " (" + WiFi.localIP().toString() +
             "). AYAB lists the board as " + WIFI_HOSTNAME + ".";
    case WifiState::Connecting:
      return "Connecting to " + ssid + "&hellip;";
    case WifiState::AccessPoint:
    default: {
      String status =
          "Access point <b>" + this->get_access_point_name() + "</b> open. ";
      if (ssid_text.isEmpty()) {
        status += "No WiFi network is configured.";
      } else if (m_last_connect_failed) {
        status += "Could not connect to " + ssid +
                  ": the board tries again every 5 minutes while no device "
                  "is connected to its access point.";
      }
      return status;
    }
  }
}

esp_err_t WifiManager_::handle_root(httpd_req_t* req) {
  WifiManager_& self = WifiManager_::get_instance();
  const bool scanning = self.is_scanning() || self.m_scan_requested;
  const String ssid = self.get_ssid();

  String page = FPSTR(PAGE_HEAD);
  if (scanning) {
    page += F("<meta http-equiv=refresh content=3>");
  }
  page += F("</head><body><h1>AYAB Silver Reed</h1><p>");
  page += self.status_html(ssid);
  page += F("</p><h2>WiFi network</h2>");
  if (!self.can_change_network()) {
    page +=
        F("<p><b>Knitting in progress: the network cannot be changed "
          "now.</b></p>");
  }
  page +=
      F("<form method=post action=/wifi><label>Network name<input "
        "name=ssid list=networks required maxlength=32 value=\"");
  page += html_escape(ssid);
  page += F("\"></label><datalist id=networks>");
  {
    std::lock_guard<std::mutex> lock(self.m_mutex);
    const int16_t count = self.get_scan_count();
    for (int16_t i = 0; i < count; i++) {
      page += "<option value=\"" + html_escape(WiFi.SSID(i)) + "\">";
    }
  }
  page +=
      F("</datalist><label>Password<input name=password type=password "
        "maxlength=63></label><button>Save and connect</button></form>");
  page += scanning ? F("<p>Scanning for networks&hellip;</p>")
                   : F("<p><a href=/scan>Scan for networks</a></p>");

  page += F("<h2>Firmware</h2><p>Version <b>" FIRMWARE_VERSION "</b>.</p>");
  if (!OtaUpdate_::can_update()) {
    page +=
        F("<p><b>Knitting in progress: the firmware cannot be updated "
          "now.</b></p>");
  }
  page += F("<div id=ota data-version=\"" FIRMWARE_VERSION "\" data-max=");
  page += String(OtaUpdate.get_max_size());
  page += F(" data-manifest=");
  page += OTA_MANIFEST_URL;
  page +=
      F("><p id=otanew>Checking for a new version&hellip;</p><button "
        "id=otaget hidden></button><details><summary>Install from a "
        "file</summary><form id=otafile><label>Update file "
        "(firmware-esp32c3-ota.bin, from the <a href=https://github.com/"
        "MathKnitting/silverreed-firmware/releases/latest>latest "
        "release</a>)<input type=file accept=.bin required></label>"
        "<button>Update the firmware</button></form></details><p "
        "id=otamsg></p></div><noscript>Updating the firmware needs "
        "JavaScript.</noscript>");
  page += FPSTR(OTA_SCRIPT);
  page += F("</body></html>");
  return send_page(req, "200 OK", page);
}

esp_err_t WifiManager_::handle_save(httpd_req_t* req) {
  WifiManager_& self = WifiManager_::get_instance();

  char form[FORM_MAX_LEN + 1] = {};
  if (req->content_len > FORM_MAX_LEN) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Form too long");
    return ESP_FAIL;
  }
  size_t received = 0;
  while (received < req->content_len) {
    const int len =
        httpd_req_recv(req, form + received, req->content_len - received);
    if (len == HTTPD_SOCK_ERR_TIMEOUT) {
      continue;
    }
    if (len <= 0) {
      return ESP_FAIL;
    }
    received += len;
  }
  const String ssid = form_value(form, "ssid");
  const String password = form_value(form, "password");

  String page = FPSTR(PAGE_HEAD);
  page += F("</head><body><h1>AYAB Silver Reed</h1><p>");
  if (!self.can_change_network()) {
    page += F("Knitting in progress: the network cannot be changed now.");
    page += F("</p><p><a href=/>Back</a></p></body></html>");
    return send_page(req, "409 Conflict", page);
  }
  if (!is_valid_network(ssid, password)) {
    page +=
        F("Invalid network name or password. The password has 8 to 63 "
          "characters, or is empty for an open network.");
    page += F("</p><p><a href=/>Back</a></p></body></html>");
    return send_page(req, "400 Bad Request", page);
  }
  {
    std::lock_guard<std::mutex> lock(self.m_mutex);
    self.m_request_ssid = ssid;
    self.m_request_password = password;
  }
  self.m_save_requested = true;  // stored and applied by update()

  page += "Saved. The board now connects to <b>" + html_escape(ssid) +
          "</b>. Connect this device to that network, then open <a "
          "href='http://" +
          WIFI_HOSTNAME + ".local/'>http://" + WIFI_HOSTNAME +
          ".local/</a>.</p><p>If the connection fails, the access point <b>" +
          self.get_access_point_name() +
          "</b> comes back within 30 seconds.</p></body></html>";
  return send_page(req, "200 OK", page);
}

esp_err_t WifiManager_::handle_scan(httpd_req_t* req) {
  WifiManager_::get_instance().m_scan_requested = true;  // started by update()
  return send_redirect(req, "/");
}

esp_err_t WifiManager_::handle_status(httpd_req_t* req) {
  /**
   * Diagnostic counters, as plain text. Read only.
   */
  WifiManager_& self = WifiManager_::get_instance();
  static const char* const STATES[] = {"connecting", "connected",
                                       "access_point"};
  static const char* const RESET_REASONS[] = {
      "unknown",  "power_on", "external",     "software",  "panic", "int_wdt",
      "task_wdt", "wdt",      "deep_sleep",   "brownout",  "sdio",  "usb",
      "jtag",     "efuse",    "power_glitch", "cpu_lockup"};
  const int reset = static_cast<int>(esp_reset_reason());
  String text;
  text += "reset_reason: ";
  text += reset >= 0 && reset < static_cast<int>(sizeof(RESET_REASONS) /
                                                 sizeof(RESET_REASONS[0]))
              ? RESET_REASONS[reset]
              : "other";
  text += "\nstored_ssid: " + self.get_ssid() + "\n";
  text += "wifi_state: ";
  text += STATES[static_cast<int>(self.m_state.load())];
  text += "\nlast_connect_failed: ";
  text += self.m_last_connect_failed ? "yes" : "no";
  text += "\n";
  text += WifiLink.status_text();
  text += OtaUpdate.status_text();
  httpd_resp_set_type(req, "text/plain");
  const esp_err_t err = httpd_resp_send(req, text.c_str(), text.length());
  httpd_sess_trigger_close(req->handle, httpd_req_to_sockfd(req));
  return err;
}

esp_err_t WifiManager_::handle_not_found(httpd_req_t* req,
                                         httpd_err_code_t error) {
  /**
   * On the access point, send every unknown page to the configuration page,
   * so that the captive portal detection of phones and computers opens it.
   */
  WifiManager_& self = WifiManager_::get_instance();
  if (self.m_state == WifiState::AccessPoint) {
    return send_redirect(req, self.get_url());
  }
  httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Not found");
  return ESP_FAIL;
}

#endif  // ARDUINO_ARCH_ESP32
