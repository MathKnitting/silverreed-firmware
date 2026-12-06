#define RUN_MODULE(run_function) \
  extern void run_function();    \
  run_function();

#include <unity.h>

#if defined(__AVR__)
#include <avr/interrupt.h>
#include <avr/sleep.h>
#endif

#include "test_pattern.h"

void setUp(void) {
  // set stuff up here
}

void tearDown(void) {
  // clean stuff up here
}

void RUN_UNITY_TESTS() {
  UNITY_BEGIN();
  RUN_MODULE(run_module_pattern_tests);
  UNITY_END();
}

int main(int argc, char** argv) {
  RUN_UNITY_TESTS();
#if defined(__AVR__)
  // Sleeping with interrupts disabled makes simavr exit, instead of running
  // until its timeout.
  cli();
  sleep_enable();
  sleep_cpu();
#endif
  return 0;
}
