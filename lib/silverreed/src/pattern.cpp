// SPDX-License-Identifier: GPL-3.0-or-later
//
// Portions adapted from AYAB's knitter.cpp.
// Modified for Silver Reed since 2025.
//
// Original Work Copyright 2013-2015 Christian Obersteiner, Andreas Müller
// Modified Work Copyright 2020-3 Sturla Lange, Tom Price
// http://ayab-knitting.com
// See NOTICE.md for details.

#include "pattern.h"

#include "Arduino.h"
#include "config.h"
#include "debug.h"

Pattern::Pattern() {
  /**
   * Init the pattern with default values.
   * By default, the needle range is the widest one reqStart can give (needles
   * 0 to 255). The buffer pointer is initialized to nullptr and must be set
   * via set_buffer() before calling get_needle_state().
   */
  this->m_buffer = nullptr;
  this->m_start_offset = 0;
  this->m_end_offset = UINT8_MAX;
}

void Pattern::set_needle_range(uint8_t start_needle, uint8_t end_needle) {
  /**
   * Set the range of needles for the pattern.
   *
   * @param start_needle The first needle of the pattern.
   * @param end_needle The last needle of the pattern.
   */
  this->m_start_offset = start_needle;
  this->m_end_offset = end_needle;
}

void Pattern::set_buffer(uint8_t* buffer) {
  /**
   * Set the buffer of the pattern.
   *
   * @param buffer The buffer of the pattern.
   */
  this->m_buffer = buffer;
}

bool Pattern::get_needle_state(int needle_in_pattern,
                               CarriageDirection direction) {
  /**
   * Get the state of a needle in the pattern.
   * The needle is given by its index in the pattern.
   *
   * @param needle_in_pattern The index of the needle in the pattern. (From 0 to
   * the len of the pattern)
   * @param direction The direction of the carriage to choose the correct side
   * of the pattern.
   * @return The state of the needle, or false if no line has been received
   * yet (the buffer is not set) or if the needle is outside the needle range.
   */
  if (!this->is_buffer_set()) {
    // The carriage can reach the pattern section before the first line
    // arrives: do not select the needle (issue #59).
    return false;
  }
  int needle_offset = needle_index(needle_in_pattern, direction);
  if (needle_offset < this->m_start_offset ||
      needle_offset > this->m_end_offset) {
    // The pattern section set by the point cams is wider than the needle
    // range: do not select the needle, and never read outside the line.
    return false;
  }
  return read_bit_little_endian(needle_offset);
}

int Pattern::needle_index(int needle_in_pattern, CarriageDirection direction) {
  /**
   * Get the index of the needle in the buffer.
   * The needle is given by its index in the pattern.
   * The index is the offset in the buffer.
   * The index is calculated from the start of the buffer.
   *
   * @param needle_in_pattern The index of the needle in the pattern. (From 0 to
   * the len of the pattern)
   * @param direction The direction of the carriage to choose the correct side
   * of the pattern.
   * @return The index of the needle in the buffer.
   */
  if (direction == TO_LEFT) {
    return this->m_end_offset - needle_in_pattern;
  } else {
    return this->m_start_offset + needle_in_pattern;
  }
}

bool Pattern::read_bit_little_endian(int offset) {
  /**
   * Read a bit in the buffer.
   * The bit is given by its offset in the buffer.
   * The offset is the number of bits from the start of the buffer.
   *
   * @param offset The offset of the bit in the buffer.
   * @return The value of the bit.
   *
   * @warning This function does not validate that the buffer is set.
   * The caller must ensure set_buffer() was called before using this function.
   */
  uint8_t current_byte = offset >> 3;  // Divide by BITS_PER_BYTE
  bool pixel_value =
      bitRead(this->m_buffer[current_byte], offset & BIT_INDEX_MASK);
  return pixel_value;
}
