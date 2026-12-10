/**
 * @file ArduinoAdapter.h
 * @brief Hardware operations used by the NAYS player.
 */

#ifndef MAKERSLLN_ARDUINOADAPTER_H
#define MAKERSLLN_ARDUINOADAPTER_H

#include <stdint.h>

namespace makerslln
{
    namespace infrastructure
    {
        namespace arduino
        {
            /** @brief Pin configurations supported by the adapter. */
            enum class PinMode : uint8_t
            {
                Input, ///< Input without an internal pull-up.
                Output, ///< Digital output.
                InputPullup ///< Input with an internal pull-up.
            };

            /**
             * @brief Configures the mode of a digital pin.
             * @param pin Arduino digital pin number.
             * @param mode Requested pin configuration.
             */
            void pinMode(uint8_t pin, PinMode mode);

            /**
             * @brief Reads the Arduino uptime counter.
             * @return Elapsed milliseconds, wrapping at the 32-bit boundary.
             */
            uint32_t millis();

            /**
             * @brief Starts a continuous tone on a digital pin.
             * @param pin Arduino digital pin connected to the buzzer.
             * @param frequency Tone frequency in hertz.
             * @see noTone()
             */
            void tone(uint8_t pin, uint16_t frequency);

            /**
             * @brief Stops the tone on a digital pin.
             * @param pin Arduino digital pin connected to the buzzer.
             */
            void noTone(uint8_t pin);

        } // arduino
    } // infrastructure
} // makerslln

#endif // MAKERSLLN_ARDUINOADAPTER_H
