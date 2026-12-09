cmake_minimum_required(VERSION 3.20)

option(MAKERS_LLN_NATIVE_TESTS
        "Build native unit tests" OFF)

if(NOT MAKERS_LLN_NATIVE_TESTS)
    find_program(ARDUINO_CLI NAMES arduino-cli REQUIRED)
    include(cmake/arduino-avr.cmake)
endif()

project(MakersLlnNays LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(makers_lln_nays STATIC
        src/NaysPlayer.cpp
        src/NaysPlayer.h
        src/infrastructure/ArduinoAdapter.cpp
        src/infrastructure/ArduinoAdapter.h
        src/NaysParser.cpp
        src/NaysParser.h
        src/NaysTypes.h
)

target_include_directories(makers_lln_nays PUBLIC src)

if(NOT MAKERS_LLN_NATIVE_TESTS)
    target_include_directories(makers_lln_nays PUBLIC
            "${ARDUINO_CORE}"
            "${ARDUINO_VARIANT}"
    )

    target_compile_definitions(makers_lln_nays PUBLIC
            F_CPU=${ARDUINO_F_CPU}
            ARDUINO=${ARDUINO_VERSION}
            ARDUINO_${ARDUINO_BOARD}
            ARDUINO_ARCH_AVR
    )
endif()