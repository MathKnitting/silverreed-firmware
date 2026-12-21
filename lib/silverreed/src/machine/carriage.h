#ifndef CARRIAGE_H_
#define CARRIAGE_H_

#include <Arduino.h>

enum CarriageDirection { TO_LEFT, TO_RIGHT };

// Pin modes and initial levels of the machine signals (config.h): solenoids
// off, DOB LOW. Called by setup().
void configure_machine_pins();

class CarriageState {
 public:
  bool CCP;
  bool KSL;
  bool HOK;

  /**
   * Default constructor - initializes all pins to LOW/false.
   * This is useful for testing and creating initial previous state snapshots
   * without hardware access.
   */
  CarriageState();

  /**
   * Explicit constructor with pin values.
   * Use this when you have already read the pin values and want to
   * construct a state object without re-reading from hardware.
   */
  CarriageState(bool ccp, bool ksl, bool hok);

  /**
   * Static factory method to read current state from hardware pins.
   * This is the preferred method for production code as it clearly
   * indicates that hardware I/O is occurring.
   *
   * @return CarriageState snapshot of current hardware pin states
   */
  static CarriageState read_from_pins();

  /**
   * The pattern section is defined by the point cams (magnets placed on the
   * main bed). If the carriage is between the two points (in the pattern
   * section), the KSL pin is HIGH.
   *
   * @return True if the carriage is in the pattern section.
   */
  bool is_in_pattern_section();

  /**
   * The carriage is moving if the CCP pin changed values from the previous
   * state.
   *
   * @param previous_state The state read before this one.
   * @return True if the carriage is moving.
   */
  bool is_carriage_moving(CarriageState previous_state);

  /**
   * Carriage direction is given by the HOK pin.
   * It is HIGH when the carriage is moving to the left and LOW when the
   * carriage is moving to the right.
   *
   * @return The direction of the carriage.
   */
  CarriageDirection get_direction();
};

class Carriage {
 private:
  int m_dob_state = LOW;
  int m_power_solenoid_state = LOW;
  unsigned long m_last_movement_ms;
  // Set when DOB goes HIGH (from the CCP interrupt), cleared by
  // take_dob_raised(): shown by the status LEDs.
  volatile bool m_dob_raised = false;

 public:
  Carriage();

  /**
   * Set the state of the DOB pin.
   */
  void set_dob_state(int state);

  bool is_solenoid_powered() const;

  /**
   * Whether DOB went HIGH since the last call.
   */
  bool take_dob_raised();
  void power_solenoid(int state);

  /**
   * Update the timestamp of the last carriage movement.
   * This should be called whenever the carriage is detected to be moving.
   */
  void update_last_movement();

  /**
   * Check if the carriage has been inactive for too long and turn off the
   * solenoid if necessary. This prevents unnecessary power consumption and
   * overheating when the carriage is not moving.
   */
  void check_and_shutoff_if_inactive();
};

#endif
