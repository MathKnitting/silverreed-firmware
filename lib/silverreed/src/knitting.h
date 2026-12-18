#ifndef KNITTING_H_
#define KNITTING_H_
#include "machine/carriage.h"
#include "pattern.h"

enum KnittingState { Idle, WaitingStart, Knitting };

// Machine type of the AYAB reqInit message. AYAB values 0 to 2 are Brother
// machines (KH-910/950, KH-930/940/965, KH-270).
enum class MachineType : uint8_t {
  SK500 = 3,
  OTHER_SK = 4  // all other Silver Reed SK machines
};

// ayab-desktop cannot select a Silver Reed machine yet and always sends a
// Brother type (0 to 2): accept them as OTHER_SK until it can (issue #95).
constexpr bool ACCEPT_BROTHER_MACHINE_TYPES = true;
constexpr uint8_t LAST_BROTHER_MACHINE_TYPE = 2U;

class KnittingProcess_ {
 private:
  KnittingProcess_() = default;
  int current_row;
  int current_stitch;
  KnittingState knitting_state;
  // Machine type given by the last valid reqInit. Both types behave the same
  // for now. The needle count of the machine (110 to 250) is not needed: each
  // line covers the machine, see Ayab_::cnfLine().
  MachineType machine_type = MachineType::OTHER_SK;
  Carriage carriage;
  Pattern pattern;
  CarriageState previousCarriageState = CarriageState();

  // volatile: written from the CCP interrupt.
  volatile int current_needle_index;
  uint8_t start_needle;
  uint8_t end_needle;
  bool is_last_line;
  // CCP rising edges seen in WaitingStart, up to START_CCP_RISING_EDGES,
  // counted by the CCP interrupt.
  volatile uint8_t start_edge_count = 0;
  // Set by the CCP interrupt at each rising edge in WaitingStart once
  // START_CCP_RISING_EDGES are reached; the direction (HOK read at that edge)
  // is then sent to AYAB from knitting_loop().
  volatile bool ind_state_pending = false;
  volatile CarriageDirection start_direction = TO_LEFT;
  // Set by the CCP interrupt when the carriage leaves the pattern section;
  // the next line is then requested from knitting_loop().
  volatile bool line_request_pending = false;
  // A line was asked to AYAB and has not come yet, since line_request_time
  // (millis()). Shown by the status LEDs.
  bool line_requested = false;
  unsigned long line_request_time = 0;

  void request_line(uint8_t line);
  void clear();

  void start_knitting_if_carriage_moves();

 public:
  static KnittingProcess_& getInstance();

  KnittingProcess_(const KnittingProcess_&) = delete;
  KnittingProcess_& operator=(const KnittingProcess_&) = delete;

  void knitting_loop();
  void attach_ccp_interrupt();
  void on_ccp_rising();
  void reset();
  bool init(uint8_t machine_type);
  bool start_knitting(uint8_t start_needle, uint8_t end_needle,
                      bool continuousReportingEnabled, bool beeperEnabled);
  void set_next_line(uint8_t line_number, bool last_line_flag, uint8_t* line,
                     uint8_t line_len);
  int get_current_needle_index() const { return current_needle_index; }
  const Pattern& get_pattern() const { return pattern; }
  uint8_t get_start_needle() const { return start_needle; }
  uint8_t get_end_needle() const { return end_needle; }
  KnittingState get_knitting_state() const { return knitting_state; }
  MachineType get_machine_type() const { return machine_type; }
  bool is_line_requested() const { return line_requested; }
  unsigned long get_line_request_time() const { return line_request_time; }
  bool is_solenoid_powered() const { return carriage.is_solenoid_powered(); }
  bool take_dob_raised() { return carriage.take_DOB_raised(); }
};

extern KnittingProcess_& KnittingProcess;
#endif
