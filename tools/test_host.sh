#!/usr/bin/env bash
set -euo pipefail

if [ ! -d "tests" ] || [ -z "$(ls -A tests/*.c 2>/dev/null)" ]; then
  echo "No off-target unit tests found in tests/. Skipping."
  exit 0
fi

mkdir -p build/host-test

echo "=== Running Static Analysis (cppcheck) ==="
cppcheck --enable=warning,performance,portability --error-exitcode=1 \
  -Iexercises/04_task_notify/Inc \
  -Iexercises/05_isr_yield_notify/Inc \
  exercises/04_task_notify/Src/relay_logic.c \
  exercises/05_isr_yield_notify/Src/isr_yield_logic.c \
  tests/test_task_notify_relay.c \
  tests/test_isr_yield_notify.c

echo "=== Building & Running Unit Tests (Unity) ==="
gcc -Wall -Wextra -Werror \
  tests/test_task_notify_relay.c \
  exercises/04_task_notify/Src/relay_logic.c \
  third_party/Unity/src/unity.c \
  -Iexercises/04_task_notify/Inc \
  -Ithird_party/Unity/src \
  -o build/host-test/run_task_notify_tests

./build/host-test/run_task_notify_tests

gcc -Wall -Wextra -Werror \
  tests/test_isr_yield_notify.c \
  exercises/05_isr_yield_notify/Src/isr_yield_logic.c \
  third_party/Unity/src/unity.c \
  -Iexercises/05_isr_yield_notify/Inc \
  -Ithird_party/Unity/src \
  -o build/host-test/run_isr_yield_tests

./build/host-test/run_isr_yield_tests
