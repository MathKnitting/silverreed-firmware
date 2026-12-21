/**
 * @file ota_image.cpp
 * @brief First check of a firmware sent for an update, see ota_image.h.
 */
#include "ota_image.h"

const char* check_image_start(const uint8_t* data) {
  if (data[0] != IMAGE_MAGIC) {
    return "This file is not an ESP32 firmware.";
  }
  const uint16_t chip_id =
      data[IMAGE_CHIP_ID_OFFSET] |
      static_cast<uint16_t>(data[IMAGE_CHIP_ID_OFFSET + 1U] << 8U);
  if (chip_id != IMAGE_CHIP_ID_ESP32C3) {
    return "This firmware is for another chip than the ESP32-C3.";
  }
  uint32_t magic = 0;
  for (size_t i = 0; i < sizeof(magic); i++) {
    magic |= static_cast<uint32_t>(data[APP_DESC_OFFSET + i]) << (8U * i);
  }
  if (magic != APP_DESC_MAGIC) {
    // The whole flash image starts with the bootloader.
    return "This file is not an update: choose firmware-esp32c3-ota.bin, not "
           "firmware-esp32c3.bin.";
  }
  return nullptr;
}
