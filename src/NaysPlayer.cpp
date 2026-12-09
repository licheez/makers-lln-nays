//
// Created by pierre on 08/12/2026.
//

#include "NaysPlayer.h"
#include "infrastructure/ArduinoAdapter.h"

#define STRINGIFY_IMPL(x) #x
#define STRINGIFY(x) STRINGIFY_IMPL(x)

namespace arduino = makerslln::infrastructure::arduino;

namespace makerslln
{
    namespace nays
    {
        NaysPlayer::NaysPlayer(const uint8_t pin): _pin(pin)
        {
        }

        const char* NaysPlayer::begin(
            const uint16_t tempo,
            const uint8_t octave)
        {
            const char* error = setTempo(tempo);
            if (error != nullptr)
                return error;

            error = setOctave(octave);
            if (error != nullptr)
                return error;

            arduino::pinMode(_pin, arduino::PinMode::Output);

            return nullptr;
        }

        const char* NaysPlayer::setTempo(const uint16_t tempo)
        {
            if (tempo < NAYS_MIN_TEMPO || tempo > NAYS_MAX_TEMPO)
                return "Tempo must be between "
                       STRINGIFY(NAYS_MIN_TEMPO)
                       " and "
                       STRINGIFY(NAYS_MAX_TEMPO)
                       " BPM";

            _tempo = tempo;

            return nullptr;
        }

        const char* NaysPlayer::setOctave(const uint8_t octave)
        {
            if (octave < NAYS_MIN_OCTAVE || octave > NAYS_MAX_OCTAVE)
                return "Octave must be between "
                       STRINGIFY(NAYS_MIN_OCTAVE)
                       " and "
                       STRINGIFY(NAYS_MAX_OCTAVE);

            _octave = octave;

            return nullptr;
        }

        const char* NaysPlayer::play(const char* melody)
        {
        }

        void NaysPlayer::stop()
        {
            if (!_isPlaying)
                return;

            arduino::noTone(_pin);

            _isPlaying = false;
        }
        
        bool NaysPlayer::isPlaying() const
        {
            return _isPlaying;
        }

        void NaysPlayer::sync()
        {
        }

    } // nays
} // makerslln