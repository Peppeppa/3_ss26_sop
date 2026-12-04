#include "mgrep.h"
#include <ctype.h>
#include <string.h>

int matcher_init(Matcher *m, const Options *opts) {
  m->opts = opts;
  m->start_flag = 0;
  m->end_flag = 0;
  m->pattern_len = strlen(opts->pattern);
  m->pattern = opts->pattern;

  // detects end and adjust pattern length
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

  // pattern longer than the line cannot match
  if (m->pattern_len > line_len) {
    return 0;
  }
  size_t min_start = 0;
  size_t max_start = 0;
  // Fallunterscheidungen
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

  // try each starting position in the line
  for (size_t startindex = min_start; startindex <= max_start; startindex++) {
    size_t patternindex;

    // compare the pattern char by char
    for (patternindex = 0; patternindex < m->pattern_len; patternindex++) {
      char patternChar = m->pattern[patternindex];
      char lineChar = line[startindex + patternindex];

      // wildcard
      if (patternChar == '.') {
        continue;
      }

      // case-insensitive matching
      if (m->opts->ignore_case == 1) {
        patternChar = tolower((unsigned char)patternChar);
        lineChar = tolower((unsigned char)lineChar);
      }

      if (patternChar != lineChar) {
        break;
      }
    }

    // all patterns matched successfully
    if (patternindex == m->pattern_len) {
      return 1;
    }
  }
  return 0;
}

// no dynamically allocated memory
void matcher_free(Matcher *m) { (void)m; }
