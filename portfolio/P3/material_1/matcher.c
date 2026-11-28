#include "mgrep.h"
#include <ctype.h>
#include <string.h>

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
