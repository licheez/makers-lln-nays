//
// Created by pierre on 08/12/2026.
//

/**
 * @file NaysPlayer.h
 * @brief Non-blocking player for NAYS musical instructions.
 *
 * @details Provides melody validation, playback control,
 * tempo and octave configuration, and time-based scheduling.
 * Musical instructions are parsed incrementally by NaysParser.
 *
 * @see NaysParser
 * @see NaysTypes.h
 */

#ifndef MAKERSLLNNAYS_NAYSPLAYER_H
#define MAKERSLLNNAYS_NAYSPLAYER_H

#define NAYS_MIN_TEMPO 20  ///< Minimum supported tempo in BPM.
#define NAYS_MAX_TEMPO 300 ///< Maximum supported tempo in BPM.

#define NAYS_MIN_OCTAVE 1  ///< Minimum supported octave.
#define NAYS_MAX_OCTAVE 7  ///< Maximum supported octave.

#include <stdint.h>
#include "NaysParser.h"

namespace makerslln
{
    namespace nays
    {
        /**
         * @brief Plays NAYS melodies through a buzzer.
         *
         * @details Validates musical instructions before playback
         * and executes them incrementally without blocking the
         * caller. Timing is managed through successive calls
         * to sync().
         *
         * The player delegates musical syntax recognition to
         * NaysParser and hardware operations to ArduinoAdapter.
         *
         * @note The player does not allocate dynamic memory
         * or copy the melody source.
         *
         * @see NaysParser
         */
        class NaysPlayer
        {
        public:
            /**
             * @brief Constructs a player for a given buzzer pin.
             *
             * @param pin Arduino digital pin connected to
             * the buzzer.
             *
             * @note Does not perform hardware initialization.
             * Call begin() before starting playback.
             */
            explicit NaysPlayer(uint8_t pin);

            /**
             * @brief Returns the configured tempo.
             *
             * @return Tempo in quarter notes per minute (BPM).
             */
            uint16_t tempo() const
            {
                return _tempo;
            }

            /**
             * @brief Returns the stored octave.
             *
             * @return Octave number within the supported range.
             * @note Octave commands encountered during playback update this value.
             */
            uint8_t octave() const
            {
                return _octave;
            }

            /**
             * @brief Initializes the player and its buzzer pin.
             *
             * @param tempo Initial tempo in BPM.
             * @param octave Initial octave.
             *
             * @return nullptr on success, or a non-owning
             * error message if a parameter is invalid.
             *
             * @note The buzzer pin is configured as an output
             * only after both parameters have been validated.
             *
             * @warning If the octave is invalid but the tempo
             * is valid, the tempo may already have been updated.
             */
            const char* begin(
                uint16_t tempo = 120,
                uint8_t octave = 4);

            /**
             * @brief Sets the playback tempo.
             *
             * @param tempo Tempo in quarter notes per minute
             * (BPM).
             *
             * @return nullptr on success, or a non-owning
             * error message if the tempo is outside the
             * supported range.
             *
             * @note An invalid value leaves the stored
             * tempo unchanged.
             *
             * @see NAYS_MIN_TEMPO
             * @see NAYS_MAX_TEMPO
             */
            const char* setTempo(uint16_t tempo);

            /**
             * @brief Sets the playback octave.
             *
             * @param octave Octave number.
             *
             * @return nullptr on success, or a non-owning
             * error message if the octave is outside the
             * supported range.
             *
             * @note An invalid value leaves the stored
             * octave unchanged.
             *
             * @see NAYS_MIN_OCTAVE
             * @see NAYS_MAX_OCTAVE
             */
            const char* setOctave(uint8_t octave);

            /**
             * @brief Validates and starts playing a melody.
             *
             * @param melody Pointer to a null-terminated
             * string containing NAYS musical instructions.
             *
             * @return Playback startup result, including the byte offset
             * of a validation error when applicable.
             *
             * @details A valid melody replaces the current playback and starts
             * on the next call to sync(). A validation failure preserves the
             * current playback. Null, empty, and whitespace-only sources
             * report an error at offset zero.
             *
             * @note The melody is not copied. The caller
             * retains ownership of the source string.
             *
             * @pre The player has been initialized by begin().
             * @pre A non-null source must remain alive and
             * unchanged throughout validation and playback.
             *
             * @see sync()
             * @see stop()
             */
            PlayResult play(const char* melody);

            /**
             * @brief Stops the current playback.
             *
             * @details Stops the buzzer and clears the
             * playback state.
             *
             * @note Does nothing if no melody is being played.
             */
            void stop();

            /**
             * @brief Indicates whether playback is active.
             *
             * @return true if a melody is being played,
             * including its silent intervals; false otherwise.
             */
            bool isPlaying() const;

            /**
             * @brief Synchronizes playback with the current time.
             *
             * @details Advances playback when the current
             * musical instruction has completed its duration.
             * Returns control to the caller without waiting
             * for a musical duration to elapse.
             * Consecutive notes are separated by a gap of up to 10 ms,
             * capped at 10% of the first note's duration and taken from
             * that note's time slot. Octave commands consume no time.
             *
             * @note This method must be called regularly,
             * typically from the Arduino loop() function. Timing resolution,
             * including whether a gap is audible, depends on that call interval.
             * Each slot starts when sync() processes its instruction. A late
             * call can therefore delay the start of the next slot.
             *
             * @see play()
             * @see isPlaying()
             */
            void sync();

        private:
            /**
             * @brief Digital pin connected to the buzzer.
             *
             * @note Assigned at construction and immutable
             * throughout the lifetime of the player.
             */
            const uint8_t _pin;

            /**
             * @brief Stored tempo in quarter notes per minute.
             */
            uint16_t _tempo = 120;

            /**
             * @brief Stored octave number.
             */
            uint8_t _octave = 4;

            /**
             * @brief Indicates whether playback is active.
             */
            bool _isPlaying = false;

            uint32_t _slotStart = 0; ///< Clock reading at the start of the current time slot, in ms.
            uint16_t _slotDuration = 0; ///< Full slot duration in ms, or zero before the first slot.
            uint16_t _toneDuration = 0; ///< Sounding portion of a note slot in ms.
            bool _toneActive = false; ///< Whether the buzzer is currently sounding.

            /**
             * @brief Stateful parser used for incremental playback.
             */
            NaysParser _parser;

            /**
             * @brief Validates the complete melody source.
             *
             * @details Checks the syntax of every musical
             * instruction and verifies that relative octave
             * changes remain within the supported range.
             * Rejects sources that contain no instructions.
             * Validation stops at the first detected error.
             *
             * @param melody Pointer to a null-terminated
             * string containing NAYS musical instructions.
             *
             * @return A ValidationResult containing no error
             * message on success, or an error message and
             * source position on failure.
             *
             * @note Uses a local parser and a simulated octave so the
             * current playback can continue if validation fails.
             *
             * @see ValidationResult
             * @see NaysParser::fetch()
             */
            ValidationResult validate(const char* melody) const;
        };
    } // nays
} // makerslln

#endif // MAKERSLLNNAYS_NAYSPLAYER_H
