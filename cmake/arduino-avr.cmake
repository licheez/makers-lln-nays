# Default Arduino development board
set(ARDUINO_FQBN "arduino:avr:nano:cpu=atmega328"
        CACHE STRING "Arduino target board")

# Retrieve Arduino data directory
execute_process(
        COMMAND "${ARDUINO_CLI}" config get directories.data
        OUTPUT_VARIABLE ARDUINO_DATA_DIR
        OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY
)

file(TO_CMAKE_PATH "${ARDUINO_DATA_DIR}" ARDUINO_DATA_DIR)

# Retrieve board properties
execute_process(
        COMMAND "${ARDUINO_CLI}" board details
        --fqbn "${ARDUINO_FQBN}"
        --show-properties=expanded
        OUTPUT_VARIABLE ARDUINO_BOARD_PROPERTIES
        OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY
)

# Extract a property returned by Arduino CLI
function(arduino_get_property KEY OUTPUT)
    string(REPLACE "." "\\." PATTERN "${KEY}")

    string(REGEX MATCH
            "(^|\n)${PATTERN}=([^\r\n]*)"
            MATCH "${ARDUINO_BOARD_PROPERTIES}")

    if(NOT MATCH)
        message(FATAL_ERROR "Arduino property not found: ${KEY}")
    endif()

    set(${OUTPUT} "${CMAKE_MATCH_2}" PARENT_SCOPE)
endfunction()

# Extract board configuration
arduino_get_property("build.core.path" ARDUINO_CORE)
arduino_get_property("build.variant.path" ARDUINO_VARIANT)
arduino_get_property("compiler.path" ARDUINO_COMPILER)
arduino_get_property("build.mcu" ARDUINO_MCU)
arduino_get_property("build.f_cpu" ARDUINO_F_CPU)
arduino_get_property("build.board" ARDUINO_BOARD)
arduino_get_property("ide_version" ARDUINO_VERSION)

# Normalize paths
file(TO_CMAKE_PATH "${ARDUINO_CORE}" ARDUINO_CORE)
file(TO_CMAKE_PATH "${ARDUINO_VARIANT}" ARDUINO_VARIANT)
file(TO_CMAKE_PATH "${ARDUINO_COMPILER}" ARDUINO_COMPILER)

# Locate AVR compiler
find_program(ARDUINO_CXX
        NAMES avr-g++
        PATHS "${ARDUINO_COMPILER}"
        NO_DEFAULT_PATH
        REQUIRED
)

# Configure the AVR development environment
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR avr)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_CXX_COMPILER "${ARDUINO_CXX}")
set(CMAKE_CXX_FLAGS_INIT "-mmcu=${ARDUINO_MCU}")

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Display configuration summary
message(STATUS "Arduino board: ${ARDUINO_FQBN}")
message(STATUS "Arduino MCU: ${ARDUINO_MCU}")
message(STATUS "Arduino core: ${ARDUINO_CORE}")
message(STATUS "Arduino variant: ${ARDUINO_VARIANT}")
message(STATUS "Arduino compiler: ${ARDUINO_CXX}")