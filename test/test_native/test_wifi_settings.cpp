#include "test_wifi_settings.h"

#include <unity.h>

#include <string>

#include "communication/wifi_settings.h"

namespace {

String repeat(char c, size_t count) {
  const std::string text(count, c);
  return String(text.c_str());
}

}  // namespace

void test_valid_network_ssid_length() {
  TEST_ASSERT_FALSE(is_valid_network("", ""));
  TEST_ASSERT_TRUE(is_valid_network("a", ""));
  TEST_ASSERT_TRUE(is_valid_network(repeat('s', SSID_MAX_LEN), ""));
  TEST_ASSERT_FALSE(is_valid_network(repeat('s', SSID_MAX_LEN + 1U), ""));
}

void test_valid_network_password_length() {
  // No password: open network.
  TEST_ASSERT_TRUE(is_valid_network("home", ""));
  TEST_ASSERT_FALSE(is_valid_network("home", repeat('p', 1U)));
  TEST_ASSERT_FALSE(
      is_valid_network("home", repeat('p', PASSWORD_MIN_LEN - 1U)));
  TEST_ASSERT_TRUE(is_valid_network("home", repeat('p', PASSWORD_MIN_LEN)));
  TEST_ASSERT_TRUE(is_valid_network("home", repeat('p', PASSWORD_MAX_LEN)));
  TEST_ASSERT_FALSE(
      is_valid_network("home", repeat('p', PASSWORD_MAX_LEN + 1U)));
}

void test_html_escape() {
  TEST_ASSERT_EQUAL_STRING("Home WiFi 2.4",
                           html_escape("Home WiFi 2.4").c_str());
  TEST_ASSERT_EQUAL_STRING("", html_escape("").c_str());
  // A network name that tries to inject markup.
  TEST_ASSERT_EQUAL_STRING(
      "&lt;script&gt;alert(&quot;x&quot;)&lt;/script&gt;",
      html_escape("<script>alert(\"x\")</script>").c_str());
  TEST_ASSERT_EQUAL_STRING("Tom&#39;s &amp; Jerry&#39;s",
                           html_escape("Tom's & Jerry's").c_str());
  // UTF-8 bytes are kept.
  TEST_ASSERT_EQUAL_STRING("Caf\xC3\xA9", html_escape("Caf\xC3\xA9").c_str());
}

void test_url_decode() {
  TEST_ASSERT_EQUAL_STRING("", url_decode("").c_str());
  TEST_ASSERT_EQUAL_STRING("My Network!", url_decode("My+Network%21").c_str());
  TEST_ASSERT_EQUAL_STRING("a+b=c&d", url_decode("a%2Bb%3Dc%26d").c_str());
  // Lowercase hexadecimal digits, and UTF-8 bytes.
  TEST_ASSERT_EQUAL_STRING("Caf\xC3\xA9", url_decode("Caf%c3%a9").c_str());
}

void test_url_decode_invalid_escape() {
  // A '%' without two hexadecimal digits is kept as it is.
  TEST_ASSERT_EQUAL_STRING("100%", url_decode("100%").c_str());
  TEST_ASSERT_EQUAL_STRING("%4", url_decode("%4").c_str());
  TEST_ASSERT_EQUAL_STRING("%zz1", url_decode("%zz1").c_str());
  TEST_ASSERT_EQUAL_STRING("%%41", url_decode("%%2541").c_str());
}

void run_module_wifi_settings_tests() {
  RUN_TEST(test_valid_network_ssid_length);
  RUN_TEST(test_valid_network_password_length);
  RUN_TEST(test_html_escape);
  RUN_TEST(test_url_decode);
  RUN_TEST(test_url_decode_invalid_escape);
}
