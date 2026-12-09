/**
 * @file NaysParser.h
 * @brief Stateful, incremental parser for NAYS musical instructions.
 */

#ifndef MAKERSLLNNAYS_NAYSPARSER_H
#define MAKERSLLNNAYS_NAYSPARSER_H

#include "NaysTypes.h"

namespace makerslln
{
    namespace nays
    {
        /**
         * @brief Parses NAYS musical instructions from a null-terminated string.
         *
         * @details The parser reads one whitespace-delimited instruction at a time.
         * It recognizes musical notes, silences, and relative octave changes.
         * Note and silence identifiers carry a base duration of one quarter note;
         * repeated vowels extend that duration, and each lowercase 'h' halves it.
         *
         * The parser maintains two non-owning pointers into the source. It neither
         * copies the source nor allocates a token buffer. Its internal storage
         * requirements are independent of the number of instructions.
         *
         * Parsing is independent of Arduino hardware, tempo, and the current
         * playback octave. The caller interprets the returned instructions and
         * is responsible for stopping the parsing sequence on the first error.
         *
         * @see load(), fetch(), FetchResult
         */
        class NaysParser
        {
        public:
            /**
             * @brief Loads a source string and resets the parsing cursor.
             *
             * @param source Pointer to a null-terminated NAYS string, or nullptr
             *               to represent an absent source.
             *
             * @pre If source is not null, it points to a valid null-terminated
             *      character array that remains alive and unchanged while being parsed.
             * @pre Source offsets, including the terminating null byte, must be
             *      representable as ptrdiff_t and uint16_t.
             * @post Both the source pointer and the cursor point to source.
             *
             * @note No copying, allocation, or syntax validation is performed.
             *       Loading the same source again restarts parsing from its beginning.
             */
            void load(const char* source);

            /**
             * @brief Parses and returns the next musical instruction.
             *
             * @details Leading whitespace is skipped before the next instruction is
             * identified. A note or silence includes its duration; an octave command
             * must occupy a token on its own.
             *
             * @return A FetchResult with status FetchStatus::Success if an instruction
             *         is valid, FetchStatus::EndOfInput if no instruction remains,
             *         or FetchStatus::Error if invalid syntax or duration is detected.
             *
             * @details The returned position is a zero-based byte offset from the
             * beginning of the source:
             * - Success: beginning of the recognized instruction.
             * - EndOfInput: end of the source, or zero if no source is loaded.
             * - Error: cursor position when the error is detected.
             *
             * @post On success, the cursor points to the separator following the
             *       instruction or to the terminating null character.
             * @post At end of input, the cursor is null or points to the terminating
             *       null character. Further calls return EndOfInput until load().
             * @post On error, the cursor may have advanced while parsing the invalid
             *       instruction. The reported position is the current cursor offset.
             *
             * @warning The error state is not latched. Stop fetching on an error and
             *          call load() to restart or replace the source. Recovery by calling
             *          fetch() again without reloading is not part of the contract.
             */
            FetchResult fetch();

        private:
            /**
             * @brief Non-owning pointer to the beginning of the loaded source.
             * @details Used as the origin of zero-based source offsets. Null before
             * loading a source or after load(nullptr).
             */
            const char* _source = nullptr;

            /**
             * @brief Non-owning pointer to the next character to be parsed.
             * @details Advances through the source as characters are consumed.
             * It may be null or point to the terminating null character at end of input.
             */
            const char* _cursor = nullptr;

            /**
             * @brief Consumes consecutive whitespace characters.
             *
             * @post The cursor points to the next non-whitespace character, to the
             *       terminating null character, or remains null if no source is loaded.
             * @note Whitespace is classified using the standard C isspace() function.
             */
            void skipWhitespaces();

            /**
             * @brief Checks whether the source is absent or exhausted.
             * @return true if the cursor is null or points to the terminating null
             *         character; false otherwise.
             * @note Does not move the cursor.
             */
            bool isEndOfInput() const;

            /**
             * @brief Checks whether the current token has ended.
             * @return true at end of input or when the current character is whitespace;
             *         false otherwise.
             * @note Does not consume the separator or move the cursor.
             */
            bool isEndOfToken() const;

            /**
             * @brief Constructs an error result at the current cursor position.
             *
             * @param message Non-owning pointer to a null-terminated diagnostic
             * message. The message must remain valid while the result is in use.
             *
             * @return An Error result with no action, note or duration,
             * together with the diagnostic message and the zero-based
             * source position.
             *
             * @pre The source and cursor point into the same valid character
             * array, and their difference is representable as ptrdiff_t
             * and uint16_t.
             *
             * @note The position is measured in bytes, not Unicode characters.
             * It reflects the detection position, which may differ from
             * the first invalid character.
             *
             * @note Does not move the cursor or latch an error state.
             */
            FetchResult generateErrorResult(const char* message) const;

            /**
             * @brief Constructs a result indicating that no instruction remains.
             *
             * @return An EndOfInput result with no action, note, duration
             * or diagnostic message. The position identifies the end of
             * the source, or zero if no source is loaded.
             *
             * @note Does not move the cursor.
             */
            FetchResult generateEndOfInputResult() const;

            /**
             * @brief Constructs a successful musical instruction result.
             *
             * @param action The recognized musical action.
             * @param note The recognized note, or Note::None when not applicable.
             * @param duration The musical duration, or Duration::None
             * when not applicable.
             *
             * @return A Success result containing the supplied instruction
             * data, a null error message and an initially zero position.
             *
             * @pre The supplied action and associated fields have already
             * been validated.
             *
             * @note The instruction position is assigned by fetch()
             * before the result is returned to the caller.
             *
             * @note This helper does not validate its arguments
             * or modify the cursor.
             */
            static FetchResult generateSuccessResult(
                Action action,
                Note note = Note::None,
                Duration duration = Duration::None);

