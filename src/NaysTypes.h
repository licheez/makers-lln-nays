//
// Created by pierre on 09/12/2026.
//

/**
 * @file NaysTypes.h
 * @brief Defines the common types used by the NAYS parser and player.
 *
 * @details Provides parsing statuses, musical actions, chromatic notes,
 * duration units and the result of fetching a musical instruction.
 * These definitions are independent of the Arduino hardware layer.
 */

#ifndef MAKERSLLNNAYS_NAYSTYPES_H
#define MAKERSLLNNAYS_NAYSTYPES_H

#include <stdint.h>

namespace makerslln
{
    namespace nays
    {
        /**
         * @brief Indicates the outcome of a fetch operation.
         *
         * @details A fetch either yields a valid musical instruction,
         * reaches the end of the source, or detects a syntax error.
         * End of input is a normal condition, not an error.
         */
        enum class FetchStatus : uint8_t
        {
            Success, ///< A valid instruction was fetched.
            EndOfInput, ///< No further instruction remains.
            Error ///< A syntax error was detected.
        };

        /**
         * @brief Identifies the kind of musical instruction to execute.
         *
         * @details Notes and silences carry a duration. Octave commands
         * change the current octave and have no associated note or duration.
         * None denotes a non-applicable action; Unrecognized denotes a
         * failed recognition during parsing.
         */
        enum class Action : uint8_t
        {
            None, ///< No applicable action.
            PlayNote, ///< Play the specified pitch for the specified duration.
            PlaySilence, ///< Remain silent for the specified duration.
            OctaveUp, ///< Raise the current octave by one.
            OctaveDown, ///< Lower the current octave by one.
            Unrecognized ///< An action identifier could not be recognized.
        };

        /**
         * @brief Identifies one of the twelve chromatic pitches independently
         * of its octave and duration.
         *
         * @details The pitches are ordered chromatically from Do (C) to Si (B).
         * Altered pitches are represented by flats. In NAYS notation, a
         * lowercase initial letter identifies a supported flat note.
         * The identifiers So and Si distinguish Sol and Si, respectively.
         *
         * @note None is not a musical silence; silences are represented by
         * Action::PlaySilence with Note::None.
         * @note Unrecognized is a parsing sentinel, not a playable pitch.
         */
        enum class Note : uint8_t
        {
            None, ///< No applicable pitch.
            Do, ///< C (Do), written Do.
            ReFlat, ///< D-flat (Re flat), written re.
            Re, ///< D (Re), written Re.
            MiFlat, ///< E-flat (Mi flat), written mi.
            Mi, ///< E (Mi), written Mi.
            Fa, ///< F (Fa), written Fa.
            SolFlat, ///< G-flat (Sol flat), written so.
            Sol, ///< G (Sol), written So.
            LaFlat, ///< A-flat (La flat), written la.
            La, ///< A (La), written La.
            SiFlat, ///< B-flat (Si flat), written si.
            Si, ///< B (Si), written Si.
            Unrecognized = 255 ///< A note identifier could not be recognized.
        };

        /**
         * @brief Represents a musical duration in sixty-fourth-note units.
         *
         * @details A whole note is 64 units and a quarter note is 16 units.
         * The numeric values are proportional to musical duration, allowing
         * exact integer arithmetic for supported subdivisions. In NAYS,
         * each additional matching vowel adds one quarter note and each
         * trailing lowercase h divides the accumulated duration by two.
         * Dotted durations are one and a half times their undotted values.
         *
         * @note For a tempo expressed in quarter notes per minute (BPM),
         * the nominal duration in milliseconds is units * 60000 / (16 * BPM).
         * The calculation requires a positive tempo and a valid duration.
         * @warning None and Unrecognized are sentinels, not playable durations.
         */
        enum class Duration : uint8_t
        {
            None = 0, ///< No applicable duration.
            SixtyFourth = 1, ///< Sixty-fourth note: 1/16 of a beat.
            ThirtySecond = 2, ///< Thirty-second note: 1/8 of a beat.
            DottedThirtySecond = 3, ///< Dotted thirty-second note: 3/16 of a beat.
            Sixteenth = 4, ///< Sixteenth note: 1/4 of a beat.
            DottedSixteenth = 6, ///< Dotted sixteenth note: 3/8 of a beat.
            Eighth = 8, ///< Eighth note: 1/2 of a beat.
            DottedEighth = 12, ///< Dotted eighth note: 3/4 of a beat.
            Quarter = 16, ///< Quarter note: 1 beat.
            DottedQuarter = 24, ///< Dotted quarter note: 1.5 beats.
            Half = 32, ///< Half note: 2 beats.
            DottedHalf = 48, ///< Dotted half note: 3 beats.
            Whole = 64, ///< Whole note: 4 beats.
            Unrecognized = 255 ///< Invalid or unsupported duration.
        };

        /**
         * @brief Describes the outcome of fetching one musical instruction.
         *
         * @details The status determines which fields are meaningful:
         * - Success: action identifies the instruction. A note and a duration
         *   are supplied for PlayNote; only a duration is supplied for
         *   PlaySilence. Octave commands have neither a note nor a duration.
         *   The position identifies the beginning of the instruction.
         * - EndOfInput: no instruction remains; action, note and duration
         *   are None, errorMessage is nullptr and position identifies the
         *   end of the source, or zero if no source is loaded.
         * - Error: action, note and duration are None; errorMessage and
         *   position describe the parsing failure.
         *
         * @note The error message is a non-owning pointer. The structure
         * does not allocate or release memory for it.
         *
         * @note The position is a zero-based byte offset from the beginning
         * of the source. On error, it reflects the parser's cursor when
         * the error is reported, not necessarily the first invalid byte.
         */
        struct FetchResult
        {
            FetchStatus status; ///< Outcome of the fetch operation.
            Action action; ///< Recognized action, or Action::None when not applicable.
            Note note; ///< Recognized pitch, or Note::None when not applicable.
            Duration duration; ///< Recognized duration, or Duration::None when not applicable.
            const char* errorMessage; ///< Non-owning error message; nullptr unless status is Error.
            uint16_t position; ///< Zero-based source offset associated with the fetch outcome.
        };

        /**
         * @brief Describes the outcome of a melody validation.
         *
         * @details A melody is valid when errorMessage is nullptr.
         * Otherwise, errorMessage describes the validation failure
         * and errorPosition identifies its location in the source.
         *
         * @note The error message is a non-owning pointer. The
         * structure does not allocate or release memory for it.
         *
         * @note The error position is a zero-based byte offset
         * from the beginning of the source.
         */
        struct ValidationResult
        {
            const char* errorMessage; ///< Error message, or nullptr on success.
            uint16_t errorPosition; ///< Error offset; zero on success.
        };

        /** @brief Result of a request to start melody playback. */
        struct PlayResult
        {
            const char* errorMessage; ///< Non-owning error message, or nullptr on success.
            uint16_t errorPosition; ///< Zero-based byte offset, or zero if no location applies.
        };

    }
}

#endif // MAKERSLLNNAYS_NAYSTYPES_H
