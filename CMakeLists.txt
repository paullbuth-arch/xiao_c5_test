##############################################################################
# XIAO-C5 bare-metal HAL 2.0 project for STM32CubeIDE
##############################################################################
cmake_minimum_required(VERSION 3.20)

# Optimization per build type: prefer size (-Os) for Release, the
# debug-friendly -Og for Debug. These seed the CMake cache on first
# configure (clear the build dir to change them).
set(CMAKE_C_FLAGS_RELEASE_INIT "-Os -DNDEBUG")
set(CMAKE_C_FLAGS_DEBUG_INIT   "-Og -g3")

set(PROJECT_NAME "xiao_c5_test")

set(CUBE_REPO "${CMAKE_CURRENT_SOURCE_DIR}/../_stm32cubec5")
set(DRIVERS   "${CUBE_REPO}/stm32c5xx_drivers")
set(DFP       "${CUBE_REPO}/stm32c5xx_dfp")
set(CMSIS     "${CUBE_REPO}/arch/cmsis")

set(MCPU   "-mcpu=cortex-m33")
set(MFPU   "-mfpu=fpv5-sp-d16")
set(LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/STM32C5A3CGTX_FLASH.ld")

set(PROJECT_SOURCES
    Sources/main.c
    Sources/board.c
    Sources/uart_io.c
    Sources/tests.c
    Sources/stm32c5xx_it.c
    Sources/syscalls.c
    Sources/sysmem.c
    Startup/startup_stm32c5a3cgtx.s
    ${DFP}/Source/Templates/system_stm32c5xx.c
    ${DRIVERS}/hal/stm32c5xx_hal.c
    ${DRIVERS}/hal/stm32c5xx_hal_cortex.c
    ${DRIVERS}/hal/stm32c5xx_hal_gpio.c
    ${DRIVERS}/hal/stm32c5xx_hal_rcc.c
    ${DRIVERS}/hal/stm32c5xx_hal_pwr.c
    ${DRIVERS}/hal/stm32c5xx_hal_flash.c
    ${DRIVERS}/hal/stm32c5xx_hal_flash_itf.c
    ${DRIVERS}/hal/stm32c5xx_hal_uart.c
    ${DRIVERS}/hal/stm32c5xx_hal_i2c.c
    ${DRIVERS}/hal/stm32c5xx_hal_adc.c
    ${DRIVERS}/hal/stm32c5xx_hal_tim.c
    ${DRIVERS}/hal/stm32c5xx_hal_fdcan.c
    ${DRIVERS}/hal/stm32c5xx_hal_dma.c
)

set(PROJECT_INCLUDES
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources
    ${DRIVERS}/hal
    ${DRIVERS}/ll
    ${DRIVERS}/timebases
    ${DFP}/Include
    ${CMSIS}/CMSIS/Core/Include
)

set(PROJECT_DEFINES STM32C5A3xx)

project(${PROJECT_NAME} C ASM)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})
target_include_directories(${PROJECT_NAME} PRIVATE ${PROJECT_INCLUDES})
target_compile_definitions(${PROJECT_NAME} PRIVATE ${PROJECT_DEFINES})
target_compile_options(${PROJECT_NAME} PRIVATE
    -include "${CMAKE_CURRENT_SOURCE_DIR}/Sources/stm32_external_env.h")

set(CMAKE_EXECUTABLE_SUFFIX ".elf")
set(CMAKE_C_FLAGS   "${MCPU} ${MFPU} -mthumb -std=gnu11 --specs=nano.specs -Wall -Werror=implicit-function-declaration")
set(CMAKE_ASM_FLAGS "${MCPU} ${MFPU} -mthumb -x assembler-with-cpp")
set(CMAKE_EXE_LINKER_FLAGS
    "-T${LINKER_SCRIPT} --specs=nosys.specs -static -Wl,--gc-sections \
     -Wl,--defsym=__Vectors=g_pfnVectors \
     -Wl,--start-group -lc -lm -Wl,--end-group \
     -Wl,-Map=${PROJECT_NAME}.map")

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}>)

# UF2 generation
find_program(PYTHON_CMD NAMES python3 python)
set(UF2_TOOL "${CMAKE_CURRENT_SOURCE_DIR}/../src/tools/uf2conv.py")
if(PYTHON_CMD AND EXISTS "${UF2_TOOL}")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary
                $<TARGET_FILE:${PROJECT_NAME}>
                $<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.bin
        COMMAND ${PYTHON_CMD} ${UF2_TOOL}
                --input  $<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.bin
                --output $<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.uf2
                --base 0x08008000 --family-id 0x00C5C5C5
        COMMENT "Generating BIN + UF2 for TinyUF2")
endif()
