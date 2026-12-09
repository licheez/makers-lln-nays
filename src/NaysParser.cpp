#include "NaysParser.h"

#include <ctype.h>

namespace makerslln
{
    namespace nays
    {
        void NaysParser::load(const char* source)
        {
            _source = source;
            _cursor = source;
        }

        FetchResult NaysParser::fetch()
        {
            skipWhitespaces();

            if (isEndOfInput())
            {
                return generateEndOfInputResult();
            }

            const Action action = parseAction();

            switch (action)
            {
            case Action::PlayNote:
                return parseNoteInstruction();

            case Action::PlaySilence:
                return parseSilenceInstruction();

            case Action::OctaveUp:
            case Action::OctaveDown:
                return parseOctaveInstruction(action);

            default:
                return generateErrorResult("Invalid action");
            }
        }
        
        bool NaysParser::isEndOfInput() const
        {
            return _cursor == nullptr || *_cursor == '\0';
        }

        void NaysParser::skipWhitespaces()
        {
            while (!isEndOfInput() &&
                isspace(static_cast<unsigned char>(*_cursor)))
            {
                ++_cursor;
            }
        }

        bool NaysParser::isEndOfToken() const
        {
            return isEndOfInput() ||
                isspace(static_cast<unsigned char>(*_cursor));
        }

        FetchResult NaysParser::generateErrorResult(const char* message) const
        {
            return {
                FetchStatus::Error,
                Action::None,
                Note::None,
                Duration::None,
                message,
                static_cast<uint16_t>(_cursor - _source)
            };
        }

        FetchResult NaysParser::generateEndOfInputResult()
        {
            return {
                FetchStatus::EndOfInput,
                Action::None,
                Note::None,
                Duration::None,
                nullptr,
                0
            };
        }

        FetchResult NaysParser::generateSuccessResult(
            const Action action,
            const Note note,
            const Duration duration)
        {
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
            if (isEndOfToken())
            {
                return Action::None;
            }

            switch (*_cursor)
            {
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

            default:
                return Action::PlayNote;
            }
        }

        Note NaysParser::parseNote()
        {
            if (isEndOfToken())
            {
                return Note::None;
            }

            const char first = _cursor[0];
            const char second = _cursor[1];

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

            if (note != Note::Unrecognized)
            {
                _cursor += 2;
            }

            return note;
        }

        Duration NaysParser::parseBaseDuration()
        {
            const char vowel = _cursor[-1];

            auto units = static_cast<uint8_t>(Duration::Quarter);

            while (!isEndOfToken() && *_cursor == vowel)
            {
                if (units == static_cast<uint8_t>(Duration::Whole))
                {
                    return Duration::Unrecognized;
                }

                units += static_cast<uint8_t>(Duration::Quarter);
                ++_cursor;
            }

            if (!isEndOfToken() && *_cursor != 'h')
            {
                return Duration::Unrecognized;
            }

            return static_cast<Duration>(units);
        }

        uint8_t NaysParser::parseDurationModifiers()
        {
            uint8_t count = 0;

            while (!isEndOfToken() && *_cursor == 'h' && count < 6)
            {
                ++count;
                ++_cursor;
            }

            return count;
        }

        Duration NaysParser::parseDuration()
        {
            const Duration baseDuration = parseBaseDuration();

            if (baseDuration == Duration::Unrecognized)
            {
                return Duration::Unrecognized;
            }

            const uint8_t modifierCount = parseDurationModifiers();

            if (!isEndOfToken())
            {
                return Duration::Unrecognized;
            }

            const auto units = static_cast<uint8_t>(baseDuration);
            const auto divisor = 1u << modifierCount;

            if (units % divisor != 0)
            {
                return Duration::Unrecognized;
            }

            return static_cast<Duration>(units / divisor);
        }

        FetchResult NaysParser::parseNoteInstruction()
        {
            const Note note = parseNote();

            if (note == Note::None)
            {
                return generateErrorResult("Missing note");
            }

            if (note == Note::Unrecognized)
            {
                return generateErrorResult("Invalid note");
            }

            const Duration duration = parseDuration();

            if (duration == Duration::Unrecognized)
            {
                return generateErrorResult("Invalid note duration");
            }

            return generateSuccessResult(Action::PlayNote, note, duration);
        }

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

        FetchResult NaysParser::parseOctaveInstruction(Action action) const
        {
            if (!isEndOfToken())
            {
                return generateErrorResult("Invalid octave instruction");
            }

            return generateSuccessResult(action);
        }

    }
}
