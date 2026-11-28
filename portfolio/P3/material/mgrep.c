#include "mgrep.h"
#include <ctype.h>
#include <string.h>
// #include <type_traits>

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
