//
// Created by pierre on 09/12/2026.
//

#ifndef MAKERSLLNNAYS_NAYSTYPES_H
#define MAKERSLLNNAYS_NAYSTYPES_H

#include <stdint.h>

namespace makerslln {
    namespace nays {

        enum class FetchStatus : uint8_t {
            Success,
            EndOfInput,
            Error
        };

        enum class Action : uint8_t {
            None,
            PlayNote,
            PlaySilence,
            OctaveUp,
            OctaveDown
        };

        enum class Note : uint8_t {
            None,
            Do,
            ReFlat,
            Re,
            MiFlat,
            Mi,
            Fa,
            SolFlat,
            Sol,
            LaFlat,
            La,
            SiFlat,
            Si
        };

        enum class Duration : uint8_t {
            None         = 0,
            Whole        = 1,
            Half         = 2,
            Quarter      = 4,
            Eighth       = 8,
            Sixteenth    = 16,
            ThirtySecond = 32,
            SixtyFourth  = 64
        };

        struct FetchResult {
            FetchStatus status;
            Action action;
            Note note;
            Duration duration;
            const char* errorMessage;
        };

    }
}

#endif // MAKERSLLNNAYS_NAYSTYPES_H