cmake_minimum_required(VERSION 3.22)

# Ορισμός Toolchain πριν το project()
set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/cubeide-gcc.cmake")

project(stm32f303-freertos-lab C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Επιλογή ενεργής άσκησης (π.χ. -DEXERCISE=01_tasks_systemview ή -DEXERCISE=06_task_priority)
set(EXERCISE "06_task_priority" CACHE STRING "Active exercise folder under exercises/")
if("${EXERCISE}" STREQUAL "")
    set(EXERCISE "06_task_priority" CACHE STRING "Active exercise folder under exercises/" FORCE)
endif()
set(EXERCISE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/exercises/${EXERCISE}")

if(NOT EXISTS "${EXERCISE_DIR}")
    message(FATAL_ERROR "Exercise directory not found: ${EXERCISE_DIR}")
endif()

# Προτίμηση τοπικού drivers της άσκησης, αλλιώς fallback στον κοινό drivers στη ρίζα
if(EXISTS "${EXERCISE_DIR}/drivers/STM32F303K8TX_FLASH.ld")
    set(EXERCISE_DRIVERS_DIR "${EXERCISE_DIR}/drivers")
else()
    set(EXERCISE_DRIVERS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/drivers")
endif()

set(TARGET_NAME "${PROJECT_NAME}-${EXERCISE}")

# Flags για STM32F303K8 (ARM Cortex-M4F)
set(MCU_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
)

add_compile_options(
    ${MCU_FLAGS}
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)

add_compile_definitions(
    USE_HAL_DRIVER
    STM32F303x8
)

# Συλλογή Source Files (αρχεία άσκησης + drivers άσκησης + κοινά RTOS/SEGGER)
file(GLOB APP_SOURCES CONFIGURE_DEPENDS "${EXERCISE_DIR}/Src/*.c")
file(GLOB STARTUP_SOURCES CONFIGURE_DEPENDS "${EXERCISE_DRIVERS_DIR}/Startup/*.s")
file(GLOB HAL_SOURCES CONFIGURE_DEPENDS "${EXERCISE_DRIVERS_DIR}/STM32F3_Drivers/STM32F3xx_HAL_Driver/Src/*.c")
list(FILTER HAL_SOURCES EXCLUDE REGEX ".*_template\\.c$")

# FreeRTOS Kernel (Κοινό)
set(FREERTOS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/FreeRTOS-Kernel")
set(FREERTOS_SOURCES
    "${FREERTOS_DIR}/tasks.c"
    "${FREERTOS_DIR}/queue.c"
    "${FREERTOS_DIR}/list.c"
    "${FREERTOS_DIR}/timers.c"
    "${FREERTOS_DIR}/event_groups.c"
    "${FREERTOS_DIR}/stream_buffer.c"
    "${FREERTOS_DIR}/portable/GCC/ARM_CM4F/port.c"
    "${FREERTOS_DIR}/portable/MemMang/heap_4.c"
)

# SEGGER RTT & SystemView (Κοινό)
set(SEGGER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SEGGER")
set(SEGGER_SOURCES
    "${SEGGER_DIR}/SEGGER/SEGGER_RTT.c"
    "${SEGGER_DIR}/SEGGER/SEGGER_RTT_ASM_ARMv7M.S"
    "${SEGGER_DIR}/SEGGER/SEGGER_RTT_printf.c"
    "${SEGGER_DIR}/SEGGER/SEGGER_SYSVIEW.c"
    "${SEGGER_DIR}/OS/SEGGER_SYSVIEW_FreeRTOS.c"
    "${SEGGER_DIR}/Config/SEGGER_SYSVIEW_Config_FreeRTOS.c"
)

add_executable(${TARGET_NAME}.elf
    ${APP_SOURCES}
    ${STARTUP_SOURCES}
    ${HAL_SOURCES}
    ${FREERTOS_SOURCES}
    ${SEGGER_SOURCES}
)

# Το ${EXERCISE_DIR}/Inc μπαίνει πρώτο ώστε να υπερισχύουν τα config headers της άσκησης
target_include_directories(${TARGET_NAME}.elf PRIVATE
    "${EXERCISE_DIR}/Inc"
    "${EXERCISE_DRIVERS_DIR}/STM32F3_Drivers/CMSIS_Core/CMSIS/Core/Include"
    "${EXERCISE_DRIVERS_DIR}/STM32F3_Drivers/CMSIS_Device_F3/Include"
    "${EXERCISE_DRIVERS_DIR}/STM32F3_Drivers/STM32F3xx_HAL_Driver/Inc"
    ${FREERTOS_DIR}/include
    ${FREERTOS_DIR}/portable/GCC/ARM_CM4F
    ${SEGGER_DIR}/Config
    ${SEGGER_DIR}/OS
    ${SEGGER_DIR}/SEGGER
)

target_link_options(${TARGET_NAME}.elf PRIVATE
    ${MCU_FLAGS}
    -T${EXERCISE_DRIVERS_DIR}/STM32F303K8TX_FLASH.ld
    -specs=nano.specs
    -Wl,-Map=${PROJECT_BINARY_DIR}/${TARGET_NAME}.map,--cref
    -Wl,--gc-sections
    -static
    -Wl,--start-group -lc -lm -Wl,--end-group
)

# Αυτόματη δημιουργία του flash.jlink για την ενεργή άσκηση
file(WRITE "${CMAKE_CURRENT_SOURCE_DIR}/flash.jlink"
"device STM32F303K8\n"
"si SWD\n"
"speed 4000\n"
"connect\n"
"loadfile \"\\\\wsl$\\Ubuntu-22.04\\home\\tsili\\stm32-freertos-lab\\build\\Debug\\${TARGET_NAME}.bin\" 0x08000000\n"
"r\n"
"g\n"
"q\n"
)

add_custom_command(TARGET ${TARGET_NAME}.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${TARGET_NAME}.elf> ${TARGET_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${TARGET_NAME}.elf> ${TARGET_NAME}.bin
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${TARGET_NAME}.elf>
)
