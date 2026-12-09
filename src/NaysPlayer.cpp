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

// Two-level stringification expands configuration macros
// before converting their values into string literals.
// This keeps diagnostic messages consistent with the
// configured limits without duplicating their values.
#define STRINGIFY_IMPL(x) #x
#define STRINGIFY(x) STRINGIFY_IMPL(x)

namespace arduino = makerslln::infrastructure::arduino;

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

        const char* NaysPlayer::play(const char* melody)
        {
            // TODO: Validate the melody and initialize playback.
            (void)melody;

            return "Playback not implemented";
        }

        void NaysPlayer::stop()
        {
            // Avoid unnecessary hardware operations
            // when playback is already inactive.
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
            // TODO: Advance playback according to elapsed time.
        }

        ValidationResult NaysPlayer::validate(const char* melody)
        {
            // Reuse the playback parser to avoid allocating
            // a second parser or storing parsed instructions.
            _parser.load(melody);

            // Simulate relative octave changes locally,
            // without modifying the stored player octave.
            uint8_t octave = _octave;

            while (true)
            {
                const FetchResult result = _parser.fetch();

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
                    return {nullptr, 0};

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