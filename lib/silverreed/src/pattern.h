/**
 * @file pattern.h
 * @brief Pattern class for handling the pattern buffer and conversions to
 * needle.
 */
#ifndef PATTERN_H_
#define PATTERN_H_

#include "Arduino.h"
#include "machine/carriage.h"

class Pattern {
 private:
  int m_start_offset;
  int m_end_offset;
  uint8_t* m_buffer;

 public:
  /**
   * Init the pattern with default values.
   * By default, the needle range is the widest one reqStart can give (needles
   * 0 to 255). The buffer pointer is initialized to nullptr and must be set
   * via set_buffer() before calling get_needle_state().
   */
  Pattern();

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
  bool get_needle_state(int needle_in_pattern, CarriageDirection direction);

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
  bool read_bit_little_endian(int offset);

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
  int needle_index(int needle_in_pattern, CarriageDirection direction);

  /**
   * Set the range of needles for the pattern.
   *
   * @param start_needle The first needle of the pattern.
   * @param end_needle The last needle of the pattern.
   */
  void set_needle_range(uint8_t start_needle, uint8_t end_needle);

  /**
   * Set the buffer of the pattern.
   *
   * @param buffer The buffer of the pattern.
   */
  void set_buffer(uint8_t* buffer);
  uint8_t* get_buffer() const { return m_buffer; }
  int get_start_offset() const { return m_start_offset; }
  int get_end_offset() const { return m_end_offset; }
  bool is_buffer_set() const { return m_buffer != nullptr; }
};

#endif
