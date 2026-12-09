cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME XCX_1.0)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Libraries (third party)
    ${CMAKE_CURRENT_SOURCE_DIR}/Libraries/ST7735S/st7735.c

    # BSP (board support package)
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP/bsp_system.c
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP/bsp_led.c
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP/bsp_buzzer.c
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP/bsp_key.c
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP/bsp_uart.c
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP/bsp_timer.c
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP/bsp_adc.c
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP/bsp_i2c.c
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP/bsp_sonar.c
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP/bsp_tft.c

    # Application
    ${CMAKE_CURRENT_SOURCE_DIR}/App/app_main.c
    ${CMAKE_CURRENT_SOURCE_DIR}/App/app_tasks.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Libraries/ST7735S
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP
    ${CMAKE_CURRENT_SOURCE_DIR}/App
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
