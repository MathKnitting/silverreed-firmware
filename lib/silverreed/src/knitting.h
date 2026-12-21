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
  // Set by the CCP interrupt when the m_carriage leaves the m_pattern section;
  // the next line is then requested from knitting_loop().
  volatile bool m_line_request_pending = false;
  // A line was asked to AYAB and has not come yet, since m_line_request_time
  // (millis()). Shown by the status LEDs.
  bool m_line_requested = false;
  unsigned long m_line_request_time = 0;

  void request_line(uint8_t line);

  void start_knitting_if_carriage_moves();

 public:
  static KnittingProcess_& get_instance();

  KnittingProcess_(const KnittingProcess_&) = delete;
  KnittingProcess_& operator=(const KnittingProcess_&) = delete;

  void knitting_loop();
  void attach_ccp_interrupt();
  void on_ccp_rising();
  void reset();
  bool init(uint8_t machine_type);
  StartResult start_knitting(uint8_t start_needle, uint8_t end_needle,
                             bool continuousReportingEnabled,
                             bool beeperEnabled);
  void set_next_line(uint8_t line_number, bool last_line_flag, uint8_t* line,
                     uint8_t line_len);
  int get_current_needle_index() const { return m_current_needle_index; }
  const Pattern& get_pattern() const { return m_pattern; }
  uint8_t get_start_needle() const { return m_start_needle; }
  uint8_t get_end_needle() const { return m_end_needle; }
  KnittingState get_knitting_state() const { return m_knitting_state; }
  MachineType get_machine_type() const { return m_machine_type; }
  bool is_line_requested() const { return m_line_requested; }
  unsigned long get_line_request_time() const { return m_line_request_time; }
  bool is_solenoid_powered() const { return m_carriage.is_solenoid_powered(); }
  bool take_dob_raised() { return m_carriage.take_dob_raised(); }
};

extern KnittingProcess_& KnittingProcess;
#endif
