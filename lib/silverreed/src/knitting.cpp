#include "knitting.h"

#include "communication/ayab.h"
#include "config.h"
#include "debug.h"
#include "interrupt_lock.h"
#include "pattern.h"

KnittingProcess_& KnittingProcess = KnittingProcess.getInstance();

KnittingProcess_& KnittingProcess_::getInstance() {
  static KnittingProcess_ instance;
  return instance;
}

void KnittingProcess_::reset() {
  /**
   * Reset the knitting process to initial state.
   */
  this->clear();
  DEBUG_WAIT_START();
}

void KnittingProcess_::clear() {
  /**
   * Put the knitting process back to its initial state (Idle, no line, no
   * needle range, solenoids off). Unlike reset(), it never calls init(), so
   * that init() can call it (DEBUG_WAIT_START() calls init() in debug builds).
   */
  {
    // Idle first: the CCP interrupt does nothing in Idle.
    InterruptLock lock;
    this->knitting_state = Idle;
    this->current_row = 0;
    this->current_stitch = 0;
    this->start_needle = 0;
    this->end_needle = 0;
    this->pattern = Pattern();
    this->current_needle_index = CARRIAGE_OFF_PATTERN;
    this->line_request_pending = false;
    this->line_requested = false;
    this->start_edge_count = 0;
    this->ind_state_pending = false;
  }
  // Outside the lock, as Carriage() and power_solenoid() call digitalWrite():
  // the interrupt does not use the carriage in Idle.
  this->carriage = Carriage();
  this->carriage.power_solenoid(LOW);
}

uint8_t machine_needle_count(MachineType machine_type) {
  switch (machine_type) {
    case MachineType::SK_FINE_GAUGE:
      return 250U;
    case MachineType::SK_MID_GAUGE:
      return 150U;
    case MachineType::SK_BULKY:
      return 110U;
    case MachineType::SK500:
    case MachineType::SK_STANDARD_GAUGE:
    default:
      return 200U;
  }
}

bool KnittingProcess_::init(uint8_t machine_type) {
  /**
   * Initialize the knitting process.
   * This function is called when Ayab sends a request to initialize the
   * knitting process (reqInit).
   *
   * @param machine_type The AYAB machine type (MachineType values).
   * @return true if initialization succeeded, false if the machine type is
   * not a Silver Reed one (Brother types are accepted for now, see
   * ACCEPT_BROTHER_MACHINE_TYPES): the knitting process then stays Idle.
   */
  // Always start from a clean state, even when Idle: a pattern that finished
  // normally must not leave its row or line to the next one (issue #60).
  this->clear();

  if (ACCEPT_BROTHER_MACHINE_TYPES &&
      machine_type <= LAST_BROTHER_MACHINE_TYPE) {
    machine_type = static_cast<uint8_t>(MachineType::SK_STANDARD_GAUGE);
  }
  if (machine_type < FIRST_SILVER_REED_MACHINE_TYPE ||
      machine_type > LAST_SILVER_REED_MACHINE_TYPE) {
    DEBUG_PRINTLN("reqInit: not a Silver Reed machine type");
    return false;
  }
  this->machine_type = static_cast<MachineType>(machine_type);

  DEBUG_PRINTLN("Initializing knitting process");
  {
    // Last: the CCP interrupt starts counting edges in WaitingStart.
    InterruptLock lock;
    this->knitting_state = WaitingStart;
  }

  return true;
}

StartResult KnittingProcess_::start_knitting(uint8_t start_needle,
                                             uint8_t end_needle,
                                             bool continuous_reporting_enabled,
                                             bool beeper_enabled) {
  /**
   * Start the knitting process.
   * This function is called when Ayab sends a request to start the knitting
   * process (reqStart).
   *
   * The range must fit in the needle count of the machine type given by
   * reqInit. Each line must also cover end_needle, see set_next_line().
   *
   * @param start_needle The first needle of the pattern.
   * @param end_needle The last needle of the pattern.
   * @param continuous_reporting_enabled If the continuous reporting is enabled.
   * TODO UNUSED
   * @param beeper_enabled If the beeper is enabled. TODO UNUSED
   * @return Started, WrongState if no valid reqInit came before (not in
   * WaitingStart), or InvalidNeedleRange.
   */
  // Only allow starting from WaitingStart state: before it, the machine type,
  // and so the needle count, is not known.
  if (this->knitting_state != WaitingStart) {
    DEBUG_PRINTLN("Cannot start: not in WaitingStart state");
    return StartResult::WrongState;
  }

  if (end_needle < start_needle) {
    DEBUG_PRINTLN("Invalid needle range: end < start");
    return StartResult::InvalidNeedleRange;
  }

  if (end_needle >= machine_needle_count(this->machine_type)) {
    DEBUG_PRINTLN("Invalid needle range: exceeds the machine");
    return StartResult::InvalidNeedleRange;
  }

  {
    // The CCP interrupt reads the needle range in Knitting: set it first.
    InterruptLock lock;
    this->start_needle = start_needle;
    this->end_needle = end_needle;
    this->pattern.set_needle_range(start_needle, end_needle);
    this->knitting_state = Knitting;
  }
  return StartResult::Started;
}