            /**
             * @brief Identifies the action at the beginning of a token.
             *
             * @pre The cursor points to a non-whitespace, non-null character in a valid
             *      null-terminated source, after whitespace has been skipped.
             * @return Action::PlaySilence for the identifier Pa, Action::OctaveUp or
             *         Action::OctaveDown for a relative octave command, Action::Unrecognized
             *         for an invalid silence identifier, or Action::PlayNote for a candidate
             *         note instruction whose syntax must still be validated by parseNote().
             *
             * @post A recognized silence consumes two characters; an octave command
             *       consumes one. A candidate note or invalid silence leaves the cursor
             *       unchanged.
             */
            Action parseAction();

            /**
             * @brief Recognizes and consumes a two-character musical note identifier.
             *
             * @details The first character determines the note family and accidental;
             * its case distinguishes supported natural and flat notes. The second
             * character is the required lowercase vowel. So and Si share the same
             * first character and are distinguished by that vowel.
             *
             * @pre The cursor points to a non-whitespace, non-null character within a
             *      valid null-terminated source. The next character can therefore be
             *      inspected safely, even if it is the terminating null character.
             * @return The recognized Note value, or Note::Unrecognized for an invalid
             *         or incomplete identifier.
             *
             * @post On success, the cursor advances by exactly two characters.
             * @post On failure, the cursor remains unchanged.
             * @note Duration is not parsed here. A recognized identifier implies a
             *       starting duration of one quarter note.
             */
            Note parseNote();

            /**
             * @brief Parses the base duration of a recognized note or silence.
             *
             * @details The initial two-character identifier represents one quarter note.
             * Each additional occurrence of its final vowel adds one quarter note,
             * up to a maximum base duration of four quarter notes (one whole note).
             * The first modifier 'h' is left for parseDurationModifiers().
             *
             * @pre A valid two-character note or silence identifier has just been
             *      consumed. The preceding character is its final vowel and can safely
             *      be accessed through the cursor.
             * @return Quarter, Half, DottedHalf, or Whole on success; Unrecognized
             *         if the base duration exceeds four beats or an unexpected character
             *         occurs before the modifier sequence.
             *
             * @post On success, the cursor points to the first 'h' or the end of the token.
             * @post On failure, the cursor points to the unexpected or excess character.
             * @note This method does not consume any duration modifiers.
             */
            Duration parseBaseDuration();

            /**
             * @brief Counts and consumes consecutive lowercase 'h' duration modifiers.
             *
             * @details Each modifier represents a division by two. At most six are
             * consumed, because the longest base duration contains 64 elementary units.
             *
             * @pre The cursor is positioned at the end of the parsed base duration,
             *      on the first modifier or at the end of the token.
             * @return The number of modifiers consumed, in the range [0, 6].
             *
             * @post The cursor points to the first character not consumed, including
             *       an excess seventh modifier if present.
             * @note This method does not calculate the duration or validate the token
             *       ending. Those responsibilities belong to parseDuration().
             */
            uint8_t parseDurationModifiers();

            /**
             * @brief Parses and validates the complete duration of a note or silence.
             *
             * @details Combines the base duration with the number of lowercase 'h'
             * modifiers. Each modifier halves the duration. Division must produce an
             * exact integer number of elementary duration units, and the entire token
             * must be consumed. No floating-point arithmetic is required.
             *
             * @pre A valid two-character note or silence identifier has just been
             *      recognized and consumed.
             * @return The resulting musical duration, or Duration::Unrecognized if
             *         the base duration, modifiers, or token termination are invalid.
             *
             * @post On success, the cursor points to the token separator or the end
             *       of input. On failure, it remains at the position reached by parsing.
             * @note A division that cannot be represented exactly is detected after
             *       consuming the modifiers, so the error position may be at token end.
             */
            Duration parseDuration();

            /**
             * @brief Parses a complete musical note instruction.
             *
             * @pre parseAction() returned Action::PlayNote without consuming the
             *      candidate note identifier.
             * @return A Success result containing PlayNote, the note and its duration,
             *         or an Error result if the note or duration is invalid.
             *
             * @post On success, the cursor points to the end of the token.
             * @post On failure, the cursor remains at the position reached by the
             *       failing note or duration parser.
             */
            FetchResult parseNoteInstruction();

            /**
             * @brief Parses the duration of a recognized silence instruction.
             *
             * @pre parseAction() recognized and consumed the two-character identifier Pa.
             * @return A Success result containing PlaySilence, Note::None and the
             *         duration, or an Error result if the duration is invalid.
             *
             * @post On success, the cursor points to the end of the token.
             * @post On failure, the cursor remains at the position reached by the
             *       duration parser.
             * @note Uses the same duration grammar as musical notes.
             */
            FetchResult parseSilenceInstruction();

            /**
             * @brief Validates the termination of a relative octave instruction.
             *
             * @param action The octave action already recognized by parseAction().
             * @pre action is Action::OctaveUp or Action::OctaveDown, and its command
             *      character has already been consumed.
             * @return A Success result with the octave action and no note or duration
             *         if the token ends immediately; an Error result otherwise.
             *
             * @post The cursor remains unchanged.
             * @note Does not enforce octave bounds or track the current octave.
             *       Those checks belong to the playback component.
             */
            FetchResult parseOctaveInstruction(Action action) const;
        };
    }
}

#endif // MAKERSLLNNAYS_NAYSPARSER_H
