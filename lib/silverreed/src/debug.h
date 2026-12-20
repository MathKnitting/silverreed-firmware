/**
 * @file debug.h
 * @brief Debug messages, enabled by the build flag -DDEBUG.
 *
 * They are printed on Serial, which is also the AYAB USB link (started by
 * Ayab_::init()): with -DDEBUG, use AYAB over WiFi.
 */
#ifndef DEBUG_H_
#define DEBUG_H_

#ifdef DEBUG
#define DEBUG_PRINT(x) Serial.print(x)
#define DEBUG_PRINTLN(x) Serial.println(x)
#else
#define DEBUG_PRINT(x)
#define DEBUG_PRINTLN(x)
#endif

#endif  // DEBUG_H_
