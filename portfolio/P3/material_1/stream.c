#include "mgrep.h"
#include <string.h>

long grep_stream(FILE *in, const Matcher *m, FILE *out) {
  long line_number = 0;
  long match_count = 0;
  char buffer[512];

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
        if (ferror(in) && !g_interrupted) {
          return -1;
        }

        return match_count;
      }

      // tmp remove \n before matching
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
