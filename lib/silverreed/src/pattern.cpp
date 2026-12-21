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
  this->m_buffer = nullptr;
  this->m_start_offset = 0;
  this->m_end_offset = UINT8_MAX;
}

void Pattern::set_needle_range(uint8_t start_needle, uint8_t end_needle) {
  this->m_start_offset = start_needle;
  this->m_end_offset = end_needle;
}

void Pattern::set_buffer(uint8_t* buffer) { this->m_buffer = buffer; }

bool Pattern::get_needle_state(int needle_in_pattern,
                               CarriageDirection direction) {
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
  if (direction == TO_LEFT) {
    return this->m_end_offset - needle_in_pattern;
  } else {
    return this->m_start_offset + needle_in_pattern;
  }
}

bool Pattern::read_bit_little_endian(int offset) {
  uint8_t current_byte = offset >> 3;  // Divide by BITS_PER_BYTE
  bool pixel_value =
      bitRead(this->m_buffer[current_byte], offset & BIT_INDEX_MASK);
  return pixel_value;
}
