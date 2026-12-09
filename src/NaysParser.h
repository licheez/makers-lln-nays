#ifndef MAKERSLLNNAYS_NAYSPARSER_H
#define MAKERSLLNNAYS_NAYSPARSER_H

#include "NaysTypes.h"

namespace makerslln
{
    namespace nays
    {
        class NaysParser
        {
        public:
            void load(const char* source);
            FetchResult fetch();

        private:
            const char* _source = nullptr;
            const char* _cursor = nullptr;

            void skipWhitespaces();
            bool isEndOfInput() const;
            bool isEndOfToken() const;
            FetchResult generateErrorResult(const char* message) const;
            static FetchResult generateEndOfInputResult();
            static FetchResult generateSuccessResult(
                Action action,
                Note note = Note::None,
                Duration duration = Duration::None);
            Action parseAction();
            Note parseNote();
            Duration parseBaseDuration();
            uint8_t parseDurationModifiers();
            Duration parseDuration();

            FetchResult parseNoteInstruction();
            FetchResult parseSilenceInstruction();
            FetchResult parseOctaveInstruction(Action action) const;
        };
    }
}

#endif // MAKERSLLNNAYS_NAYSPARSER_H
