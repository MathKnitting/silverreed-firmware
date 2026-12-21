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

CarriageState::CarriageState() : CCP(false), KSL(false), HOK(false) {}

CarriageState::CarriageState(bool ccp, bool ksl, bool hok)
    : CCP(ccp), KSL(ksl), HOK(hok) {}

CarriageState CarriageState::read_from_pins() {
  bool ccp = digitalRead(pins::CCP);
  bool ksl = digitalRead(pins::KSL);
  bool hok = digitalRead(pins::HOK);

  return CarriageState(ccp, ksl, hok);
}

CarriageDirection CarriageState::get_direction() {
  return this->HOK == HIGH ? TO_LEFT : TO_RIGHT;
}

bool CarriageState::is_in_pattern_section() { return this->KSL == HIGH; }

bool CarriageState::is_carriage_moving(CarriageState previous_state) {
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
  if (this->m_dob_state == state) return;

  this->m_dob_state = state;
  digitalWrite(pins::DOB, state);
  if (state == HIGH) {
    this->m_dob_raised = true;
  }
}

bool Carriage::take_dob_raised() {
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

void Carriage::update_last_movement() { this->m_last_movement_ms = millis(); }

void Carriage::check_and_shutoff_if_inactive() {
  if (!this->is_solenoid_powered()) {
    return;  // Already off, nothing to do
  }

  unsigned long current_time = millis();
  unsigned long elapsed = current_time - this->m_last_movement_ms;

  if (elapsed >= SOLENOID_INACTIVITY_TIMEOUT_MS) {
    this->power_solenoid(LOW);
  }
}
