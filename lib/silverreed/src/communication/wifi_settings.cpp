/**
 * @file wifi_settings.cpp
 * @brief Text handling of the WiFi configuration, see wifi_settings.h.
 */
#include "wifi_settings.h"

#include <cctype>
#include <cstdlib>

bool is_valid_network(const String& ssid, const String& password) {
  if (ssid.isEmpty() || ssid.length() > SSID_MAX_LEN) {
    return false;
  }
  return password.isEmpty() || (password.length() >= PASSWORD_MIN_LEN &&
                                password.length() <= PASSWORD_MAX_LEN);
}

String html_escape(const String& text) {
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
