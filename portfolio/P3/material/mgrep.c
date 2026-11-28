#include "mgrep.h"
#include <ctype.h>
#include <string.h>
// #include <type_traits>
volatile sig_atomic_t g_interrupted = 0;

int parse_args(int argc, char *argv[], Options *opts) {
  opts->ignore_case = 0;
  opts->numbers = 0;
  opts->count_only = 0;
  opts->pattern = NULL;
  opts->first_file = argc;

  int i = 1;

  while (i < argc && argv[i][0] == '-') {

    if (strcmp(argv[i], "--") == 0) {
      i++;
      break;
    }

    int j = 1;

    while (argv[i][j] != '\0') {
      switch (argv[i][j]) {
      case 'i':
        opts->ignore_case = 1;
        break;

      case 'n':
        opts->numbers = 1;
        break;

      case 'c':
        opts->count_only = 1;
        break;

      default:
        fprintf(stderr, "Unknown option: -%c\n", argv[i][j]);
        return -1;
      }
      j++;
    }
    i++;
  }
  if (i >= argc) {
    return -1;
  }
  opts->pattern = argv[i];
  opts->first_file = i + 1;
  return 0;
}

int matcher_init(Matcher *m, const Options *opts) {
  m->opts = opts;
  m->start_flag = 0;
  m->end_flag = 0;
  m->pattern_len = strlen(opts->pattern);
  m->pattern = opts->pattern;

  if (m->pattern_len > 0 && m->pattern[m->pattern_len - 1] == '$') {
    m->pattern_len--;
    m->end_flag = 1;
  }

  if (m->pattern[0] == '^') {
    m->pattern_len--;
    m->start_flag = 1;
    m->pattern++;
  }

  return 0;
}

int matcher_match(const Matcher *m, const char *line) {
  size_t line_len = strlen(line);
  if (m->pattern_len > line_len) {
    return 0;
  }

  size_t min_start = 0;
  size_t max_start = 0;

  if (m->start_flag == 0 && m->end_flag == 0) {
    max_start = line_len - m->pattern_len;
  }
  if (m->start_flag == 0 && m->end_flag == 1) {
    max_start = line_len - m->pattern_len;
    min_start = line_len - m->pattern_len;
  }
  if (m->start_flag == 1 && m->end_flag == 1 && line_len != m->pattern_len) {
    return 0;
  }

  for (size_t startindex = min_start; startindex <= max_start; startindex++) {
    size_t patternindex;

    for (patternindex = 0; patternindex < m->pattern_len; patternindex++) {
      char patternChar = m->pattern[patternindex];
      char lineChar = line[startindex + patternindex];

      if (patternChar == '.') {
        continue;
      }

      if (m->opts->ignore_case == 1) {
        patternChar = tolower((unsigned char)patternChar);
        lineChar = tolower((unsigned char)lineChar);
      }

      if (patternChar != lineChar) {
        break;
      }
    }
    if (patternindex == m->pattern_len) {
      return 1;
    }
  }

  return 0;
}

void matcher_free(Matcher *m) { (void)m; }

long grep_stream(FILE *in, const Matcher *m, FILE *out) {
  long line_number = 0;
  long match_count = 0;
  char buffer[1024];

  while (!g_interrupted && fgets(buffer, sizeof(buffer), in) != NULL) {
    line_number++;

    char *newline = strchr(buffer, '\n');

    if (newline != NULL) {
      *newline = '\0';
    }

    int matched = matcher_match(m, buffer);

    if (newline != NULL) {
      *newline = '\n';
    }

    if (matched == 1) {
      match_count++;

      if (m->opts->count_only != 1) {
        if (m->opts->numbers == 1) {
          if (fprintf(out, "%ld:", line_number) < 0) {
            return -1;
          }
        }

        if (fprintf(out, "%s", buffer) < 0) {
          return -1;
        }
      }
    }
    // innerer loop schaut auf ueberlaengenzeilenteile und auf eof
    while (!g_interrupted && newline == NULL) {
      if (fgets(buffer, sizeof(buffer), in) == NULL) {
        break;
      }

      newline = strchr(buffer, '\n');

      if (matched == 1 && m->opts->count_only != 1) {
        if (fprintf(out, "%s", buffer) < 0) {
          return -1;
        }
      }
    }
  }
  if (ferror(in) && !g_interrupted) {
    return -1;
  }

  return match_count;
}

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
