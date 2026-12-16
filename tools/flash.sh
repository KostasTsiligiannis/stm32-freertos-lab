#!/usr/bin/env bash
set -euo pipefail

PRESET="${1:-Debug}"
BUILD_DIR="build/${PRESET}"
ELF_PATH=""

for candidate in "${BUILD_DIR}"/stm32f303-freertos-lab-*.elf "${BUILD_DIR}/stm32f303-freertos-lab.elf"; do
  if [ -f "${candidate}" ]; then
    ELF_PATH="${candidate}"
    break
  fi
done

if [ -z "${ELF_PATH}" ]; then
  echo "Δεν βρέθηκε το .elf μέσα στο ${BUILD_DIR}. Κάνε πρώτα build."
  exit 1
fi

sudo openocd -f board/st_nucleo_f3.cfg -c "program ${ELF_PATH} verify reset exit"
