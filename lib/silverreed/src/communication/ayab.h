// SPDX-License-Identifier: GPL-3.0-or-later
//
// Portions adapted from AYAB's com.h, modified for Silver Reed since 2025:
// Original Work Copyright 2013 Christian Obersteiner, Andreas Müller
// Modified Work Copyright 2020 Sturla Lange, Tom Price
// http://ayab-knitting.com
// See NOTICE.md for details.

#ifndef AYAB_H_
#define AYAB_H_

#include <PacketSerial.h>
#include <stdint.h>

#include "com.h"
#include "machine/carriage.h"

using namespace std;

constexpr uint8_t API_VERSION = 6U;

constexpr uint32_t SERIAL_BAUDRATE = 115200U;

// Longest cnfLine pixel data: 32 bytes, 1 bit per needle, so 256 needles.
// The host sends ceil(needle count / 8) bytes: 14 for 110 needles, 19 for
// 150, 25 for 200 and 32 for 250. The firmware takes the length from the
// message, it does not need the needle count of the machine.
constexpr uint8_t MAX_LINE_BUFFER_LEN = 32U;
// cnfLine bytes that are not pixel data: id, line number, color, flags, CRC.
constexpr uint8_t CNF_LINE_HEADER_LEN = 4U;
constexpr uint8_t CNF_LINE_OVERHEAD_LEN = CNF_LINE_HEADER_LEN + 1U;
// reqStart needles are bytes: the line buffer must hold needle 255.
static_assert(MAX_LINE_BUFFER_LEN * 8U > UINT8_MAX,
              "the line buffer must hold every needle of reqStart");
// Longest message received: a cnfLine of MAX_LINE_BUFFER_LEN bytes (37).
constexpr uint8_t MAX_MSG_LEN = MAX_LINE_BUFFER_LEN + CNF_LINE_OVERHEAD_LEN;
// PacketSerial receive buffer. It holds the SLIP-encoded packet, where every
// END (0xC0) or ESC (0xDB) byte takes 2 bytes, and keeps one byte unused: a
// 32-byte line full of 0xC0 takes up to 74 bytes, more than the previous 64.
constexpr size_t MAX_MSG_BUFFER_LEN = 2U * MAX_MSG_LEN + 1U;

// Protocol constants
constexpr uint8_t CONTINUOUS_REPORTING_FLAG = 0x01;  // Bit 0 in flags byte
constexpr uint8_t BEEPER_ENABLED_FLAG = 0x02;        // Bit 1 in flags byte
constexpr uint8_t LAST_LINE_FLAG = 0x01;             // Bit 0 in flags byte
constexpr uint8_t CRC8_POLYNOMIAL = 0x8C;  // CRC-8 polynomial for checksums

// Error codes of cnfStart, same values as ayab-firmware (src/ayab/fsm.h).
// ayab-desktop only tells 0 (success) from the other values, and logs them.
enum class ErrorCode : uint8_t {
  SUCCESS = 0x00,
  EXPECTED_LONGER_MESSAGE = 0x01,
  CHECKSUM_ERROR = 0x04,
  NEEDLE_VALUE_INVALID = 0x11,
  WRONG_MACHINE_STATE = 0xEF
};

// Error codes of cnfInit, same values as ayab-firmware (src/ayab/fsm.h).
enum class InitErrorCode : uint8_t {
  SUCCESS = 0x00,
  INCORRECT_LENGTH = 0x01,
  CHECKSUM_ERROR = 0x04,
  INVALID_ARGUMENTS = 0x13
};

// reqInit message: {reqInit, machine type, crc8}
constexpr size_t REQ_INIT_LEN = 3U;

enum class AYAB_API : unsigned char {
  reqStart = 0x01,
  cnfStart = 0xC1,
  reqLine = 0x82,
  cnfLine = 0x42,
  reqInfo = 0x03,
  cnfInfo = 0xC3,
  reqTest = 0x04,
  cnfTest = 0xC4,
  indState = 0x84,
  helpCmd = 0x25,
  sendCmd = 0x26,
  beepCmd = 0x27,
  setSingleCmd = 0x28,
  setAllCmd = 0x29,
  readEOLsensorsCmd = 0x2A,
  readEncodersCmd = 0x2B,
  autoReadCmd = 0x2C,
  autoTestCmd = 0x2D,
  stopCmd = 0x2E,
  quitCmd = 0x2F,
  reqInit = 0x05,
  cnfInit = 0xC5,
  testRes = 0xEE,
  debug = 0x9F
};
using AYAB_API_t = enum AYAB_API;

#pragma once

class Ayab_ : public Communicator {
 public:
  static Ayab_& getInstance();

  Ayab_(const Ayab_&) = delete;
  Ayab_& operator=(const Ayab_&) = delete;

  void init();
  static void receive(const uint8_t* buffer, size_t size);
  void send(const uint8_t* buffer, size_t size);
  void update();
  void set_stream(Stream* stream);
  Stream* get_stream();

  void sendIndState(CarriageDirection direction);
  void sendReqLine(uint8_t line);
  uint8_t CRC8(const uint8_t* buffer, size_t len) const;
  bool has_recent_packet(unsigned long timeout_ms) const;

 private:
  Ayab_() = default;

  PacketSerial_<SLIP, SLIP::END, MAX_MSG_BUFFER_LEN> m_packetSerial;
  // Last AYAB packet received (millis()), shown by the status LEDs.
  bool m_packet_received = false;
  unsigned long m_last_packet_ms = 0;

  // Different calls
  void reqInfo(const uint8_t* buffer, size_t size);
  void reqStart(const uint8_t* buffer, size_t size);
  void cnfLine(const uint8_t* buffer, size_t size);
  void reqTest(const uint8_t* buffer, size_t size);
  void reqInit(const uint8_t* buffer, size_t size);
  void reqQuit(const uint8_t* buffer, size_t size);
  void helpCmd(const uint8_t* buffer, size_t size);
  void sendCmd(const uint8_t* buffer, size_t size);
  void beepCmd(const uint8_t* buffer, size_t size);
  void readCmd(const uint8_t* buffer, size_t size);
  void autoCmd(const uint8_t* buffer, size_t size);
  void testCmd(const uint8_t* buffer, size_t size);
  void quitCmd(const uint8_t* buffer, size_t size);
  void setCmd(const uint8_t* buffer, size_t size);
  void send_cnfStart(ErrorCode error_code);
  void send_cnfInit(InitErrorCode error_code);
};

extern Ayab_& Ayab;

#endif
