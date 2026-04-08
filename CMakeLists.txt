cmake_minimum_required(VERSION 3.24)

project(stm32_multi_periph_framework VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(STM32_FRAMEWORK_BUILD_TESTS "Build host-native tests" ON)
option(STM32_FRAMEWORK_BUILD_ARM "Enable ARM firmware target" OFF)

set(PROJECT_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(stm32fw_core STATIC
    bsp/src/board.c
    drivers/src/uart_driver.c
    drivers/src/i2c_driver.c
    drivers/src/spi_driver.c
    drivers/src/timer_driver.c
    drivers/src/gpio_driver.c
    drivers/src/can_driver.c
    devices/src/device_registry.c
    devices/src/mpu6050_device.c
    devices/src/at24c02_device.c
    devices/src/bh1750_device.c
    devices/src/ssd1306_device.c
    services/src/sensor_service.c
    services/src/telemetry_service.c
    services/src/cli_service.c
    services/src/firmware_cli.c
    services/src/health_service.c
    services/src/display_service.c
    services/src/service_runtime.c
    sim/src/sim_backend.c
)

target_include_directories(stm32fw_core
    PUBLIC
        ${PROJECT_INCLUDE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(stm32fw_core PUBLIC HOST_SIMULATION=1)

if(MINGW)
    target_link_libraries(stm32fw_core PUBLIC ws2_32)
endif()
if(UNIX)
    target_link_libraries(stm32fw_core PUBLIC m)
endif()

add_executable(host_native app/src/host_main.c)
target_link_libraries(host_native PRIVATE stm32fw_core)

if(STM32_FRAMEWORK_BUILD_TESTS)
    enable_testing()

    add_executable(unit_core tests/unit/test_core.c)
    target_link_libraries(unit_core PRIVATE stm32fw_core)
    add_test(NAME unit_core COMMAND unit_core)

    add_executable(integration_sim tests/integration/test_sim_flow.c)
    target_link_libraries(integration_sim PRIVATE stm32fw_core)
    add_test(NAME integration_sim COMMAND integration_sim)
endif()

if(STM32_FRAMEWORK_BUILD_ARM)
    if(NOT CMAKE_TOOLCHAIN_FILE)
        message(FATAL_ERROR "Set CMAKE_TOOLCHAIN_FILE to cmake/arm-none-eabi-toolchain.cmake for ARM builds.")
    endif()

    add_executable(stm32f407_firmware firmware/main_stm32f407.c)
    target_include_directories(stm32f407_firmware PRIVATE ${PROJECT_INCLUDE_DIR})
    target_compile_definitions(stm32f407_firmware PRIVATE STM32F407xx=1)
endif()