void KnittingProcess_::start_knitting_if_carriage_moves() {
  /**
   * Start the knitting process if the carriage moves.
   * This function is called when the knitting process is in the WaitingStart
   * state.
   * The CCP rising edges are counted by on_ccp_rising(), from the CCP
   * interrupt, so that none is missed when loop() is delayed. After
   * START_CCP_RISING_EDGES edges, this function sends the carriage direction
   * to ayab, which then starts the knitting process. AYAB only uses this first
   * direction and alternates it at each row, so it must not be sent before HOK
   * is up to date. The direction is sent again at each following needle until
   * ayab answers.
   *
   * NOTE: With this method, if the carriage first moves in the wrong direction,
   * it can cause issues on Ayab side because it will get a wrong information.
   */
  if (!this->ind_state_pending) {
    return;
  }
  this->ind_state_pending = false;

  DEBUG_PRINTLN("Carriage moving, start knitting");
  Ayab.getInstance().sendIndState(this->start_direction);
  this->carriage.power_solenoid(HIGH);
}

void KnittingProcess_::set_next_line(uint8_t line_number, bool last_line_flag,
                                     uint8_t* line, uint8_t line_len) {
  /**
   * Set the next line of the pattern.
   * This function is called when Ayab sends a line of the pattern (cnfLine).
   *
   * @param line_number The number of the line.
   * @param last_line_flag If the line is the last line of the pattern.
   * @param line The buffer of the line.
   * @param line_len The number of pixel data bytes in the line. A line too
   * short to hold end_needle is ignored.
   *
   * @warning This function assumes the knitting process is in a valid state
   * (WaitingStart or Knitting). It should only be called in response to
   * reqLine requests.
   */
  if (this->knitting_state != WaitingStart &&
      this->knitting_state != Knitting) {
    DEBUG_PRINTLN("set_next_line: invalid state");
    return;
  }

  if (last_line_flag) {
    // Ayab sends one row in advance for brother knitting (preparation row)
    // So when we get the last_line_flag, it means the knitting is already
    // finished. Return right away, so that this line and its row are not
    // kept for the next pattern (issue #60).
    this->reset();
    return;
  }

  if (line == nullptr) {
    DEBUG_PRINTLN("set_next_line: null buffer");
    return;
  }

  if (static_cast<unsigned int>(line_len) * BITS_PER_BYTE <= this->end_needle) {
    DEBUG_PRINTLN("set_next_line: line too short for the needle range");
    return;
  }

  {
    // The CCP interrupt reads the row and the line while knitting.
    InterruptLock lock;
    this->current_row = line_number + 1;
    this->line_requested = false;
    this->pattern.set_buffer(line);
    this->is_last_line = last_line_flag;
  }
  return;
}

void KnittingProcess_::request_line(uint8_t line) {
  /**
   * Ask AYAB for a line, and note when, for the status LEDs.
   */
  Ayab.sendReqLine(line);
  this->line_requested = true;
  this->line_request_time = millis();
}

