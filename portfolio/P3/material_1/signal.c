#include "mgrep.h"

volatile sig_atomic_t g_interrupted = 0;

static void sigint_handler(int signum) {
  (void)signum;
  g_interrupted = 1;
}

int install_sigint_handler(void) {
  struct sigaction sa = {0};
  sa.sa_handler = sigint_handler;
  sa.sa_flags = 0;
  if (sigemptyset(&sa.sa_mask) == -1) {
    return -1;
  }
  if (sigaction(SIGINT, &sa, NULL) == -1) {
    return -1;
  }
  return 0;
}
