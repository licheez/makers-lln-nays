cmake_minimum_required(VERSION 3.20)

option(MAKERS_LLN_NATIVE_TESTS
        "Build native unit tests" OFF)

if (NOT MAKERS_LLN_NATIVE_TESTS)
    find_program(ARDUINO_CLI NAMES arduino-cli REQUIRED)
    include(cmake/arduino-avr.cmake)
endif ()

project(MakersLlnNays LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(makers_lln_nays STATIC
        src/MakersLlnNays.h
        src/NaysPlayer.cpp
        src/NaysPlayer.h
        src/infrastructure/ArduinoAdapter.h
        src/NaysParser.cpp
        src/NaysParser.h
        src/NaysTypes.h
)

target_include_directories(makers_lln_nays PUBLIC src)

if (NOT MAKERS_LLN_NATIVE_TESTS)

    target_sources(makers_lln_nays PRIVATE
            src/infrastructure/ArduinoAdapter.cpp
    )

    target_compile_options(makers_lln_nays PRIVATE
            -Os
    )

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

endif ()

if (MAKERS_LLN_NATIVE_TESTS)

    include(FetchContent)

    FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG release-1.12.1
    )

    FetchContent_MakeAvailable(googletest)

    enable_testing()

    add_executable(makers_lln_nays_tests
            tests/NaysParserTests.cpp
            tests/NaysPlayerTests.cpp
    )

    target_link_libraries(makers_lln_nays_tests PRIVATE
            makers_lln_nays
            GTest::gtest_main
    )

    include(GoogleTest)

    gtest_discover_tests(makers_lln_nays_tests)

endif ()
