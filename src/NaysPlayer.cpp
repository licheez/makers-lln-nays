//
// Created by pierre on 08/12/2026.
//

/**
 * @file NaysPlayer.cpp
 * @brief Implementation of the non-blocking NAYS melody player.
 *
 * @details Implements player initialization, tempo and octave
 * configuration, melody validation, playback control and
 * time-based scheduling.
 *
 * Musical syntax recognition is delegated to NaysParser,
 * while hardware operations are delegated to ArduinoAdapter.
 *
 * The public and private method contracts are documented
 * in NaysPlayer.h. The comments below explain
 * implementation-specific decisions.
 *
 * @see NaysPlayer.h
 */

#include "NaysPlayer.h"
#include "infrastructure/ArduinoAdapter.h"

/** @brief Stringifies a token after expansion by STRINGIFY. */
#define STRINGIFY_IMPL(x) #x
/** @brief Expands a configuration macro before stringifying its value. */
#define STRINGIFY(x) STRINGIFY_IMPL(x)

namespace arduino = makerslln::infrastructure::arduino;

namespace
{
    /** @brief Equal-tempered frequencies from C7 to B7 in millihertz (A4 = 440 Hz). */
    constexpr uint32_t octaveSevenFrequenciesMilliHertz[] = {
        2093005, 2217461, 2349318, 2489016, 2637020, 2793826,
        2959955, 3135963, 3322438, 3520000, 3729310, 3951066
    };

    /**
     * @brief Converts a chromatic note and octave to a buzzer frequency.
     * @param note A playable pitch from Note::Do through Note::Si.
     * @param octave Octave in the supported range.
     * @return Frequency in hertz, rounded to a whole number.
     */
    uint16_t noteFrequency(makerslln::nays::Note note, uint8_t octave)
    {
        // The Note enum reserves zero. Each lower octave halves the frequency.
        const auto index = static_cast<uint8_t>(note) - 1;
        // Combine the octave shift and millihertz conversion before rounding to Hz.
        const uint32_t divisor = 1000UL << (7 - octave);
        return (octaveSevenFrequenciesMilliHertz[index] + divisor / 2) / divisor;
    }

    /**
     * @brief Checks whether the next timed instruction is a note.
     * @param parser Copy of the playback parser positioned after the current note.
     * @return True if the next note precedes any written silence or end of input.
     */
    bool nextTimedInstructionIsNote(makerslln::nays::NaysParser parser)
    {
        using namespace makerslln::nays;
        // Octave changes consume no time and can occur between adjacent notes.
        for (auto next = parser.fetch(); next.status == FetchStatus::Success;
             next = parser.fetch())
        {
            if (next.action == Action::PlayNote)
                return true;
            if (next.action == Action::PlaySilence)
                return false;
        }
        return false;
    }
}

namespace makerslln
{
    namespace nays
    {
        NaysPlayer::NaysPlayer(const uint8_t pin): _pin(pin)
        {
            // Hardware initialization is deferred to begin().
        }

        const char* NaysPlayer::begin(
            const uint16_t tempo,
            const uint8_t octave)
        {
            // Reuse the configuration setters to centralize
            // range validation and diagnostic messages.
            const char* error = setTempo(tempo);
            if (error != nullptr)
                return error;

            error = setOctave(octave);
            if (error != nullptr)
                return error;

            // Configure the hardware only after both
            // configuration parameters have been accepted.
            arduino::pinMode(_pin, arduino::PinMode::Output);

            return nullptr;
        }

        const char* NaysPlayer::setTempo(const uint16_t tempo)
        {
            // Reject invalid values before modifying
            // the stored configuration.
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
            // Reject invalid values before modifying
            // the stored configuration.
            if (octave < NAYS_MIN_OCTAVE || octave > NAYS_MAX_OCTAVE)
                return "Octave must be between "
                       STRINGIFY(NAYS_MIN_OCTAVE)
                       " and "
                       STRINGIFY(NAYS_MAX_OCTAVE);

            _octave = octave;

            return nullptr;
        }

