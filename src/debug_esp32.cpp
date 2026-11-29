/**
 * Diagnostic firmware for the ESP32-C3 board (env: debug_esp32).
 *
 * Minimal knitting loop with no AYAB communication:
 * selects one needle out of two inside the point CAMs (KSL), so a missed or
 * extra CCP edge shows up as two identical adjacent stitches.
 *
 * Needles are counted on the CCP rising edge interrupt, like the production
 * firmware on ESP32 (see KnittingProcess_::on_ccp_rising()):
 * - in the pattern section (KSL HIGH), count the needle and set DOB,
 * - at the first CCP rising edge with KSL LOW while a row is being knitted,
 *   the row is finished.
 *
 * At the end of each row, a line is printed on the USB serial port (only
 * while the carriage is out of the pattern section):
 *   row=12 dir=TO_RIGHT needles=60
 * Use "Upload and Monitor" to read it.
 */
#ifdef DEBUG_ESP32

#include <Arduino.h>

#include "config.h"

namespace {

const unsigned long SERIAL_BAUDRATE = 115200;

volatile int needle_index = CARRIAGE_OFF_PATTERN;
volatile unsigned long last_movement_ms = 0;
bool solenoid_powered = false;

// End-of-row report, written by the interrupt, read by loop().
volatile bool row_ready = false;
volatile int row_needles = 0;
volatile bool row_hok = false;
unsigned long row_number = 0;

void set_solenoid_power(bool on) {
  if (solenoid_powered == on) return;
  solenoid_powered = on;
  digitalWrite(PinsCorrespondance::SOLENOID_POWER, on ? HIGH : LOW);
}

void manage_solenoid_power() {
  // On while the carriage moves, off after inactivity.
  unsigned long now = millis();
  set_solenoid_power(now - last_movement_ms < SOLENOID_INACTIVITY_TIMEOUT_MS);
}

void IRAM_ATTR on_ccp_rising() {
  /*
   * Called on each CCP rising edge (start of a needle).
   */
  last_movement_ms = millis();
  bool ksl = digitalRead(PinsCorrespondance::KSL);

  if (ksl == HIGH) {
    needle_index = needle_index + 1;
    // One needle out of two.
    digitalWrite(PinsCorrespondance::DOB, (needle_index % 2) ? HIGH : LOW);
  } else if (needle_index != CARRIAGE_OFF_PATTERN) {
    // First needle after the pattern section: the row is finished.
    row_needles = needle_index + 1;
    row_hok = digitalRead(PinsCorrespondance::HOK);
    row_ready = true;
    needle_index = CARRIAGE_OFF_PATTERN;
    digitalWrite(PinsCorrespondance::DOB, LOW);
  }
}

void report_row() {
  // Only print outside the pattern section, so that the USB traffic happens
  // while no needle is being selected.
  if (!row_ready || needle_index != CARRIAGE_OFF_PATTERN) return;
  row_ready = false;
  row_number++;

  Serial.print("row=");
  Serial.print(row_number);
  // Same convention as CarriageState::get_direction(): HOK HIGH = to left.
  Serial.print(row_hok ? " dir=TO_LEFT" : " dir=TO_RIGHT");
  Serial.print(" needles=");
  Serial.println(row_needles);
}

}  // namespace

void setup() {
  pinMode(PinsCorrespondance::ND1, INPUT_PULLUP);
  pinMode(PinsCorrespondance::KSL, INPUT_PULLUP);
  pinMode(PinsCorrespondance::DOB, OUTPUT);
  pinMode(PinsCorrespondance::CCP, INPUT_PULLUP);
  pinMode(PinsCorrespondance::HOK, INPUT_PULLUP);
  pinMode(PinsCorrespondance::SOLENOID_POWER, OUTPUT);

  digitalWrite(PinsCorrespondance::DOB, LOW);
  digitalWrite(PinsCorrespondance::SOLENOID_POWER, LOW);

  Serial.begin(SERIAL_BAUDRATE);
  // Never block on USB writes when no monitor is connected.
  Serial.setTxTimeoutMs(0);

  // Start with the solenoids off until the carriage moves.
  last_movement_ms = millis() - SOLENOID_INACTIVITY_TIMEOUT_MS;

  attachInterrupt(digitalPinToInterrupt(PinsCorrespondance::CCP), on_ccp_rising,
                  RISING);
  Serial.println("debug_esp32: one needle out of two, CCP interrupt");
}

void loop() {
  manage_solenoid_power();
  report_row();
}

#endif  // DEBUG_ESP32