void KnittingProcess_::knitting_loop() {
  /**
   * The main loop of the knitting process.
   * This function is called in the main loop().
   * It handles the knitting process state machine.
   */

  // To avoid any incoherence, we always get the current state of the carriage
  // at the beginning of the loop. This state will be used every time we need to
  // read carriage state during this iteration.
  CarriageState current_carriage_state = CarriageState::read_from_pins();

  // Track carriage movement and manage solenoid power
  bool carriage_is_moving =
      current_carriage_state.is_carriage_moving(this->previousCarriageState);

  switch (knitting_state) {
    case Idle:
      // nothing to do in this case
      break;

    case WaitingStart: {
      // Waiting for the carriage to move to start the knitting process
      this->start_knitting_if_carriage_moves();
      if (carriage_is_moving) {
        this->carriage.update_last_movement();
      }
      // The solenoid power is turned on above when the carriage moves: turn it
      // off if reqStart never arrives and the carriage stops (issue #64). It
      // is turned on again at the next needle.
      this->carriage.check_and_shutoff_if_inactive();
      break;
    }
    case Knitting: {
      // Knitting mode

      // Track movement and update timestamp
      if (carriage_is_moving) {
        this->carriage.update_last_movement();
        // If solenoid was turned off due to inactivity, turn it back on
        if (!this->carriage.is_solenoid_powered()) {
          this->carriage.power_solenoid(HIGH);
        }
      }

      // Check for inactivity timeout and turn off solenoid if necessary
      this->carriage.check_and_shutoff_if_inactive();

      // Always request the first row when the knitting process starts
      if (this->current_row == 0) {
        DEBUG_PRINTLN("Requesting first row");
        this->request_line(0);
        // Increment the row here, otherwise the next loop iteration requests
        // the first row again if AYAB has not sent it yet. The CCP interrupt
        // reads the row.
        {
          InterruptLock lock;
          this->current_row++;
        }
        break;
      }

      // Needles are counted in on_ccp_rising(), called from the CCP
      // interrupt; only the line request, which uses the serial port, is done
      // here.
      if (this->line_request_pending) {
        this->line_request_pending = false;
        this->request_line(this->current_row);
      }
      break;
    }
    default:
      break;
  }

  // Update the previous carriage to be able to do states comparisons
  this->previousCarriageState = current_carriage_state;
}

// The handler is not put in IRAM: on_ccp_rising() and the Arduino
// digitalRead()/digitalWrite() it calls are in flash. This is safe because
// the Arduino core installs the GPIO interrupt service without
// ESP_INTR_FLAG_IRAM (CONFIG_ARDUINO_ISR_IRAM is not set): the interrupt is
// held while the flash cache is off (NVS writes) and runs when it is back on.
static void ccp_rising_isr() { KnittingProcess.on_ccp_rising(); }

void KnittingProcess_::attach_ccp_interrupt() {
  /**
   * Attach the CCP rising edge interrupt (start of a needle).
   * The needles are not polled in knitting_loop(): FreeRTOS and the USB stack
   * can delay loop() long enough to miss a CCP pulse, which shifts the rest of
   * the row by one stitch.
   */
  attachInterrupt(digitalPinToInterrupt(PinsCorrespondance::CCP),
                  ccp_rising_isr, RISING);
}

void KnittingProcess_::on_ccp_rising() {
  /**
   * Handle a CCP rising edge (start of a needle), called from the CCP
   * interrupt:
   * - while waiting for the start (WaitingStart), count the edges, then flag
   *   the direction message, sent by knitting_loop(),
   * - in the pattern section (KSL HIGH), select the next needle,
   * - at the first needle after the pattern section (KSL LOW while a row is
   *   being knitted), set DOB LOW and flag the next line request, sent by
   *   knitting_loop() because the serial port cannot be used here.
   */
  if (this->knitting_state == WaitingStart) {
    if (this->start_edge_count < START_CCP_RISING_EDGES) {
      this->start_edge_count = this->start_edge_count + 1;
    }
    if (this->start_edge_count >= START_CCP_RISING_EDGES) {
      this->start_direction = CarriageState::read_from_pins().get_direction();
      this->ind_state_pending = true;
    }
    return;
  }

  if (this->knitting_state != Knitting || this->current_row == 0) {
    return;
  }

  CarriageState carriage_state = CarriageState::read_from_pins();

  if (carriage_state.is_in_pattern_section()) {
    this->current_needle_index = this->current_needle_index + 1;
    bool needle_state = this->pattern.get_needle_state(
        this->current_needle_index, carriage_state.get_direction());
    this->carriage.set_DOB_state(needle_state);
  } else if (this->current_needle_index != CARRIAGE_OFF_PATTERN) {
    this->current_needle_index = CARRIAGE_OFF_PATTERN;
    // out of pattern section, the DOB must be low to avoid eating the
    // solenoids.
    this->carriage.set_DOB_state(LOW);
    this->line_request_pending = true;
  }
}
