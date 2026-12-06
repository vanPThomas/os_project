cmake_minimum_required(VERSION 3.18)
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/arm-none-eabi.cmake")
endif()
project(os_project VERSION 0.4.0 LANGUAGES CXX ASM)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(OLED_CONTROLLER "SH1106" CACHE STRING "SH1106 or SSD1306")
set_property(CACHE OLED_CONTROLLER PROPERTY STRINGS SH1106 SSD1306)
set(OLED_ADDRESS "0x3C" CACHE STRING "7-bit OLED I2C address (0x3C or 0x3D)")
set(OLED_SPEED "100000" CACHE STRING "I2C bus speed (100000 or 400000)")
option(OLED_TEST "Build a standalone OLED diagnostic instead of the menu" OFF)
if(OLED_CONTROLLER STREQUAL "SH1106")
    set(OLED_RAM_WIDTH 132)
elseif(OLED_CONTROLLER STREQUAL "SSD1306")
    set(OLED_RAM_WIDTH 128)
else()
    message(FATAL_ERROR "OLED_CONTROLLER must be SH1106 or SSD1306")
endif()
if(NOT OLED_SPEED MATCHES "^(100000|400000)$" OR NOT OLED_ADDRESS MATCHES "^(0x3[CcDd])$")
    message(FATAL_ERROR "Use OLED_SPEED=100000 or 400000 and OLED_ADDRESS=0x3C or 0x3D")
endif()
add_executable(os_project src/boot2.S src/startup.S src/Runtime.cpp src/main.cpp
    src/IrRemote.cpp src/Oled.cpp src/MenuApp.cpp src/HardwareUtil.cpp)
set_target_properties(os_project PROPERTIES SUFFIX ".elf" CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
target_include_directories(os_project PRIVATE include)
target_compile_options(os_project PRIVATE -Os -ffreestanding -ffunction-sections -fdata-sections
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti;-fno-threadsafe-statics;-fno-unwind-tables;-fno-asynchronous-unwind-tables;-fno-builtin;-Wall;-Wextra;-Werror>)
target_compile_definitions(os_project PRIVATE PROJECT_VERSION="${PROJECT_VERSION}"
    OLED_RAM_WIDTH=${OLED_RAM_WIDTH} OLED_ADDRESS=${OLED_ADDRESS} OLED_SPEED=${OLED_SPEED}
    OLED_TEST=$<BOOL:${OLED_TEST}>)
target_link_options(os_project PRIVATE -nostdlib -Wl,--gc-sections,--no-undefined
    "-T${CMAKE_CURRENT_SOURCE_DIR}/linker.ld" "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/os_project.map")
set_property(TARGET os_project APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/linker.ld;${CMAKE_CURRENT_SOURCE_DIR}/tools/pack.py")
add_custom_command(TARGET os_project POST_BUILD
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/pack.py" "$<TARGET_FILE:os_project>"
    VERBATIM)
