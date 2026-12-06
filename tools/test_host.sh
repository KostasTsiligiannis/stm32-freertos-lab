#!/usr/bin/env bash
set -euo pipefail

if [ ! -d "tests" ] || [ -z "$(ls -A tests/*.c 2>/dev/null)" ]; then
  echo "No off-target unit tests found in tests/. Skipping."
  exit 0
fi

mkdir -p build/host-test

cppcheck --enable=warning,performance,portability --error-exitcode=1 \
  -Iexercises/01_tasks_systemview/Inc exercises/01_tasks_systemview/Src/led_controller.c tests/test_led_controller.c

gcc -Wall -Wextra -Werror \
  tests/test_led_controller.c exercises/01_tasks_systemview/Src/led_controller.c third_party/Unity/src/unity.c \
  -Iexercises/01_tasks_systemview/Inc -Ithird_party/Unity/src \
  -o build/host-test/run_tests

./build/host-test/run_tests