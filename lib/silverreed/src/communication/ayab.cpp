// SPDX-License-Identifier: GPL-3.0-or-later
//
// Portions adapted from AYAB's com.cpp, modified for Silver Reed since 2025:
// Original Work Copyright 2013 Christian Obersteiner, Andreas Müller
// Modified Work Copyright 2020-3 Sturla Lange, Tom Price
// http://ayab-knitting.com
// See NOTICE.md for details.

/**
 * @file ayab.cpp
 * @brief Implementation of the Ayab communication protocol.
 * @see
 * https://manual.ayab-knitting.com/1.0/development/API/#generic-configuration
 * for interface details.
 */

#include "ayab.h"

#include <Arduino.h>

#include "config.h"
#include "debug.h"
#include "interrupt_lock.h"
#include "version.h"

Ayab_& Ayab = Ayab.getInstance();

Ayab_& Ayab_::getInstance() {
  /**
   * Get the singleton instance of Ayab.
   */
  static Ayab_ instance;
  return instance;
}

void Ayab_::init() {
  /**
   * Initialize the communications for Ayab communication
   */
  Serial.begin(SERIAL_BAUDRATE);
  Serial.setTimeout(1);

  // Not m_packetSerial.begin(): it waits until a USB host opens the port,
  // so the ESP32 would never start without a computer (issue #67).
  m_packetSerial.setStream(&Serial);
  m_packetSerial.setPacketHandler(Ayab.receive);
};

void Ayab_::set_stream(Stream* stream) {
  /**
   * Change the stream the AYAB packets are read from and written to (the USB
   * serial port by default, or the WiFi link). A packet partly received on the
   * previous stream is dropped by the CRC check.
   *
   * @param stream The new stream.
   */
  m_packetSerial.setStream(stream);
}

Stream* Ayab_::get_stream() { return m_packetSerial.getStream(); }

bool Ayab_::has_recent_packet(unsigned long timeout_ms) const {
  /**
   * Whether an AYAB packet was received in the last timeout_ms.
   */
  return m_packet_received && millis() - m_last_packet_ms < timeout_ms;
}

void Ayab_::receive(const uint8_t* buffer, size_t size) {
  /**
   * Receive a packet from the serial port and process it.
   *
   * This function is called by the PacketSerial library when a full packet
   * has been received.
   *
   * @param buffer The buffer containing the packet.
   * @param size The size of the packet.
   */
  // Ignore empty packets (sliplib in Python emits END bytes at the start of
  // packets)
  if (size <= 0) {
    return;
  }
  Ayab.m_packet_received = true;
  Ayab.m_last_packet_ms = millis();
  switch (buffer[0]) {
    case static_cast<uint8_t>(AYAB_API::reqInfo):
      Ayab.reqInfo(buffer, size);
      break;

    case static_cast<uint8_t>(AYAB_API::reqStart):
      Ayab.reqStart(buffer, size);
      break;

    case static_cast<uint8_t>(AYAB_API::cnfLine):
      Ayab.cnfLine(buffer, size);
      break;

    case static_cast<uint8_t>(AYAB_API::reqTest):
      Ayab.reqTest(buffer, size);
      break;

    case static_cast<uint8_t>(AYAB_API::reqInit):
      Ayab.reqInit(buffer, size);
      break;

    case static_cast<uint8_t>(AYAB_API::helpCmd):
      Ayab.helpCmd(buffer, size);
      break;

    case static_cast<uint8_t>(AYAB_API::sendCmd):
      Ayab.sendCmd(buffer, size);
      break;

    case static_cast<uint8_t>(AYAB_API::beepCmd):
      Ayab.beepCmd(buffer, size);
      break;

    case static_cast<uint8_t>(AYAB_API::autoReadCmd):
      Ayab.readCmd(buffer, size);
      break;

    case static_cast<uint8_t>(AYAB_API::autoTestCmd):
      Ayab.autoCmd(buffer, size);
      break;

    case static_cast<uint8_t>(AYAB_API::quitCmd):
      Ayab.quitCmd(buffer, size);
      break;

    case static_cast<uint8_t>(AYAB_API::setAllCmd):
      Ayab.setCmd(buffer, size);
      break;

    default:
      break;
  };
};

void Ayab_::send(const uint8_t* buffer, size_t size) {
  /**
   * Send a packet to the serial port. (Private method)
   *
   * @param buffer The buffer containing the packet.
   * @param size The size of the packet.
   */
  m_packetSerial.send(buffer, size);
};

void Ayab_::update() {
  /**
   * Update the Ayab communication protocol.
   *
   * This function should be called to be able to get latest serial data.
   */
  m_packetSerial.update();
};

