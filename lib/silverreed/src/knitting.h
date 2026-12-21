#ifndef KNITTING_H_
#define KNITTING_H_
#include "machine/carriage.h"
#include "pattern.h"

enum KnittingState { Idle, WaitingStart, Knitting };

// Result of start_knitting(), sent to AYAB in cnfStart.
enum class StartResult : uint8_t { Started, InvalidNeedleRange, WrongState };

// Machine type of the AYAB reqInit message. AYAB values 0 to 2 are Brother
// machines (KH-910/950, KH-930/940/965, KH-270). The other Silver Reed
// machines are grouped by gauge (needle pitch), which sets the needle count.
enum class MachineType : uint8_t {
  SK500 = 3,
  SK_STANDARD_GAUGE = 4,  // 200 needles, 4.5 mm: SK550, SK56x, SK58x, SK840
  SK_FINE_GAUGE = 5,      // 250 needles, 3.6 mm: SK570, SK830
  SK_MID_GAUGE = 6,       // 150 needles, 6.5 mm: SK860
  SK_BULKY = 7            // 110 needles, 9 mm: SK890
};
constexpr uint8_t FIRST_SILVER_REED_MACHINE_TYPE = 3U;
constexpr uint8_t LAST_SILVER_REED_MACHINE_TYPE = 7U;

// Number of needles of a machine type.
uint8_t machine_needle_count(MachineType machine_type);

// ayab-desktop cannot select a Silver Reed machine yet and always sends a
// Brother type (0 to 2): accept them as SK_STANDARD_GAUGE until it can
// (issue #95).
constexpr bool ACCEPT_BROTHER_MACHINE_TYPES = true;
constexpr uint8_t LAST_BROTHER_MACHINE_TYPE = 2U;

class KnittingProcess_ {
 private:
  KnittingProcess_() = default;
  // Shared with the CCP interrupt (on_ccp_rising()): m_knitting_state,
  // m_current_row, m_pattern and m_carriage are read or written by it. loop()
  // changes them under an InterruptLock (interrupt_lock.h), or in Idle, where
  // the interrupt does nothing. The flags the interrupt sets for loop() are
  // volatile.
  int m_current_row;
  KnittingState m_knitting_state;
  // Machine type given by the last valid reqInit: it sets the needle count,
  // which limits the needle range of reqStart. The line length is taken from
  // each cnfLine message, see Ayab_::cnf_line().
  MachineType m_machine_type = MachineType::SK_STANDARD_GAUGE;
  Carriage m_carriage;
  Pattern m_pattern;
  CarriageState m_previous_carriage_state = CarriageState();

  // volatile: written from the CCP interrupt.
  volatile int m_current_needle_index;
  uint8_t m_start_needle;
  uint8_t m_end_needle;
  // CCP rising edges seen in WaitingStart, up to START_CCP_RISING_EDGES,
  // counted by the CCP interrupt.
  volatile uint8_t m_start_edge_count = 0;
  // Set by the CCP interrupt at each rising edge in WaitingStart once
  // START_CCP_RISING_EDGES are reached; the direction (HOK read at that edge)
  // is then sent to AYAB from knitting_loop().
  volatile bool m_ind_state_pending = false;
  volatile CarriageDirection m_start_direction = TO_LEFT;
  // Set by the CCP interrupt when the carriage leaves the pattern section;
  // the next line is then requested from knitting_loop().
  volatile bool m_line_request_pending = false;
  // A line was asked to AYAB and has not come yet, since m_line_request_time
  // (millis()). Shown by the status LEDs, and read by the CCP interrupt.
  volatile bool m_line_requested = false;
  unsigned long m_line_request_time = 0;
  // Set by the CCP interrupt when the carriage enters the pattern section
  // before the line of the row has come (issue #65): knitting_loop() then
  // stops the knitting, see stop_on_missing_line().
  volatile bool m_line_missing = false;
  // The knitting stopped because a line came too late, until the next
  // reqInit. Shown by the status LEDs.
  bool m_line_missing_error = false;

  /**
   * Ask AYAB for a line, and note when, for the status LEDs.
   */
  void request_line(uint8_t line);

  /**
   * Stop the knitting because the line of a row came too late: back to
   * Idle with the solenoids off, and tell AYAB with an indState error
   * (RECOVERABLE_ERROR). Knitting starts again with reqInit and reqStart.
   */
  void stop_on_missing_line();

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
   * @note If the carriage first moves in the wrong direction, AYAB gets a
   * wrong direction.
   */
  void start_knitting_if_carriage_moves();

 public:
  static KnittingProcess_& get_instance();

  KnittingProcess_(const KnittingProcess_&) = delete;
  KnittingProcess_& operator=(const KnittingProcess_&) = delete;

  /**
   * The main loop of the knitting process.
   * This function is called in the main loop().
   * It handles the knitting process state machine.
   */
  void knitting_loop();

  /**
   * Attach the CCP rising edge interrupt (start of a needle).
   * The needles are not polled in knitting_loop(): FreeRTOS and the USB stack
   * can delay loop() long enough to miss a CCP pulse, which shifts the rest of
   * the row by one stitch.
   */
  void attach_ccp_interrupt();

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
  void on_ccp_rising();

  /**
   * Put the knitting process back to its initial state (Idle, no line, no
   * needle range, solenoids off).
   */
  void reset();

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
  bool init(uint8_t machine_type);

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
   * @param continuous_reporting_enabled If the continuous reporting is enabled
   * (not used yet).
   * @param beeper_enabled If the beeper is enabled (not used yet).
   * @return Started, WrongState if no valid reqInit came before (not in
   * WaitingStart), or InvalidNeedleRange.
   */
  StartResult start_knitting(uint8_t start_needle, uint8_t end_needle,
                             bool continuous_reporting_enabled,
                             bool beeper_enabled);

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
  void set_next_line(uint8_t line_number, bool last_line_flag, uint8_t* line,
                     uint8_t line_len);
  int get_current_needle_index() const { return m_current_needle_index; }
  const Pattern& get_pattern() const { return m_pattern; }
  uint8_t get_start_needle() const { return m_start_needle; }
  uint8_t get_end_needle() const { return m_end_needle; }
  KnittingState get_knitting_state() const { return m_knitting_state; }
  MachineType get_machine_type() const { return m_machine_type; }
  bool is_line_requested() const { return m_line_requested; }
  bool has_line_missing_error() const { return m_line_missing_error; }
  unsigned long get_line_request_time() const { return m_line_request_time; }
  bool is_solenoid_powered() const { return m_carriage.is_solenoid_powered(); }
  bool take_dob_raised() { return m_carriage.take_dob_raised(); }
};

extern KnittingProcess_& KnittingProcess;
#endif
