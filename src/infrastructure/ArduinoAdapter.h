#ifndef MAKERSLLN_ARDUINOADAPTER_H
#define MAKERSLLN_ARDUINOADAPTER_H

#include <stdint.h>

namespace makerslln
{
    namespace infrastructure
    {
        namespace arduino
        {
            enum class PinMode : uint8_t
            {
                Input,
                Output,
                InputPullup
            };

            void pinMode(uint8_t pin, PinMode mode);

            uint32_t millis();

            void tone(uint8_t pin, uint16_t frequency);

            void noTone(uint8_t pin);

        } // arduino
    } // infrastructure
} // makerslln

#endif // MAKERSLLN_ARDUINOADAPTER_H