#!/bin/bash

passed=0
failed=0

test_case() {
  local name="$1"
  local expected_output="$2"
  local expected_exit="$3"
  shift 3

  local output
  output=$("$@" 2>/dev/null)
  local exit_code=$?

  if [[ "$output" == "$expected_output" &&
    "$exit_code" == "$expected_exit" ]]; then
    echo "[PASS] $name"
    ((passed++))
  else
    echo "[FAIL] $name"
    echo "  Expected output: $expected_output"
    echo "  Actual output:   $output"
    echo "  Expected exit:   $expected_exit"
    echo "  Actual exit:     $exit_code"
    ((failed++))
  fi
}

make || exit 1

echo "=== Matcher ==="

test_case "Substring" "hello" 0 \
  bash -c 'echo hello | ./mgrep ell'

test_case "Overlapping matches" "aaab" 0 \
  bash -c 'echo aaab | ./mgrep aab'

test_case "No match" "" 1 \
  bash -c 'echo hello | ./mgrep xyz'

test_case "Ignore case" "HELLO" 0 \
  bash -c 'echo HELLO | ./mgrep -i hello'

test_case "Case sensitive" "" 1 \
  bash -c 'echo HELLO | ./mgrep hello'

test_case "Wildcard" "hello" 0 \
  bash -c 'echo hello | ./mgrep "h.llo"'

test_case "Start anchor" "hello world" 0 \
  bash -c 'echo "hello world" | ./mgrep "^hello"'

test_case "End anchor" "hello world" 0 \
  bash -c 'echo "hello world" | ./mgrep "world$"'

test_case "Both anchors" "hello" 0 \
  bash -c 'echo hello | ./mgrep "^hello$"'

test_case "Both anchors mismatch" "" 1 \
  bash -c 'echo "hello world" | ./mgrep "^hello$"'

test_case "Pattern longer than line" "" 1 \
  bash -c 'echo ab | ./mgrep abc'

test_case "Empty pattern" "hello" 0 \
  bash -c 'echo hello | ./mgrep ""'

test_case "Empty line" "" 0 \
  bash -c 'printf "\n" | ./mgrep "^$"'

test_case "Literal anchor" 'a$b' 0 \
  bash -c 'echo "a\$b" | ./mgrep "a\$b"'

echo "=== Options ==="

test_case "Line numbers" $'1:hello\n3:hello' 0 \
  bash -c 'printf "hello\nworld\nhello\n" | ./mgrep -n hello'

test_case "Count only" "2" 0 \
  bash -c 'printf "hello\nworld\nhello\n" | ./mgrep -c hello'

test_case "Combined flags" "2" 0 \
  bash -c 'printf "HELLO\nworld\nhello\n" | ./mgrep -inc hello'

test_case "End of options" "-hello" 0 \
  bash -c 'echo "-hello" | ./mgrep -- -hello'

test_case "Unknown option" "" 2 \
  ./mgrep -x hello

test_case "Missing pattern" "" 2 \
  ./mgrep

test_case "Missing file" "" 2 \
  ./mgrep hello nonexistent.txt

echo "=== Provided data files ==="

test_case "Poem line number" "3:Hello World is old," 0 \
  ./mgrep -n World data/poem.txt

test_case "Server log wildcard" "2" 0 \
  ./mgrep -c 'node.$' data/server.log

test_case "Poem end anchor" "Roses are red," 0 \
  ./mgrep 'red,$' data/poem.txt

echo "=== Results ==="
echo "Passed: $passed"
echo "Failed: $failed"

if [[ $failed -gt 0 ]]; then
  exit 1
fi

exit 0
