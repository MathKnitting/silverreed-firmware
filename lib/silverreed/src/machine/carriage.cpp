#include "carriage.h"

#include "Arduino.h"
#include "config.h"

void configure_machine_pins() {
  pinMode(pins::ND1, INPUT_PULLUP);  // not used for now
  pinMode(pins::KSL, INPUT_PULLUP);
  pinMode(pins::DOB, OUTPUT);
  pinMode(pins::CCP, INPUT_PULLUP);
  pinMode(pins::HOK, INPUT_PULLUP);
  pinMode(pins::SOLENOID_POWER, OUTPUT);

  digitalWrite(pins::DOB, LOW);
  digitalWrite(pins::SOLENOID_POWER, LOW);
}

CarriageState::CarriageState() : CCP(false), KSL(false), HOK(false) {
  /*
   * Default constructor - initializes all pins to LOW/false.
   * This is useful for testing and creating initial previous state snapshots
   * without hardware access.
   */
}

CarriageState::CarriageState(bool ccp, bool ksl, bool hok)
    : CCP(ccp), KSL(ksl), HOK(hok) {
  /*
   * Explicit constructor with pin values.
   * Use this when you have already read the pin values and want to
   * construct a state object without re-reading from hardware.
   */
}

CarriageState CarriageState::read_from_pins() {
  /*
   * Static factory method to read current state from hardware pins.
   * This is the preferred method for production code as it clearly
   * indicates that hardware I/O is occurring.
   *
   * @return CarriageState snapshot of current hardware pin states
   */
  bool ccp = digitalRead(pins::CCP);
  bool ksl = digitalRead(pins::KSL);
  bool hok = digitalRead(pins::HOK);

  return CarriageState(ccp, ksl, hok);
}

CarriageDirection CarriageState::get_direction() {
  /*
  Carriage direction is given by the HOK pin.
  It is HIGH when the carriage is moving to the left and LOW when the carriage
  is moving to the right.

  @return The direction of the carriage.
  */
  return this->HOK == HIGH ? TO_LEFT : TO_RIGHT;
}

bool CarriageState::is_in_pattern_section() {
  /*
  * The pattern section is defined by the point cams (magnets placed on the main
  bed).
  * If the carriage is between the two points (in the pattern section), the KSL
  pin is HIGH.

  * @return True if the carriage is in the pattern section.
  */
  return this->KSL == HIGH;
}

bool CarriageState::is_carriage_moving(CarriageState previous_state) {
  /*
   * The carriage is moving if the CCP pin changed values from the previous
   * state.
   *
   * @param True if the carriage is moving.
   */
  return previous_state.CCP != this->CCP;
}

Carriage::Carriage() {
  // Force initial solenoid state to LOW for safety
  digitalWrite(pins::SOLENOID_POWER, LOW);
  // Match the stored DOB state (LOW): otherwise, after a reset, DOB can stay
  // HIGH and set_dob_state(LOW) does nothing (issue #63).
  digitalWrite(pins::DOB, LOW);
  this->m_last_movement_ms = millis();
}

void Carriage::set_dob_state(int state) {
  /*
   * Set the state of the DOB pin.
   */
  if (this->m_dob_state == state) return;

  this->m_dob_state = state;
  digitalWrite(pins::DOB, state);
  if (state == HIGH) {
    this->m_dob_raised = true;
  }
}

bool Carriage::take_dob_raised() {
  /*
   * Whether DOB went HIGH since the last call.
   */
  const bool raised = this->m_dob_raised;
  this->m_dob_raised = false;
  return raised;
}

bool Carriage::is_solenoid_powered() const {
  return this->m_power_solenoid_state == HIGH;
}

void Carriage::power_solenoid(int state) {
  if (this->m_power_solenoid_state == state) {
    return;
  }

  this->m_power_solenoid_state = state;
  digitalWrite(pins::SOLENOID_POWER, state);
}

void Carriage::update_last_movement() {
  /*
   * Update the timestamp of the last carriage movement.
   * This should be called whenever the carriage is detected to be moving.
   */
  this->m_last_movement_ms = millis();
}

void Carriage::check_and_shutoff_if_inactive() {
  /*
   * Check if the carriage has been inactive for too long and turn off the
   * solenoid if necessary. This prevents unnecessary power consumption and
   * overheating when the carriage is not moving.
   */
  if (!this->is_solenoid_powered()) {
    return;  // Already off, nothing to do
  }

  unsigned long current_time = millis();
  unsigned long elapsed = current_time - this->m_last_movement_ms;

  if (elapsed >= SOLENOID_INACTIVITY_TIMEOUT_MS) {
    this->power_solenoid(LOW);
  }
}
