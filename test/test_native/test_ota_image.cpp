#include "test_ota_image.h"

#include <unity.h>

#include <cstring>

#include "communication/ota_image.h"

namespace {

// First bytes of firmware-esp32c3-ota.bin: image header with the ESP32-C3
// chip id, segment header, then the magic word of the application
// description.
void make_app_image(uint8_t* data) {
  memset(data, 0, IMAGE_CHECK_LEN);
  data[0] = 0xE9;
  data[1] = 0x06;  // segment count
  data[IMAGE_CHIP_ID_OFFSET] = 0x05;
  data[IMAGE_CHIP_ID_OFFSET + 1U] = 0x00;
  data[APP_DESC_OFFSET] = 0x32;
  data[APP_DESC_OFFSET + 1U] = 0x54;
  data[APP_DESC_OFFSET + 2U] = 0xCD;
  data[APP_DESC_OFFSET + 3U] = 0xAB;
}

}  // namespace

void test_image_check_len() { TEST_ASSERT_EQUAL(36U, IMAGE_CHECK_LEN); }

void test_image_app_accepted() {
  uint8_t data[IMAGE_CHECK_LEN];
  make_app_image(data);
  TEST_ASSERT_NULL(check_image_start(data));
}

void test_image_not_esp32() {
  uint8_t data[IMAGE_CHECK_LEN];
  make_app_image(data);
  data[0] = 0x7F;  // an ELF file, for example
  const char* refused = check_image_start(data);
  TEST_ASSERT_NOT_NULL(refused);
  TEST_ASSERT_NOT_NULL(strstr(refused, "not an ESP32 firmware"));
}

void test_image_other_chip() {
  uint8_t data[IMAGE_CHECK_LEN];
  make_app_image(data);
  data[IMAGE_CHIP_ID_OFFSET] = 0x00;  // ESP32
  const char* refused = check_image_start(data);
  TEST_ASSERT_NOT_NULL(refused);
  TEST_ASSERT_NOT_NULL(strstr(refused, "another chip"));

  make_app_image(data);
  data[IMAGE_CHIP_ID_OFFSET + 1U] = 0x01;  // 0x0105: not 0x0005
  TEST_ASSERT_NOT_NULL(check_image_start(data));
}

void test_image_whole_flash_refused() {
  // firmware-esp32c3.bin starts with the bootloader: same image header, but
  // no application description.
  uint8_t data[IMAGE_CHECK_LEN];
  make_app_image(data);
  data[APP_DESC_OFFSET] = 0x50;
  data[APP_DESC_OFFSET + 1U] = 0x00;
  data[APP_DESC_OFFSET + 2U] = 0x00;
  data[APP_DESC_OFFSET + 3U] = 0x00;
  const char* refused = check_image_start(data);
  TEST_ASSERT_NOT_NULL(refused);
  TEST_ASSERT_NOT_NULL(strstr(refused, "firmware-esp32c3-ota.bin"));
}

void run_module_ota_image_tests() {
  RUN_TEST(test_image_check_len);
  RUN_TEST(test_image_app_accepted);
  RUN_TEST(test_image_not_esp32);
  RUN_TEST(test_image_other_chip);
  RUN_TEST(test_image_whole_flash_refused);
}
