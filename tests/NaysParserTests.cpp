#include <gtest/gtest.h>
#include "NaysParser.h"

using namespace makerslln::nays;

TEST(NaysParserTests, FetchWithoutLoadingReturnsEndOfInput)
{
    NaysParser parser;

    const FetchResult result = parser.fetch();

    EXPECT_EQ(FetchStatus::EndOfInput, result.status);
    EXPECT_EQ(Action::None, result.action);
    EXPECT_EQ(Note::None, result.note);
    EXPECT_EQ(Duration::None, result.duration);
    EXPECT_EQ(nullptr, result.errorMessage);
    EXPECT_EQ(0, result.errorPosition);
}

TEST(NaysParserTests, NullSourceReturnsEndOfInput)
{
    NaysParser parser;
    parser.load(nullptr);

    EXPECT_EQ(FetchStatus::EndOfInput, parser.fetch().status);
}

TEST(NaysParserTests, EmptySourceReturnsEndOfInput)
{
    NaysParser parser;
    parser.load("");

    EXPECT_EQ(FetchStatus::EndOfInput, parser.fetch().status);
}

TEST(NaysParserTests, WhitespaceOnlyReturnsEndOfInput)
{
    NaysParser parser;
    parser.load(" \t\r\n  ");

    EXPECT_EQ(FetchStatus::EndOfInput, parser.fetch().status);
}

TEST(NaysParserTests, RepeatedFetchAfterEndOfInput)
{
    NaysParser parser;
    parser.load("");

    EXPECT_EQ(FetchStatus::EndOfInput, parser.fetch().status);
    EXPECT_EQ(FetchStatus::EndOfInput, parser.fetch().status);
    EXPECT_EQ(FetchStatus::EndOfInput, parser.fetch().status);
}

struct NoteTestCase
{
    const char* source;
    Note expectedNote;
};

class NaysParserNoteTests
    : public ::testing::TestWithParam<NoteTestCase>
{
};

TEST_P(NaysParserNoteTests, RecognizesNote)
{
    const auto& testCase = GetParam();

    NaysParser parser;
    parser.load(testCase.source);

    const FetchResult result = parser.fetch();

    ASSERT_EQ(FetchStatus::Success, result.status);
    EXPECT_EQ(Action::PlayNote, result.action);
    EXPECT_EQ(testCase.expectedNote, result.note);
    EXPECT_EQ(Duration::Quarter, result.duration);
    EXPECT_EQ(nullptr, result.errorMessage);
    EXPECT_EQ(0, result.errorPosition);

    EXPECT_EQ(FetchStatus::EndOfInput, parser.fetch().status);
}

struct SilenceTestCase
{
    const char* source;
    Duration expectedDuration;
};

class NaysParserSilenceTests
    : public ::testing::TestWithParam<SilenceTestCase>
{
};

TEST_P(NaysParserSilenceTests, RecognizesSilence)
{
    const auto& testCase = GetParam();

    NaysParser parser;
    parser.load(testCase.source);

    const FetchResult result = parser.fetch();

    ASSERT_EQ(FetchStatus::Success, result.status);
    EXPECT_EQ(Action::PlaySilence, result.action);
    EXPECT_EQ(Note::None, result.note);
    EXPECT_EQ(testCase.expectedDuration, result.duration);
    EXPECT_EQ(nullptr, result.errorMessage);
    EXPECT_EQ(0, result.errorPosition);

    EXPECT_EQ(FetchStatus::EndOfInput, parser.fetch().status);
}

struct OctaveTestCase
{
    const char* source;
    Action expectedAction;
};

class NaysParserOctaveTests
    : public ::testing::TestWithParam<OctaveTestCase>
{
};

TEST_P(NaysParserOctaveTests, RecognizesOctaveInstruction)
{
    const auto& testCase = GetParam();

    NaysParser parser;
    parser.load(testCase.source);

    const FetchResult result = parser.fetch();

    ASSERT_EQ(FetchStatus::Success, result.status);
    EXPECT_EQ(testCase.expectedAction, result.action);
    EXPECT_EQ(Note::None, result.note);
    EXPECT_EQ(Duration::None, result.duration);
    EXPECT_EQ(nullptr, result.errorMessage);
    EXPECT_EQ(0, result.errorPosition);

    EXPECT_EQ(FetchStatus::EndOfInput, parser.fetch().status);
}

class NaysParserInvalidOctaveTests
    : public ::testing::TestWithParam<const char*>
{
};

