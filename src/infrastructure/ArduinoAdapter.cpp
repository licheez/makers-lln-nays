/**
 * @file ArduinoAdapter.cpp
 * @brief Bridges the player hardware operations to the Arduino core.
 * @see ArduinoAdapter.h
 */

#include "ArduinoAdapter.h"
#include <Arduino.h>

namespace makerslln
{
    namespace infrastructure
    {
        namespace arduino
        {
            void pinMode(const uint8_t pin, const PinMode mode)
            {
                // Translate the adapter enum to the Arduino core constants.
                switch (mode)
                {
                case PinMode::Input:
                    ::pinMode(pin, INPUT);
                    break;

                case PinMode::Output:
                    ::pinMode(pin, OUTPUT);
                    break;

                case PinMode::InputPullup:
                    ::pinMode(pin, INPUT_PULLUP);
                    break;
                }
            }

            uint32_t millis()
            {
                return ::millis();
            }

            void tone(const uint8_t pin, const uint16_t frequency)
            {
                ::tone(pin, frequency);
            }

            void noTone(const uint8_t pin)
            {
                ::noTone(pin);
            }

        } // arduino
    } // infrastructure
} // makerslln
