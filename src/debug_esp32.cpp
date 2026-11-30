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
 *
 * When the carriage stops after a pass, the start of this pass is printed:
 *   start hok=0001111111111111 edges_before_ksl=23
 * - hok: HOK at each of the first CCP rising edges (1 = to left). It shows
 *   how many needles HOK needs to give the new direction.
 * - edges_before_ksl: CCP rising edges before the pattern section (-1 if it
 *   was not reached).
 * A new pass is only detected after a pause of the carriage: wait for this
 * line before moving the carriage again.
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

// Start of the pass, written by the interrupt, read by loop().
const unsigned long PASS_PAUSE_MS = 1000;
const int TRACE_LEN = 16;
volatile bool trace_hok[TRACE_LEN];
volatile int trace_edges = 0;
volatile int edges_before_ksl = -1;
volatile bool trace_pending = false;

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

void IRAM_ATTR trace_pass_start(unsigned long now, bool ksl) {
  /*
   * Record HOK at the first CCP rising edges of a pass.
   */
  if (now - last_movement_ms >= PASS_PAUSE_MS) {
    trace_edges = 0;
    edges_before_ksl = -1;
    trace_pending = true;
  }
  if (ksl == HIGH && edges_before_ksl < 0) edges_before_ksl = trace_edges;
  if (trace_edges < TRACE_LEN) {
    trace_hok[trace_edges] = digitalRead(PinsCorrespondance::HOK);
  }
  trace_edges = trace_edges + 1;
}

void IRAM_ATTR on_ccp_rising() {
  /*
   * Called on each CCP rising edge (start of a needle).
   */
  unsigned long now = millis();
  bool ksl = digitalRead(PinsCorrespondance::KSL);
  trace_pass_start(now, ksl);
  last_movement_ms = now;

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

void report_pass_start() {
  // Only print once the carriage is stopped, out of the pattern section.
  if (!trace_pending || needle_index != CARRIAGE_OFF_PATTERN) return;
  if (millis() - last_movement_ms < PASS_PAUSE_MS) return;
  trace_pending = false;

  Serial.print("start hok=");
  for (int i = 0; i < trace_edges && i < TRACE_LEN; i++) {
    Serial.print(trace_hok[i] ? '1' : '0');
  }
  Serial.print(" edges_before_ksl=");
  Serial.println(edges_before_ksl);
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
  report_pass_start();
}

#endif  // DEBUG_ESP32
