/**
 * @file NaysParser.cpp
 * @brief Implementation of the stateful NAYS instruction parser.
 *
 * @details Parses whitespace-delimited tokens directly from the source string,
 * without copying characters or allocating token buffers. The implementation
 * separates action recognition, note recognition, duration parsing, and result
 * construction. The public and private method contracts are documented in
 * NaysParser.h; the comments below explain implementation-specific decisions.
 *
 * @see NaysParser.h
 */

#include "NaysParser.h"

#include <ctype.h>

namespace makerslln
{
    namespace nays
    {
        void NaysParser::load(const char* source)
        {
            // Keep the original address for diagnostics and reset the reading
            // position. The caller retains ownership of the source string.
            _source = source;
            _cursor = source;
        }

        FetchResult NaysParser::fetch()
        {
            // Establish the entry invariant for action and note recognition:
            // after skipping separators and checking for end of input, the
            // cursor points to a significant character in the source.
            skipWhitespaces();

            if (isEndOfInput())
            {
                return generateEndOfInputResult();
            }

            // Capture the instruction start before any parser consumes bytes.
            const auto position = static_cast<uint16_t>(_cursor - _source);
            const Action action = parseAction();

            // Delegate each instruction to its dedicated parser. A candidate
            // note is not considered valid until its identifier and duration
            // have both been recognized.
            FetchResult result;

            switch (action)
            {
            case Action::PlayNote:
                result = parseNoteInstruction();
                break;

            case Action::PlaySilence:
                result = parseSilenceInstruction();
                break;

            case Action::OctaveUp:
            case Action::OctaveDown:
                result = parseOctaveInstruction(action);
                break;

            default:
                return generateErrorResult("Invalid action");
            }

            // Successful instructions report their starting position.
            // Errors retain the detection position supplied by their parser.
            if (result.status == FetchStatus::Success)
            {
                result.position = position;
            }

            return result;
        }

        bool NaysParser::isEndOfInput() const
        {
            // Short-circuit evaluation prevents dereferencing a null cursor.
            // The terminating null byte is not part of a musical token.
            return _cursor == nullptr || *_cursor == '\0';
        }

        void NaysParser::skipWhitespaces()
        {
            // Check the source boundary before dereferencing the cursor.
            // The unsigned char conversion satisfies the domain of isspace(),
            // including when plain char is signed on the target platform.
            while (!isEndOfInput() &&
                isspace(static_cast<unsigned char>(*_cursor)))
            {
                ++_cursor;
            }
        }

        bool NaysParser::isEndOfToken() const
        {
            // A token ends at either a whitespace separator or the end of the
            // source. Neither the separator nor the null byte is consumed here.
            return isEndOfInput() ||
                isspace(static_cast<unsigned char>(*_cursor));
        }

        FetchResult NaysParser::generateErrorResult(
            const char* message) const
        {
            // Both pointers refer to the same source array. Their difference
            // gives a zero-based byte offset without a separate position counter.
            // The offset describes the detection position, not necessarily the
            // first offending byte, and must fit the result field and ptrdiff_t.
            // No error state is stored in the parser.
            return {
                FetchStatus::Error,
                Action::None,
                Note::None,
                Duration::None,
                message,
                static_cast<uint16_t>(_cursor - _source)
            };
        }

        FetchResult NaysParser::generateEndOfInputResult() const
        {
            // Report the terminating null byte's offset, including any
            // trailing whitespace. An absent source has position zero.
            // Avoid subtracting null pointers when no source is loaded.
            const auto position = _cursor == nullptr
                ? static_cast<uint16_t>(0)
                : static_cast<uint16_t>(_cursor - _source);

            return {
                FetchStatus::EndOfInput,
                Action::None,
                Note::None,
                Duration::None,
                nullptr,
                position
            };
        }

        FetchResult NaysParser::generateSuccessResult(
            const Action action,
            const Note note,
            const Duration duration)
        {
            // The caller has already validated the supplied instruction data.
            // Leave the position at zero until fetch() assigns the token start.
            return {
                FetchStatus::Success,
                action,
                note,
                duration,
                nullptr,
                0
            };
        }

        Action NaysParser::parseAction()
        {
            // fetch() guarantees a non-null cursor on a significant byte.
            // Consequently, a one-byte lookahead is valid even when it reads
            // the terminating null character of an incomplete identifier.
            switch (*_cursor)
            {
            // A silence has its own two-character identifier, Pa. Consume it
            // only after both characters have been validated.
            case 'P':
                if (_cursor[1] == 'a')
                {
                    _cursor += 2;
                    return Action::PlaySilence;
                }

                return Action::Unrecognized;

            case '>':
                ++_cursor;
                return Action::OctaveUp;

            case '<':
                ++_cursor;
                return Action::OctaveDown;

            // Leave note candidates untouched. parseNote() is the only method
            // responsible for validating and consuming a note identifier.
            default:
                return Action::PlayNote;
            }
        }