void Ayab_::reqInfo(const uint8_t* buffer, size_t size) {
  // Max. length of suffix string: 16 bytes + \0. Zeroed, so that the bytes
  // after the suffix are 0.
  uint8_t payload[22] = {};
  payload[0] = static_cast<uint8_t>(AYAB_API::cnfInfo);
  payload[1] = API_VERSION;
  // Parse semantic version numbers from FIRMWARE_VERSION string
  payload[2] = parse_version_major(FIRMWARE_VERSION);
  payload[3] = parse_version_minor(FIRMWARE_VERSION);
  payload[4] = parse_version_patch(FIRMWARE_VERSION);
  // Copy only the suffix (metadata WITHOUT separator) to suffix field (bytes
  // 5-21) For "1.3.2-dirty", get_version_suffix returns "dirty" (not "-dirty")
  // For "1.3.2", get_version_suffix returns ""
  // For "indev", get_version_suffix returns "indev"
  // AYAB client will reconstruct as: major.minor.patch + suffix
  const char* suffix = get_version_suffix(FIRMWARE_VERSION);
  strncpy((char*)payload + 5, suffix, 16);
  send(payload, 22);
};

void Ayab_::reqStart(const uint8_t* buffer, size_t size) {
  if (size < 5U) {
    // Need 5 bytes from buffer below.
    send_cnfStart(ErrorCode::EXPECTED_LONGER_MESSAGE);
    return;
  }

  uint8_t start_needle = buffer[1];
  uint8_t stop_needle = buffer[2];
  auto continuous_reporting_enabled =
      static_cast<bool>(buffer[3] & CONTINUOUS_REPORTING_FLAG);
  auto beeper_enabled = static_cast<bool>(buffer[3] & BEEPER_ENABLED_FLAG);

  uint8_t crc8 = buffer[4];
  // Check crc on bytes 0-4 of buffer.
  if (crc8 != CRC8(buffer, 4)) {
    send_cnfStart(ErrorCode::CHECKSUM_ERROR);
    return;
  }

  // GlobalBeeper::init(beeperEnabled);
  // memset(_b, 0xFF, MAX_LINE_BUFFER_LEN);
  switch (KnittingProcess.start_knitting(start_needle, stop_needle,
                                         continuous_reporting_enabled,
                                         beeper_enabled)) {
    case StartResult::Started:
      send_cnfStart(ErrorCode::SUCCESS);
      break;
    case StartResult::InvalidNeedleRange:
      send_cnfStart(ErrorCode::NEEDLE_VALUE_INVALID);
      break;
    case StartResult::WrongState:
      send_cnfStart(ErrorCode::WRONG_MACHINE_STATE);
      break;
  }
}

void Ayab_::send_cnfStart(ErrorCode error_code) {
  uint8_t payload[2];
  payload[0] = static_cast<uint8_t>(AYAB_API::cnfStart);
  payload[1] = static_cast<uint8_t>(error_code);
  send(payload, 2);
}

void Ayab_::cnfLine(const uint8_t* buffer, size_t size) {
  /**
   * Receive a line of the pattern: {cnfLine, line number, color, flags,
   * pixel data, CRC8}. The pixel data holds 1 bit per needle; its length is
   * ceil(needle count / 8) bytes and is taken from the message size, so the
   * firmware works with any machine width up to MAX_LINE_BUFFER_LEN * 8
   * needles.
   */
  if (size <= CNF_LINE_OVERHEAD_LEN) {
    DEBUG_PRINTLN("cnfLine: message too short");
    return;
  }
  size_t data_len = size - CNF_LINE_OVERHEAD_LEN;
  if (data_len > MAX_LINE_BUFFER_LEN) {
    DEBUG_PRINTLN("cnfLine: message too long");
    return;
  }

  // Check the CRC before touching the line buffer, which the pattern may be
  // reading.
  uint8_t crc8 = buffer[size - 1U];
  if (crc8 != CRC8(buffer, size - 1U)) {
    DEBUG_PRINTLN("cnfLine: CRC error");
    // Note: In the future, could send a repeat request with error code
    return;
  }

  uint8_t line_number = buffer[1];
  /* uint8_t color = buffer[2];  */  // currently unused
  uint8_t flags = buffer[3];
  bool flag_last_line = static_cast<bool>(flags & LAST_LINE_FLAG);

  // Static buffer to persist beyond function scope
  // Pattern class stores pointer to this buffer
  static uint8_t line_buffer[MAX_LINE_BUFFER_LEN];

  {
    // Normally the line arrives while the carriage is outside the point cams,
    // where the CCP interrupt does not read it. If it arrives late, once the
    // carriage is back between them, the interrupt must see either the whole
    // previous line or the whole new one, never a cleared byte (issue #61).
    InterruptLock lock;
    // Clear and fill the buffer: the needles past the data are not selected
    for (uint8_t i = 0U; i < MAX_LINE_BUFFER_LEN; i++) {
      line_buffer[i] = 0;
    }

    for (size_t i = 0U; i < data_len; i++) {
      // Values have to be inverted because of needle states
      line_buffer[i] = ~buffer[i + CNF_LINE_HEADER_LEN];
    }
  }

  KnittingProcess.set_next_line(line_number, flag_last_line, line_buffer,
                                static_cast<uint8_t>(data_len));
  return;
}

