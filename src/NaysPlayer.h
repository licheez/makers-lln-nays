//
// Created by pierre on 08/12/2026.
//

#ifndef MAKERSLLNNAYS_NAYSPLAYER_H
#define MAKERSLLNNAYS_NAYSPLAYER_H

#define NAYS_MIN_TEMPO 20
#define NAYS_MAX_TEMPO 300

#define NAYS_MIN_OCTAVE 1
#define NAYS_MAX_OCTAVE 7

#include <stdint.h>

namespace makerslln
{
    namespace nays
    {
        class NaysPlayer
        {
        public:
            explicit NaysPlayer(uint8_t pin);

            uint16_t tempo() const
            {
                return _tempo;
            }

            uint8_t octave() const
            {
                return _octave;
            }

            const char* begin(uint16_t tempo = 120, uint8_t octave = 4);

            const char* setTempo(uint16_t tempo);
            const char* setOctave(uint8_t octave);

            const char* play(const char* melody);
            void stop();
            bool isPlaying() const;
            void sync();

        private:
            const uint8_t _pin;

            uint16_t _tempo = 120;
            uint8_t _octave = 4;
            bool _isPlaying = false;
        };
    } // nays
} // makerslln

#endif //MAKERSLLNNAYS_NAYSPLAYER_H
