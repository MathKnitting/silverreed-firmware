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

  // Default constructor - initializes all pins to LOW
  // Useful for testing and creating previous state snapshots
  CarriageState();

  // Explicit constructor with pin values
  // Use this when you have already read the pin values
  CarriageState(bool ccp, bool ksl, bool hok);

  // Static factory method to read current state from hardware pins
  // This is the preferred method for production code
  static CarriageState read_from_pins();

  bool is_in_pattern_section();
  bool is_carriage_moving(CarriageState previous_state);
  CarriageDirection get_direction();
};

class Carriage {
 private:
  int DOB_state = LOW;
  int power_solenoid_state = LOW;
  unsigned long last_carriage_movement_time;
  // Set when DOB goes HIGH (from the CCP interrupt), cleared by
  // take_DOB_raised(): shown by the status LEDs.
  volatile bool DOB_raised = false;

 public:
  Carriage();

  void set_DOB_state(int state);

  bool is_solenoid_powered() const;
  bool take_DOB_raised();
  void power_solenoid(int state);
  void update_last_movement();
  void check_and_shutoff_if_inactive();
};

#endif
