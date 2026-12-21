/**
 * @file ota_image.h
 * @brief First check of a firmware sent for an update, without ESP-IDF.
 *
 * The layout of an application image is written here so that the check is
 * built in the native tests; ota_update.cpp checks it against the ESP-IDF
 * definitions (esp_app_format.h) at compile time.
 *
 * An application image starts with the image header (24 bytes), the header
 * of the first segment (8 bytes), then the application description, which
 * starts with a magic word. The whole flash image (firmware-esp32c3.bin)
 * starts with the bootloader instead: same image header, but no
 * application description.
 */
#ifndef OTA_IMAGE_H_
#define OTA_IMAGE_H_

#include <Arduino.h>

constexpr size_t IMAGE_HEADER_LEN = 24U;
constexpr size_t IMAGE_SEGMENT_HEADER_LEN = 8U;
constexpr size_t IMAGE_CHIP_ID_OFFSET = 12U;  // uint16_t, little-endian
constexpr uint8_t IMAGE_MAGIC = 0xE9;
constexpr uint16_t IMAGE_CHIP_ID_ESP32C3 = 0x0005;
constexpr size_t APP_DESC_OFFSET = IMAGE_HEADER_LEN + IMAGE_SEGMENT_HEADER_LEN;
constexpr uint32_t APP_DESC_MAGIC = 0xABCD5432;  // little-endian
// Bytes needed by check_image_start().
constexpr size_t IMAGE_CHECK_LEN = APP_DESC_OFFSET + sizeof(uint32_t);

/**
 * Check the first IMAGE_CHECK_LEN bytes of the file, before writing
 * anything. ESP-IDF checks the whole image at the end (esp_ota_end()).
 *
 * @return nullptr for an application image for the ESP32-C3, otherwise the
 * reason to refuse it, for the user.
 */
const char* check_image_start(const uint8_t* data);

#endif  // OTA_IMAGE_H_
