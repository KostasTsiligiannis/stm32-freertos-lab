#!/usr/bin/env bash
set -euo pipefail

mkdir -p build/host-test

cppcheck --enable=warning,performance,portability --error-exitcode=1 \
  -Iexercises/01_tasks_systemview/Inc exercises/01_tasks_systemview/Src/led_controller.c tests/test_led_controller.c

gcc -Wall -Wextra -Werror \
  tests/test_led_controller.c exercises/01_tasks_systemview/Src/led_controller.c third_party/Unity/src/unity.c \
  -Iexercises/01_tasks_systemview/Inc -Ithird_party/Unity/src \
  -o build/host-test/run_tests

./build/host-test/run_tests