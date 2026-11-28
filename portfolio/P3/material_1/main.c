#include "mgrep.h"

int main(int argc, char *argv[]) {
  Options opts;
  Matcher matcher;
  long total_matches = 0;
  int error_flag = 0;

  // Parse command line arguments
  if (parse_args(argc, argv, &opts) == -1) {
    fprintf(stderr, "Usage: mgrep [-i] [-n] [-c] [--] PATTERN [FILE...]\n");
    return 2;
  }
  // Install signal handler
  if (install_sigint_handler() == -1) {
    perror("sigaction");
    return 2;
  }
  // Prepare matcher
  if (matcher_init(&matcher, &opts) == -1) {
    fprintf(stderr, "Matcher initialization failed\n");
    return g_interrupted ? 130 : 2;
  }
  // Read from stdin if no files are specified
  if (opts.first_file == argc) {
    long matches = grep_stream(stdin, &matcher, stdout);
    if (matches == -1) {
      fprintf(stderr, "Stream error\n");
      error_flag = 1;
    } else {
      total_matches += matches;
    }
  } else {
    // Process all specified files
    for (int i = opts.first_file; i < argc && !g_interrupted; i++) {
      FILE *file = fopen(argv[i], "r");
      if (file == NULL) {
        perror(argv[i]);
        error_flag = 1;
        continue;
      }
      long matches = grep_stream(file, &matcher, stdout);
      if (matches == -1) {
        fprintf(stderr, "Stream error: %s\n", argv[i]);
        error_flag = 1;
      } else {
        total_matches += matches;
      }
      if (fclose(file) == EOF) {
        perror(argv[i]);
        error_flag = 1;
      }
    }
  }
  // Print total matches with -c
  if (opts.count_only == 1) {
    if (printf("%ld\n", total_matches) < 0) {
      error_flag = 1;
    }
  }
  matcher_free(&matcher);
  // Flush buffered output
  if (fflush(stdout) == EOF) {
    error_flag = 1;
  }
  // Determine exit code
  if (g_interrupted) {
    fprintf(stderr, "interrupted\n");
    return 130;
  }
  if (error_flag == 1) {
    return 2;
  }
  if (total_matches > 0) {
    return 0;
  }
  return 1;
}
