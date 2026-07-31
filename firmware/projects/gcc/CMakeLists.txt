# File: CMakeLists.txt
# Function: Build YiECG application, bootloader, or test with one GCC entry.
# Author: Don
# Date: 2026-07-27
# Version: 1.0.0

cmake_minimum_required(VERSION 3.20)
project(YiECG LANGUAGES C ASM)

set(YIECG_IMAGE "application" CACHE STRING
    "Firmware image to build: application, bootloader, or test")
set_property(CACHE YIECG_IMAGE PROPERTY STRINGS application bootloader test)

set(_YIECG_IMAGES application bootloader test)
if(NOT YIECG_IMAGE IN_LIST _YIECG_IMAGES)
    message(FATAL_ERROR "YIECG_IMAGE must be application, bootloader, or test")
endif()

get_filename_component(YIECG_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(YICORE_ROOT "${YIECG_ROOT}/YiCore")
set(YI_HAL_ST_ROOT "${YIECG_ROOT}/modules/hal/st" CACHE PATH
    "Root of the YiHAL-ST module")
set(YI_LWRB_ROOT "${YIECG_ROOT}/modules/lib/lwrb" CACHE PATH
    "Root of the external LwRB module")
set(YI_SEGGER_RTT_ROOT "${YIECG_ROOT}/modules/debug/segger-rtt" CACHE PATH
    "Root of the external SEGGER RTT module")
set(MCUBOOT_ROOT "${YIECG_ROOT}/bootloader/mcuboot" CACHE PATH
    "Root of the external MCUboot project")
set(COMMON_ROOT "${YIECG_ROOT}/firmware/common")
set(IMAGE_ROOT "${YIECG_ROOT}/firmware/images/${YIECG_IMAGE}")
set(GENERATED_ROOT "${IMAGE_ROOT}/generated")

find_package(Python3 REQUIRED COMPONENTS Interpreter)
file(MAKE_DIRECTORY "${GENERATED_ROOT}")
execute_process(
    COMMAND "${Python3_EXECUTABLE}" "${YICORE_ROOT}/scripts/yi_dts_gen.py"
            --dts "${IMAGE_ROOT}/app.dts"
            --bindings "${YICORE_ROOT}/dts/bindings"
            --output "${GENERATED_ROOT}"
    COMMAND_ERROR_IS_FATAL ANY
)
execute_process(
    COMMAND "${Python3_EXECUTABLE}" "${YICORE_ROOT}/scripts/yi_build_info_gen.py"
            --image "${YIECG_IMAGE}"
            --version-file "${IMAGE_ROOT}/VERSION"
            --project-name "YiECG"
            --project-id 1
            --output "${GENERATED_ROOT}/yi_build_info.c"
    COMMAND_ERROR_IS_FATAL ANY
)

set(YIECG_MAIN_SOURCE "${IMAGE_ROOT}/main.c")
if(YIECG_IMAGE STREQUAL "bootloader")
    set(YIECG_MAIN_SOURCE
        "${YICORE_ROOT}/applications/mcuboot-stm32f103/Core/Src/main.c")
endif()

set(YIECG_SOURCES
    "${YIECG_MAIN_SOURCE}"
    "${COMMON_ROOT}/Core/Src/gpio.c"
    "${COMMON_ROOT}/Core/Src/stm32f1xx_it.c"
    "${COMMON_ROOT}/Core/Src/stm32f1xx_hal_msp.c"
    "${COMMON_ROOT}/Core/Src/system_stm32f1xx.c"
    "${YI_HAL_ST_ROOT}/cmsis/Device/ST/STM32F1xx/Source/Templates/gcc/startup_stm32f103xe.s"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_can.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_cortex.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_dma.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_exti.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_flash.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_flash_ex.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_gpio.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_gpio_ex.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_i2c.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_pwr.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_rcc.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_rcc_ex.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_spi.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_tim.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_tim_ex.c"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Src/stm32f1xx_hal_uart.c"
    "${YICORE_ROOT}/core/yi_device.c"
    "${YICORE_ROOT}/core/yi_build_info.c"
    "${YICORE_ROOT}/drivers/led/yi_led.c"
    "${YICORE_ROOT}/drivers/uart/yi_uart_dma_lwrb.c"
    "${YICORE_ROOT}/drivers/flash/yi_flash.c"
    "${YICORE_ROOT}/subsys/partition/yi_partition.c"
    "${YICORE_ROOT}/drivers/eeprom/yi_eeprom.c"
    "${YICORE_ROOT}/drivers/eeprom/at24c02/yi_at24c02.c"
    "${YICORE_ROOT}/drivers/spi/yi_spi.c"
    "${YICORE_ROOT}/drivers/spi/yi_soft_spi.c"
    "${YICORE_ROOT}/drivers/i2c/yi_i2c.c"
    "${YICORE_ROOT}/drivers/i2c/yi_soft_i2c.c"
    "${YICORE_ROOT}/drivers/adc/yi_adc.c"
    "${YICORE_ROOT}/drivers/adc/ads1298/yi_ads1298.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_uart_stm32.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_gpio_stm32f1.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_pinmux_stm32f1.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_clock_stm32f1.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_flash_stm32f1.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_timer_stm32f1.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_can_stm32f1.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_stm32_periph.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_stm32_system.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_i2c_stm32.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_spi_stm32.c"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1/yi_adc_stm32f1.c"
    "${YICORE_ROOT}/subsys/console/yi_console.c"
    "${YICORE_ROOT}/subsys/log/yi_log.c"
    "${YICORE_ROOT}/subsys/timer/yi_soft_timer.c"
    "${YICORE_ROOT}/ports/rtt/yi_rtt.c"
    "${YI_SEGGER_RTT_ROOT}/RTT/SEGGER_RTT.c"
    "${YI_LWRB_ROOT}/lwrb/src/lwrb/lwrb.c"
    "${GENERATED_ROOT}/yi_generated.c"
    "${GENERATED_ROOT}/yi_build_info.c"
)

if(YIECG_IMAGE STREQUAL "application")
    list(APPEND YIECG_SOURCES
        "${IMAGE_ROOT}/App/ecg_service.c"
        "${IMAGE_ROOT}/App/ecg_protocol.c"
        "${IMAGE_ROOT}/App/ecg_update_service.c"
        "${YICORE_ROOT}/subsys/boot/mcuboot/yi_mcuboot_upgrade.c"
        "${YICORE_ROOT}/subsys/boot/mcuboot/yi_mcuboot_update.c")
endif()

if(YIECG_IMAGE STREQUAL "bootloader")
    list(APPEND YIECG_SOURCES
        "${YICORE_ROOT}/applications/mcuboot-stm32f103/Core/Src/yi_mcuboot_board.c"
        "${YICORE_ROOT}/subsys/boot/mcuboot/yi_mcuboot_flash_map.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/boot_record.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/bootutil_img_hash.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/bootutil_img_security_cnt.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/bootutil_misc.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/bootutil_area.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/bootutil_loader.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/bootutil_public.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/caps.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/encrypted.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/fault_injection_hardening.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/image_validate.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/loader.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/swap_misc.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/swap_scratch.c"
        "${MCUBOOT_ROOT}/boot/bootutil/src/tlv.c"
        "${MCUBOOT_ROOT}/ext/tinycrypt/lib/source/sha256.c"
        "${MCUBOOT_ROOT}/ext/tinycrypt/lib/source/utils.c")
    list(APPEND YIECG_SOURCES
        "${YICORE_ROOT}/subsys/boot/mcuboot/yi_mcuboot_runtime.c")
endif()

add_executable("yiecg-${YIECG_IMAGE}.elf" ${YIECG_SOURCES})
target_compile_definitions("yiecg-${YIECG_IMAGE}.elf" PRIVATE
    USE_HAL_DRIVER STM32F103xE LWRB_DISABLE_ATOMIC)
target_include_directories("yiecg-${YIECG_IMAGE}.elf" PRIVATE
    "${COMMON_ROOT}/Core/Inc"
    "${IMAGE_ROOT}/App"
    "${GENERATED_ROOT}"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Inc"
    "${YI_HAL_ST_ROOT}/stm32cube/stm32f1xx_hal_driver/Inc/Legacy"
    "${YI_HAL_ST_ROOT}/cmsis/Device/ST/STM32F1xx/Include"
    "${YI_HAL_ST_ROOT}/cmsis/Include"
    "${YICORE_ROOT}/core"
    "${YICORE_ROOT}/drivers/led"
    "${YICORE_ROOT}/drivers/uart"
    "${YICORE_ROOT}/drivers/gpio"
    "${YICORE_ROOT}/drivers/pinmux"
    "${YICORE_ROOT}/drivers/clock"
    "${YICORE_ROOT}/drivers/flash"
    "${YICORE_ROOT}/drivers/eeprom"
    "${YICORE_ROOT}/drivers/eeprom/at24c02"
    "${YICORE_ROOT}/drivers/timer"
    "${YICORE_ROOT}/drivers/spi"
    "${YICORE_ROOT}/drivers/i2c"
    "${YICORE_ROOT}/drivers/can"
    "${YICORE_ROOT}/drivers/adc"
    "${YICORE_ROOT}/drivers/adc/ads1298"
    "${YICORE_ROOT}/subsys/console"
    "${YICORE_ROOT}/subsys/log"
    "${YICORE_ROOT}/subsys/timer"
    "${YICORE_ROOT}/subsys/partition"
    "${YICORE_ROOT}/subsys/boot/mcuboot"
    "${YICORE_ROOT}/subsys/boot/mcuboot/include"
    "${YICORE_ROOT}/ports/rtt"
    "${YICORE_ROOT}/soc/st/stm32/stm32f1"
    "${YI_SEGGER_RTT_ROOT}/RTT"
    "${YI_SEGGER_RTT_ROOT}/Config"
    "${YI_LWRB_ROOT}/lwrb/src/include"
)

if(YIECG_IMAGE STREQUAL "bootloader")
    target_compile_definitions("yiecg-${YIECG_IMAGE}.elf" PRIVATE NDEBUG)
    target_include_directories("yiecg-${YIECG_IMAGE}.elf" PRIVATE
        "${YICORE_ROOT}/applications/mcuboot-stm32f103/Core/Inc"
        "${MCUBOOT_ROOT}/boot/bootutil/include"
        "${MCUBOOT_ROOT}/boot/bootutil/src"
        "${MCUBOOT_ROOT}/ext/tinycrypt/lib/include"
        "${MCUBOOT_ROOT}/ext/mbedtls/include")
endif()

target_compile_options("yiecg-${YIECG_IMAGE}.elf" PRIVATE
    -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
    -Os -ffunction-sections -fdata-sections -fno-common
    -Wall -Wextra)
set(YIECG_LINKER_SCRIPT
    "${YIECG_ROOT}/firmware/linker/gcc/stm32f103xe-standalone.ld")
if(YIECG_IMAGE STREQUAL "application")
    set(YIECG_LINKER_SCRIPT
        "${YIECG_ROOT}/firmware/linker/gcc/app-slot0-stm32f103xe.ld")
endif()
if(YIECG_IMAGE STREQUAL "bootloader")
    set(YIECG_LINKER_SCRIPT
        "${YICORE_ROOT}/linker/gcc/mcuboot-stm32f103xe.ld")
endif()
set_property(TARGET "yiecg-${YIECG_IMAGE}.elf" PROPERTY
    LINK_DEPENDS "${YIECG_LINKER_SCRIPT}")

target_link_options("yiecg-${YIECG_IMAGE}.elf" PRIVATE
    -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
    -T${YIECG_LINKER_SCRIPT}
    -Wl,--gc-sections
    -Wl,-Map=${CMAKE_BINARY_DIR}/yiecg-${YIECG_IMAGE}.map
    --specs=nosys.specs)

if(YIECG_IMAGE STREQUAL "bootloader")
    target_compile_options("yiecg-${YIECG_IMAGE}.elf" PRIVATE
        $<$<COMPILE_LANGUAGE:C>:-fno-builtin>)
    target_link_options("yiecg-${YIECG_IMAGE}.elf" PRIVATE
        -nostdlib -Wl,--start-group -lgcc -Wl,--end-group)
endif()

add_custom_command(TARGET "yiecg-${YIECG_IMAGE}.elf" POST_BUILD
    COMMAND "${CMAKE_OBJCOPY}" -O ihex
            "$<TARGET_FILE:yiecg-${YIECG_IMAGE}.elf>"
            "${CMAKE_BINARY_DIR}/yiecg-${YIECG_IMAGE}.hex"
    COMMAND "${CMAKE_OBJCOPY}" -O binary
            "$<TARGET_FILE:yiecg-${YIECG_IMAGE}.elf>"
            "${CMAKE_BINARY_DIR}/yiecg-${YIECG_IMAGE}.bin"
    COMMAND "${CMAKE_SIZE}" "$<TARGET_FILE:yiecg-${YIECG_IMAGE}.elf>"
)

if(YIECG_IMAGE STREQUAL "application")
    file(READ "${IMAGE_ROOT}/VERSION" YIECG_APPLICATION_VERSION)
    string(STRIP "${YIECG_APPLICATION_VERSION}" YIECG_APPLICATION_VERSION)
    add_custom_command(TARGET "yiecg-${YIECG_IMAGE}.elf" POST_BUILD
        COMMAND "${Python3_EXECUTABLE}"
            "${MCUBOOT_ROOT}/scripts/imgtool.py" sign
            --header-size 0x200
            --align 2
            --slot-size 0x18000
            --version "${YIECG_APPLICATION_VERSION}"
            --pad-header
            "${CMAKE_BINARY_DIR}/yiecg-${YIECG_IMAGE}.bin"
            "${CMAKE_BINARY_DIR}/yiecg-${YIECG_IMAGE}.mcuboot.bin"
        COMMAND "${Python3_EXECUTABLE}"
            "${YICORE_ROOT}/scripts/yi_mcuboot_package.py"
            --input "${CMAKE_BINARY_DIR}/yiecg-${YIECG_IMAGE}.mcuboot.bin"
            --output "${CMAKE_BINARY_DIR}/yiecg-${YIECG_IMAGE}.upgrade.bin"
            --hardware-id 1
            --version "${YIECG_APPLICATION_VERSION}"
        VERBATIM)
endif()