        PlayResult NaysPlayer::play(const char* melody)
        {
            // Validate before touching the buzzer or moving the playback cursor.
            const ValidationResult result = validate(melody);
            if (result.errorMessage != nullptr)
                return {result.errorMessage, result.errorPosition};

            stop();
            _parser.load(melody);
            // A zero-length slot lets the next sync() fetch immediately.
            _slotDuration = 0;
            _isPlaying = true;
            return {nullptr, 0};
        }

        void NaysPlayer::stop()
        {
            // Avoid unnecessary hardware operations
            // when playback is already inactive.
            if (!_isPlaying)
                return;

            if (_toneActive)
                arduino::noTone(_pin);

            _toneActive = false;
            _isPlaying = false;
        }

        bool NaysPlayer::isPlaying() const
        {
            return _isPlaying;
        }

        void NaysPlayer::sync()
        {
            if (!_isPlaying)
                return;

            const uint32_t now = arduino::millis();
            // Unsigned subtraction keeps elapsed time valid across clock rollover.
            const uint32_t elapsed = now - _slotStart;
            // End the audible portion first. The remaining slot is the gap.
            if (_toneActive && elapsed >= _toneDuration)
            {
                arduino::noTone(_pin);
                _toneActive = false;
            }

            if (elapsed < _slotDuration)
                return;

            while (true)
            {
                const FetchResult result = _parser.fetch();
                if (result.status != FetchStatus::Success)
                {
                    stop();
                    return;
                }

                if (result.action == Action::OctaveUp ||
                    result.action == Action::OctaveDown)
                {
                    // Recheck the limit in case setOctave() was called since validation.
                    const int step = result.action == Action::OctaveUp ? 1 : -1;
                    if (setOctave(_octave + step) != nullptr)
                    {
                        stop();
                        return;
                    }
                    continue;
                }

                _slotStart = now;
                // There are 16 duration units per beat. Use 32-bit arithmetic
                // for the numerator on AVR, where int is 16 bits.
                _slotDuration = static_cast<uint8_t>(result.duration) * 60000UL /
                    (16UL * _tempo);

                if (result.action == Action::PlayNote)
                {
                    _toneDuration = _slotDuration;
                    if (nextTimedInstructionIsNote(_parser))
                    {
                        // Shorten the sound while preserving the full rhythmic slot.
                        const uint16_t tenth = _slotDuration / 10;
                        _toneDuration -= tenth < 10 ? tenth : 10;
                    }
                    arduino::tone(_pin, noteFrequency(result.note, _octave));
                    _toneActive = true;
                }
                return;
            }
        }

        ValidationResult NaysPlayer::validate(const char* melody) const
        {
            NaysParser parser;
            parser.load(melody);

            // Simulate relative octave changes locally,
            // without modifying the stored player octave.
            uint8_t octave = _octave;
            bool hasInstruction = false;

            while (true)
            {
                const FetchResult result = parser.fetch();

                // Preserve both diagnostic fields returned
                // by the parser and stop at the first error.
                if (result.status == FetchStatus::Error)
                    return {
                        result.errorMessage,
                        result.position
                    };

                // Reaching the end of the source without
                // encountering an error completes validation.
                if (result.status == FetchStatus::EndOfInput)
                    return {hasInstruction ? nullptr : "Empty melody", 0};

                hasInstruction = true;

                // Relative octave commands require semantic
                // validation because the parser does not
                // track the current octave.
                switch (result.action)
                {
                case Action::OctaveUp:
                    // Check the upper boundary before
                    // incrementing the simulated octave.
                    if (octave == NAYS_MAX_OCTAVE)
                        return {
                            "Maximum octave exceeded",
                            result.position
                        };

                    ++octave;
                    break;

                case Action::OctaveDown:
                    // Check the lower boundary before
                    // decrementing the simulated octave.
                    if (octave == NAYS_MIN_OCTAVE)
                        return {
                            "Minimum octave exceeded",
                            result.position
                        };

                    --octave;
                    break;

                default:
                    // Notes and silences have already been
                    // validated by the parser and require
                    // no additional validation at this stage.
                    break;
                }
            }
        }

    } // nays
} // makerslln