TEST_P(NaysParserInvalidOctaveTests, RejectsInvalidInstruction)
{
    NaysParser parser;
    parser.load(GetParam());

    const FetchResult result = parser.fetch();

    ASSERT_EQ(FetchStatus::Error, result.status);
    EXPECT_EQ(Action::None, result.action);
    EXPECT_EQ(Note::None, result.note);
    EXPECT_EQ(Duration::None, result.duration);
    EXPECT_STREQ("Invalid octave instruction", result.errorMessage);
    EXPECT_EQ(1, result.errorPosition);
}

class NaysParserInvalidActionTests
    : public ::testing::TestWithParam<const char*>
{
};

TEST_P(NaysParserInvalidActionTests, RejectsInvalidAction)
{
    NaysParser parser;
    parser.load(GetParam());

    const FetchResult result = parser.fetch();

    ASSERT_EQ(FetchStatus::Error, result.status);
    EXPECT_EQ(Action::None, result.action);
    EXPECT_EQ(Note::None, result.note);
    EXPECT_EQ(Duration::None, result.duration);
    EXPECT_STREQ("Invalid action", result.errorMessage);
    EXPECT_EQ(0, result.errorPosition);
}

class NaysParserWhitespaceTests
    : public ::testing::TestWithParam<const char*>
{
};

TEST_P(NaysParserWhitespaceTests, RecognizesTokenSeparator)
{
    NaysParser parser;
    parser.load(GetParam());

    const FetchResult first = parser.fetch();

    ASSERT_EQ(FetchStatus::Success, first.status);
    EXPECT_EQ(Note::Mi, first.note);
    EXPECT_EQ(Duration::Quarter, first.duration);

    const FetchResult second = parser.fetch();

    ASSERT_EQ(FetchStatus::Success, second.status);
    EXPECT_EQ(Note::Fa, second.note);
    EXPECT_EQ(Duration::Quarter, second.duration);

    EXPECT_EQ(FetchStatus::EndOfInput, parser.fetch().status);
}

class NaysParserInvalidNoteTests
    : public ::testing::TestWithParam<const char*>
{
};

TEST_P(NaysParserInvalidNoteTests, RejectsInvalidNote)
{
    NaysParser parser;
    parser.load(GetParam());

    const FetchResult result = parser.fetch();

    ASSERT_EQ(FetchStatus::Error, result.status);
    EXPECT_EQ(Action::None, result.action);
    EXPECT_EQ(Note::None, result.note);
    EXPECT_EQ(Duration::None, result.duration);
    EXPECT_STREQ("Invalid note", result.errorMessage);
    EXPECT_EQ(0, result.errorPosition);
}

struct InvalidBaseDurationTestCase
{
    const char* source;
    const char* expectedErrorMessage;
    uint16_t expectedErrorPosition;
};

class NaysParserInvalidBaseDurationTests
    : public ::testing::TestWithParam<InvalidBaseDurationTestCase>
{
};

TEST_P(NaysParserInvalidBaseDurationTests, RejectsInvalidBaseDuration)
{
    const auto& testCase = GetParam();

    NaysParser parser;
    parser.load(testCase.source);

    const FetchResult result = parser.fetch();

    ASSERT_EQ(FetchStatus::Error, result.status);
    EXPECT_EQ(Action::None, result.action);
    EXPECT_EQ(Note::None, result.note);
    EXPECT_EQ(Duration::None, result.duration);
    EXPECT_STREQ(testCase.expectedErrorMessage, result.errorMessage);
    EXPECT_EQ(testCase.expectedErrorPosition, result.errorPosition);
}

struct InvalidDurationModifierTestCase
{
    const char* source;
    const char* expectedErrorMessage;
    uint16_t expectedErrorPosition;
};

class NaysParserInvalidDurationModifierTests
    : public ::testing::TestWithParam<InvalidDurationModifierTestCase>
{
};

TEST_P(NaysParserInvalidDurationModifierTests, RejectsInvalidModifier)
{
    const auto& testCase = GetParam();

    NaysParser parser;
    parser.load(testCase.source);

    const FetchResult result = parser.fetch();

    ASSERT_EQ(FetchStatus::Error, result.status);
    EXPECT_EQ(Action::None, result.action);
    EXPECT_EQ(Note::None, result.note);
    EXPECT_EQ(Duration::None, result.duration);
    EXPECT_STREQ(testCase.expectedErrorMessage, result.errorMessage);
    EXPECT_EQ(testCase.expectedErrorPosition, result.errorPosition);
}

