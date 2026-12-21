/**
 * @file wifi_settings.h
 * @brief Text handling of the WiFi configuration, without ESP-IDF.
 *
 * Used by WifiManager (wifi_manager.h) and built in the native tests: the
 * validation of a network, and the escaping and decoding of the text of the
 * configuration page.
 */
#ifndef WIFI_SETTINGS_H_
#define WIFI_SETTINGS_H_

#include <Arduino.h>

constexpr size_t SSID_MAX_LEN = 32U;
constexpr size_t PASSWORD_MIN_LEN = 8U;  // WPA2; 0 for an open network
constexpr size_t PASSWORD_MAX_LEN = 63U;

/**
 * Whether a network can be stored: a name of 1 to SSID_MAX_LEN bytes, and a
 * password of PASSWORD_MIN_LEN to PASSWORD_MAX_LEN bytes, or none for an
 * open network.
 */
bool is_valid_network(const String& ssid, const String& password);

/**
 * Escape text for HTML content and attribute values: network names come
 * from the neighbourhood and must not inject markup.
 */
String html_escape(const String& text);

/**
 * Decode a value of an application/x-www-form-urlencoded form: '+' is a
 * space, %XX a byte. A '%' not followed by two hexadecimal digits is kept.
 */
String url_decode(const char* text);

#endif  // WIFI_SETTINGS_H_