        Note NaysParser::parseNote()
        {
            // The note branch of parseAction() does not move the cursor.
            // fetch() has already ensured that the first character exists, so
            // the next byte can safely be inspected, including a terminal null.
            const char first = _cursor[0];
            const char second = _cursor[1];

            // Recognition is atomic: keep an invalid sentinel until a complete
            // two-character identifier matches the grammar. The first letter
            // distinguishes supported natural and flat notes by case; the
            // second letter must match the required lowercase vowel.
            auto note = Note::Unrecognized;

            switch (first)
            {
            case 'D': if (second == 'o') note = Note::Do;
                break;
            case 'R': if (second == 'e') note = Note::Re;
                break;
            case 'r': if (second == 'e') note = Note::ReFlat;
                break;
            case 'M': if (second == 'i') note = Note::Mi;
                break;
            case 'm': if (second == 'i') note = Note::MiFlat;
                break;
            case 'F': if (second == 'a') note = Note::Fa;
                break;
            case 'L': if (second == 'a') note = Note::La;
                break;
            case 'l': if (second == 'a') note = Note::LaFlat;
                break;

            // Sol (So) and Si share the same first letter. The vowel resolves
            // the ambiguity for both natural and flat spellings.
            case 'S':
                if (second == 'o') note = Note::Sol;
                if (second == 'i') note = Note::Si;
                break;

            case 's':
                if (second == 'o') note = Note::SolFlat;
                if (second == 'i') note = Note::SiFlat;
                break;

            default:
                break;
            }

            // Commit the two-byte consumption only on success. An invalid
            // identifier leaves the cursor at the beginning of the token.
            if (note != Note::Unrecognized)
            {
                _cursor += 2;
            }

            return note;
        }

        Duration NaysParser::parseBaseDuration()
        {
            // A valid note or silence identifier has just consumed two bytes.
            // Its last byte is the vowel that may be repeated. Looking one byte
            // back avoids passing the note or action as a separate argument.
            const char vowel = _cursor[-1];

            // The identifier itself contributes one quarter note (16 units).
            // Each additional matching vowel adds another quarter note.
            auto units = static_cast<uint8_t>(Duration::Quarter);

            while (!isEndOfToken() && *_cursor == vowel)
            {
                // Reject a fifth beat before consuming its vowel. This retains
                // the position of the first character exceeding the base limit.
                if (units == static_cast<uint8_t>(Duration::Whole))
                {
                    return Duration::Unrecognized;
                }

                units += static_cast<uint8_t>(Duration::Quarter);
                ++_cursor;
            }

            // Only a token boundary or the first halving modifier may follow
            // the repeated vowels. Leave that modifier for the next stage.
            if (!isEndOfToken() && *_cursor != 'h')
            {
                return Duration::Unrecognized;
            }

            return static_cast<Duration>(units);
        }

        uint8_t NaysParser::parseDurationModifiers()
        {
            // Count operators rather than interpreting their effect. This keeps
            // the modifier parser independent of the base duration.
            uint8_t count = 0;

            // Six halvings are the largest possible number: the maximum base
            // duration is 64 units and the smallest supported duration is 1.
            // A seventh modifier is left unconsumed for the token-end check.
            while (!isEndOfToken() && *_cursor == 'h' && count < 6)
            {
                ++count;
                ++_cursor;
            }

            return count;
        }

        Duration NaysParser::parseDuration()
        {
            // Resolve the additive part first. An invalid base duration must
            // stop parsing immediately to preserve its diagnostic position.
            const Duration baseDuration = parseBaseDuration();

            if (baseDuration == Duration::Unrecognized)
            {
                return Duration::Unrecognized;
            }

            // The modifier parser only consumes a consecutive run of h bytes.
            // Any remaining non-separator character makes the token invalid.
            const uint8_t modifierCount = parseDurationModifiers();

            if (!isEndOfToken())
            {
                return Duration::Unrecognized;
            }

            // Repeated halving is division by 2^count. The count is bounded by
            // six, so the shift is safe and the unsigned divisor is nonzero.
            // Integer arithmetic avoids floating-point rounding and overhead.
            const auto units = static_cast<uint8_t>(baseDuration);
            const auto divisor = 1u << modifierCount;

            // Reject fractional elementary units instead of truncating them.
            // With the current base durations and modifier limit, every exact
            // quotient maps to a named Duration value.
            // An inexact division is detected after consuming the modifiers,
            // so its diagnostic offset is at the token boundary.
            if (units % divisor != 0)
            {
                return Duration::Unrecognized;
            }

            return static_cast<Duration>(units / divisor);
        }

        FetchResult NaysParser::parseNoteInstruction()
        {
            // Validate the pitch identifier before using the duration parser:
            // the latter relies on the identifier having consumed two bytes.
            // Each failed stage returns immediately with its own diagnostic.
            const Note note = parseNote();

            if (note == Note::Unrecognized)
            {
                return generateErrorResult("Invalid note");
            }

            const Duration duration = parseDuration();

            if (duration == Duration::Unrecognized)
            {
                return generateErrorResult("Invalid note duration");
            }

            // Publish a note instruction only when both pitch and duration
            // have been validated. No frequency or tempo is computed here.
            return generateSuccessResult(
                Action::PlayNote, note, duration);
        }

        // parseAction() has already consumed Pa. The same duration grammar
        // applies as for notes, and no pitch is needed in the result.
        FetchResult NaysParser::parseSilenceInstruction()
        {
            const Duration duration = parseDuration();

            if (duration == Duration::Unrecognized)
            {
                return generateErrorResult("Invalid silence duration");
            }

            return generateSuccessResult(
                Action::PlaySilence, Note::None, duration);
        }

        // The action parser has consumed exactly one octave command byte.
        // A command must occupy a token on its own; octave range validation
        // is the player's responsibility because the parser tracks no octave.
        FetchResult NaysParser::parseOctaveInstruction(
            Action action) const
        {
            if (!isEndOfToken())
            {
                return generateErrorResult("Invalid octave instruction");
            }

            return generateSuccessResult(action);
        }
    }
}