INSTANTIATE_TEST_SUITE_P(
    InvalidDurationModifiers,
    NaysParserInvalidDurationModifierTests,
    ::testing::Values(
        InvalidDurationModifierTestCase{
            "Mihhhhhhh", "Invalid note duration", 8},
        InvalidDurationModifierTestCase{
            "Pahhhhhhh", "Invalid silence duration", 8},
        InvalidDurationModifierTestCase{
            "MihX", "Invalid note duration", 3},
        InvalidDurationModifierTestCase{
            "Mihi", "Invalid note duration", 3},
        InvalidDurationModifierTestCase{
            "PahX", "Invalid silence duration", 3},
        InvalidDurationModifierTestCase{
            "Mihhhhh", "Invalid note duration", 7},
        InvalidDurationModifierTestCase{
            "Pahhhhh", "Invalid silence duration", 7},
        InvalidDurationModifierTestCase{
            "Miiihhhhh", "Invalid note duration", 9}
    )
);

INSTANTIATE_TEST_SUITE_P(
    InvalidBaseDurations,
    NaysParserInvalidBaseDurationTests,
    ::testing::Values(
        InvalidBaseDurationTestCase{
            "Miiiii", "Invalid note duration", 5},
        InvalidBaseDurationTestCase{
            "Paaaaa", "Invalid silence duration", 5},
        InvalidBaseDurationTestCase{
            "Mio", "Invalid note duration", 2},
        InvalidBaseDurationTestCase{
            "MiiX", "Invalid note duration", 3},
        InvalidBaseDurationTestCase{
            "Pao", "Invalid silence duration", 2},
        InvalidBaseDurationTestCase{
            "PaaX", "Invalid silence duration", 3},
        InvalidBaseDurationTestCase{
            "Mi/2", "Invalid note duration", 2},
        InvalidBaseDurationTestCase{
            "  Mio", "Invalid note duration", 4}
    )
);

INSTANTIATE_TEST_SUITE_P(
    InvalidNotes,
    NaysParserInvalidNoteTests,
    ::testing::Values(
        "Di",
        "Ro",
        "ro",
        "Mo",
        "mo",
        "Fi",
        "Li",
        "li",
        "Sa",
        "sa",
        "K",
        "M",
        "M ",
        "MI",
        "do"
    )
);

INSTANTIATE_TEST_SUITE_P(
    Whitespaces,
    NaysParserWhitespaceTests,
    ::testing::Values(
        "Mi Fa",
        "Mi\tFa",
        "Mi\nFa",
        "Mi\rFa",
        "Mi\vFa",
        "Mi\fFa"
    )
);

INSTANTIATE_TEST_SUITE_P(
    InvalidActions,
    NaysParserInvalidActionTests,
    ::testing::Values(
        "P",
        "Po",
        "Pi",
        "PX",
        "P "
    )
);

INSTANTIATE_TEST_SUITE_P(
    InvalidOctaves,
    NaysParserInvalidOctaveTests,
    ::testing::Values(
        ">>",
        "<<",
        "><",
        "<>",
        ">h",
        ">Mi",
        "<Pa"
    )
);

INSTANTIATE_TEST_SUITE_P(
    Octaves,
    NaysParserOctaveTests,
    ::testing::Values(
        OctaveTestCase{">", Action::OctaveUp},
        OctaveTestCase{"<", Action::OctaveDown}
    )
);

INSTANTIATE_TEST_SUITE_P(
    Silences,
    NaysParserSilenceTests,
    ::testing::Values(
        SilenceTestCase{"Pa", Duration::Quarter},
        SilenceTestCase{"Paa", Duration::Half},
        SilenceTestCase{"Paaa", Duration::DottedHalf},
        SilenceTestCase{"Paaaa", Duration::Whole},
        SilenceTestCase{"Pah", Duration::Eighth},
        SilenceTestCase{"Pahh", Duration::Sixteenth},
        SilenceTestCase{"Pahhh", Duration::ThirtySecond},
        SilenceTestCase{"Pahhhh", Duration::SixtyFourth},
        SilenceTestCase{"Paaah", Duration::DottedQuarter},
        SilenceTestCase{"Paaahh", Duration::DottedEighth},
        SilenceTestCase{"Paaahhh", Duration::DottedSixteenth},
        SilenceTestCase{"Paaahhhh", Duration::DottedThirtySecond}
    )
);

INSTANTIATE_TEST_SUITE_P(
    ChromaticScale,
    NaysParserNoteTests,
    ::testing::Values(
        NoteTestCase{"Do", Note::Do},
        NoteTestCase{"re", Note::ReFlat},
        NoteTestCase{"Re", Note::Re},
        NoteTestCase{"mi", Note::MiFlat},
        NoteTestCase{"Mi", Note::Mi},
        NoteTestCase{"Fa", Note::Fa},
        NoteTestCase{"so", Note::SolFlat},
        NoteTestCase{"So", Note::Sol},
        NoteTestCase{"la", Note::LaFlat},
        NoteTestCase{"La", Note::La},
        NoteTestCase{"si", Note::SiFlat},
        NoteTestCase{"Si", Note::Si}
    )
);