void Ayab_::sendReqLine(uint8_t line) {
  uint8_t payload[2];
  payload[0] = static_cast<uint8_t>(AYAB_API::reqLine);
  payload[1] = line;
  send(payload, 2);
}

void Ayab_::reqTest(const uint8_t* buffer, size_t size) {
  // TODO
  return;
}
void Ayab_::reqInit(const uint8_t* buffer, size_t size) {
  /**
   * reqInit: {0x05, machine type, crc8}. The knitting process waits for the
   * carriage only if the message is valid and the machine type is a Silver
   * Reed one (see MachineType in knitting.h); cnfInit gives the error code
   * otherwise (issue #93).
   */
  if (size != REQ_INIT_LEN) {
    send_cnfInit(InitErrorCode::INCORRECT_LENGTH);
    return;
  }
  if (buffer[2] != CRC8(buffer, 2)) {
    send_cnfInit(InitErrorCode::CHECKSUM_ERROR);
    return;
  }
  bool ok = KnittingProcess.init(buffer[1]);
  send_cnfInit(ok ? InitErrorCode::SUCCESS : InitErrorCode::INVALID_ARGUMENTS);
}

void Ayab_::send_cnfInit(InitErrorCode error_code) {
  uint8_t payload[2];
  payload[0] = static_cast<uint8_t>(AYAB_API::cnfInit);
  payload[1] = static_cast<uint8_t>(error_code);
  send(payload, 2);
}

void Ayab_::reqQuit(const uint8_t* buffer, size_t size) {
  // TODO
  return;
}
void Ayab_::helpCmd(const uint8_t* buffer, size_t size) {
  // TODO
  return;
}
void Ayab_::sendCmd(const uint8_t* buffer, size_t size) {
  // TODO
  return;
}
void Ayab_::beepCmd(const uint8_t* buffer, size_t size) {
  // TODO
  return;
}
void Ayab_::readCmd(const uint8_t* buffer, size_t size) {
  // TODO
  return;
}
void Ayab_::autoCmd(const uint8_t* buffer, size_t size) {
  // TODO
  return;
}
void Ayab_::testCmd(const uint8_t* buffer, size_t size) {
  // TODO
  return;
}
void Ayab_::quitCmd(const uint8_t* buffer, size_t size) {
  // TODO
  return;
}
void Ayab_::setCmd(const uint8_t* buffer, size_t size) {
  // TODO
  return;
}

void Ayab_::sendIndState(CarriageDirection direction) {
  uint16_t left_hall_value = 0;
  uint16_t right_hall_value = 0;
  // `payload` will be allocated on stack since length is compile-time constant

  uint8_t carriage_direction = direction == TO_LEFT ? 0x00 : 0x01;

  uint8_t payload[10] = {
      static_cast<uint8_t>(AYAB_API::indState),
      static_cast<uint8_t>(0x00),  // O for ready, other valure otherwise
      static_cast<uint8_t>(
          0x00),  // todo Finite State Machine state GlobalFsm::getState()
      highByte(left_hall_value),
      lowByte(left_hall_value),
      highByte(right_hall_value),
      lowByte(right_hall_value),
      static_cast<uint8_t>(0x00),  // Only Knit carriage supported for now
      0x00,                        // carriage position (needle number) TODO
      carriage_direction,          // 0 left, 1 right
  };
  send(static_cast<uint8_t*>(payload), 10);
}

uint8_t Ayab_::CRC8(const uint8_t* buffer, size_t len) const {
  /**
   * Calculate the CRC8 of a buffer.
   *
   * From AYAB, based on
   * https://www.leonardomiliani.com/en/2013/un-semplice-crc8-per-arduino/
   *
   * CRC-8 - based on the CRC8 formulas by Dallas/Maxim
   * code released under the terms of the GNU GPL 3.0 license
   */
  uint8_t crc = 0x00U;

  while (len--) {
    uint8_t extract = *buffer;
    buffer++;

    for (uint8_t tempi = BITS_PER_BYTE; tempi; tempi--) {
      uint8_t sum = (crc ^ extract) & 0x01U;
      crc >>= 1U;

      if (sum) {
        crc ^= CRC8_POLYNOMIAL;
      }
      extract >>= 1U;
    }
  }
  return crc;
}
