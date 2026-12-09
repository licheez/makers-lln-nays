//
// Created by pierre on 09/12/2026.
//

#ifndef MAKERSLLNNAYS_NAYSTYPES_H
#define MAKERSLLNNAYS_NAYSTYPES_H

#include <stdint.h>

namespace makerslln
{
    namespace nays
    {
        enum class FetchStatus : uint8_t
        {
            Success,
            EndOfInput,
            Error
        };

        enum class Action : uint8_t {
            None,
            PlayNote,
            PlaySilence,
            OctaveUp,
            OctaveDown,
            Unrecognized
        };
        
        enum class Note : uint8_t
        {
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
            Si,
            Unrecognized = 255
        };

        enum class Duration : uint8_t {
            None               = 0,
            SixtyFourth        = 1,
            ThirtySecond       = 2,
            DottedThirtySecond = 3,
            Sixteenth          = 4,
            DottedSixteenth    = 6,
            Eighth             = 8,
            DottedEighth       = 12,
            Quarter            = 16,
            DottedQuarter      = 24,
            Half               = 32,
            DottedHalf         = 48,
            Whole              = 64,
            Unrecognized       = 255
        };

        struct FetchResult
        {
            FetchStatus status;
            Action action;
            Note note;
            Duration duration;
            const char* errorMessage;
            uint16_t errorPosition;
        };
    }
}

#endif // MAKERSLLNNAYS_NAYSTYPES_H
