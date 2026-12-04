# mgrep – Portfolio Assignment 03

## Implementation

mgrep searches text files or standard input using a self-implemented matcher.
The program is split into argument parsing, matching, stream processing,
signal handling and the main function.

The matcher first checks whether the pattern contains a start anchor (`^`)
or an end anchor (`$`). These anchors determine the possible starting positions
in the line. At each position, the matcher compares the characters one by one.
If a comparison fails, it tries the next possible position. A dot matches any
single character, and with `-i` both characters are converted to lowercase
before comparison.

Input is read using `fgets()` with a 512-byte buffer. For long lines, only the
first part is searched. The remaining parts are read and printed if the first
part matched, without counting the same line again.

## Example

```bash
./mgrep -in '^hello' data/poem.txt
```

Output:

```text
3:Hello World is old,
5:hello from the other side
```

## Linux API and library functions

- `sigaction()` registers the custom handler for SIGINT. `SA_RESTART` is not
  enabled so that a blocking read can be interrupted.
- `sigemptyset()` initializes the signal mask without adding any signals.
- `fopen()` opens an input file, and `fclose()` closes it after processing.
- `fgets()` reads input into the fixed-size buffer. `ferror()` helps distinguish
  read errors from the normal end of input.
- `perror()` prints a readable error message based on `errno`.
- `fflush()` writes buffered output before the program terminates.

The signal handler only sets a `volatile sig_atomic_t` flag. The normal program
flow checks this flag, stops reading, closes any opened input file and prints
an interruption message. With `-c`, it also prints the number of matches found
so far. The program then exits with code 130.
