#include "mgrep.h"

// Global SIGINT flag
volatile sig_atomic_t g_interrupted = 0;

// only set the interropt flag inside the handler
static void sigint_handler(int signum) {
  (void)signum;
  g_interrupted = 1;
}

int install_sigint_handler(void) {
  struct sigaction sa = {0};

  // disable automatic restart of interrupted blocking sys calls
  sa.sa_handler = sigint_handler;
  sa.sa_flags = 0;

  // initializue empty signal mask
  if (sigemptyset(&sa.sa_mask) == -1) {
    return -1;
  }

  // register custom handler
  if (sigaction(SIGINT, &sa, NULL) == -1) {
    return -1;
  }
  return 0;
}
