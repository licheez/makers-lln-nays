#include <gtest/gtest.h>
#include <utility>
#include <vector>

#include "NaysPlayer.h"
#include "infrastructure/ArduinoAdapter.h"

using namespace makerslln::nays;

namespace
{
    // The native target links these Arduino adapter substitutes from this file.
    // An event records the clock time and the output frequency (zero for silence).
    using BuzzerEvent = std::pair<uint32_t, uint16_t>;
    uint32_t clockMillis;
    std::vector<BuzzerEvent> buzzerEvents;

    class NaysPlayerTests : public ::testing::Test
    {
    protected:
        NaysPlayer player{3};

        void SetUp() override
        {
            clockMillis = 0;
            buzzerEvents.clear();
            ASSERT_EQ(nullptr, player.begin());
        }

        void syncAt(uint32_t time)
        {
            clockMillis = time;
            player.sync();
        }
    };
}

namespace makerslln
{
    namespace infrastructure
    {
        namespace arduino
        {
            void pinMode(uint8_t, PinMode) {}

            uint32_t millis()
            {
                return clockMillis;
            }

            void tone(uint8_t, uint16_t frequency)
            {
                buzzerEvents.emplace_back(clockMillis, frequency);
            }

            void noTone(uint8_t)
            {
                buzzerEvents.emplace_back(clockMillis, 0);
            }
        }
    }
}

TEST_F(NaysPlayerTests, ValidMelodyReplacesPlaybackAndStartsOnNextSync)
{
    ASSERT_EQ(nullptr, player.play("Mi Mi").errorMessage);
    EXPECT_TRUE(player.isPlaying());
    EXPECT_TRUE(buzzerEvents.empty());
    syncAt(0);

    clockMillis = 100;
    const PlayResult replacement = player.play("La");
    ASSERT_EQ(nullptr, replacement.errorMessage);
    EXPECT_EQ(0u, replacement.errorPosition);
    EXPECT_TRUE(player.isPlaying());
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {100, 0}}), buzzerEvents);

    syncAt(101);
    syncAt(600);
    EXPECT_TRUE(player.isPlaying());
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {100, 0}, {101, 440}}), buzzerEvents);

    syncAt(601);
    EXPECT_FALSE(player.isPlaying());
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {100, 0}, {101, 440}, {601, 0}}),
              buzzerEvents);
}

TEST_F(NaysPlayerTests, InvalidMelodyPreservesPlaybackCursorOctaveAndTiming)
{
    ASSERT_EQ(nullptr, player.play("Mi La").errorMessage);
    syncAt(0);

    clockMillis = 100;
    const PlayResult invalid = player.play("> Mi X");
    EXPECT_STREQ("Invalid note", invalid.errorMessage);
    EXPECT_EQ(5u, invalid.errorPosition);
    EXPECT_EQ(4u, player.octave());
    EXPECT_TRUE(player.isPlaying());
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}}), buzzerEvents);

    syncAt(490);
    syncAt(500);
    syncAt(1000);
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {490, 0}, {500, 440}, {1000, 0}}),
              buzzerEvents);
    EXPECT_FALSE(player.isPlaying());
}

TEST_F(NaysPlayerTests, RejectsEmptySourcesAndOctaveOverflow)
{
    for (const char* source : {static_cast<const char*>(nullptr), "", " \t\n"})
    {
        const PlayResult empty = player.play(source);
        EXPECT_STREQ("Empty melody", empty.errorMessage);
        EXPECT_EQ(0u, empty.errorPosition);
    }

    ASSERT_EQ(nullptr, player.setOctave(7));
    const PlayResult overflow = player.play("Mi > La");
    EXPECT_STREQ("Maximum octave exceeded", overflow.errorMessage);
    EXPECT_EQ(3u, overflow.errorPosition);

    syncAt(500);
    EXPECT_FALSE(player.isPlaying());
    EXPECT_TRUE(buzzerEvents.empty());
}

TEST_F(NaysPlayerTests, BeginReportsInvalidTempoAndOctave)
{
    const char* tempoError = player.begin(NAYS_MIN_TEMPO - 1, 4);
    EXPECT_STREQ("Tempo must be between 20 and 300 BPM", tempoError);
    EXPECT_EQ(120u, player.tempo());

    const char* octaveError = player.begin(100, NAYS_MAX_OCTAVE + 1);
    EXPECT_STREQ("Octave must be between 1 and 7", octaveError);
    EXPECT_EQ(100u, player.tempo());
    EXPECT_EQ(4u, player.octave());
}

TEST_F(NaysPlayerTests, SettersAcceptBothLimitsAndPreserveValuesOnError)
{
    ASSERT_EQ(nullptr, player.setTempo(NAYS_MIN_TEMPO));
    EXPECT_EQ(NAYS_MIN_TEMPO, player.tempo());
    ASSERT_EQ(nullptr, player.setTempo(NAYS_MAX_TEMPO));
    EXPECT_NE(nullptr, player.setTempo(NAYS_MAX_TEMPO + 1));
    EXPECT_EQ(NAYS_MAX_TEMPO, player.tempo());

    ASSERT_EQ(nullptr, player.setOctave(NAYS_MAX_OCTAVE));
    EXPECT_EQ(NAYS_MAX_OCTAVE, player.octave());
    ASSERT_EQ(nullptr, player.setOctave(NAYS_MIN_OCTAVE));
    EXPECT_NE(nullptr, player.setOctave(NAYS_MIN_OCTAVE - 1));
    EXPECT_EQ(NAYS_MIN_OCTAVE, player.octave());
}

TEST_F(NaysPlayerTests, PlayRejectsOctaveUnderflow)
{
    ASSERT_EQ(nullptr, player.setOctave(NAYS_MIN_OCTAVE));
    const PlayResult result = player.play("Mi < La");

    EXPECT_STREQ("Minimum octave exceeded", result.errorMessage);
    EXPECT_EQ(3u, result.errorPosition);
    EXPECT_EQ(NAYS_MIN_OCTAVE, player.octave());
    EXPECT_FALSE(player.isPlaying());
    EXPECT_TRUE(buzzerEvents.empty());
}

TEST_F(NaysPlayerTests, SyncStopsIfAnOctaveChangeBecomesInvalidAfterPlay)
{
    ASSERT_EQ(nullptr, player.play("Mi > La").errorMessage);
    syncAt(0);
    ASSERT_EQ(nullptr, player.setOctave(NAYS_MAX_OCTAVE));
    syncAt(490);
    syncAt(500);

    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {490, 0}}), buzzerEvents);
    EXPECT_EQ(NAYS_MAX_OCTAVE, player.octave());
    EXPECT_FALSE(player.isPlaying());
}

TEST_F(NaysPlayerTests, RepeatedNotesHaveAGapInsideTheFirstNoteSlot)
{
    ASSERT_EQ(nullptr, player.play("Mi Mi").errorMessage);
    syncAt(0);
    syncAt(489);
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}}), buzzerEvents);

    syncAt(490);
    syncAt(499);
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {490, 0}}), buzzerEvents);
    EXPECT_TRUE(player.isPlaying());

    syncAt(500);
    syncAt(999);
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {490, 0}, {500, 330}}), buzzerEvents);

    syncAt(1000);
    EXPECT_FALSE(player.isPlaying());
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {490, 0}, {500, 330}, {1000, 0}}),
              buzzerEvents);
}

TEST_F(NaysPlayerTests, WrittenSilenceStartsAfterTheFullNoteDuration)
{
    ASSERT_EQ(nullptr, player.play("Mi Pa Mi").errorMessage);
    syncAt(0);
    syncAt(499);
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}}), buzzerEvents);

    syncAt(500);
    syncAt(999);
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {500, 0}}), buzzerEvents);
    EXPECT_TRUE(player.isPlaying());

    syncAt(1000);
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {500, 0}, {1000, 330}}), buzzerEvents);
}

TEST_F(NaysPlayerTests, LookaheadSkipsMultipleOctaveCommandsBeforeNextNote)
{
    ASSERT_EQ(nullptr, player.play("Mi > > < Mi").errorMessage);
    syncAt(0);
    syncAt(490);
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {490, 0}}), buzzerEvents);
    EXPECT_EQ(4u, player.octave());

    syncAt(500);
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {490, 0}, {500, 659}}), buzzerEvents);
    EXPECT_EQ(5u, player.octave());
}

TEST_F(NaysPlayerTests, TrailingOctaveCommandsDoNotShortenTheLastNote)
{
    ASSERT_EQ(nullptr, player.play("Mi > >").errorMessage);
    syncAt(0);
    syncAt(499);
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}}), buzzerEvents);
    EXPECT_EQ(4u, player.octave());

    syncAt(500);
    EXPECT_EQ((std::vector<BuzzerEvent>{{0, 330}, {500, 0}}), buzzerEvents);
    EXPECT_EQ(6u, player.octave());
    EXPECT_FALSE(player.isPlaying());
}

TEST_F(NaysPlayerTests, ShortNoteGapIsCappedAndSurvivesClockRollover)
{
    ASSERT_EQ(nullptr, player.play("Mihhhh > Mi").errorMessage);
    const uint32_t start = UINT32_MAX - 10;

    // At 120 BPM the first slot lasts 31 ms, with a 3 ms gap at its end.
    syncAt(start);
    syncAt(start + 27);
    EXPECT_EQ((std::vector<BuzzerEvent>{{start, 330}}), buzzerEvents);

    syncAt(start + 28);
    syncAt(start + 30);
    EXPECT_EQ((std::vector<BuzzerEvent>{{start, 330}, {start + 28, 0}}), buzzerEvents);

    syncAt(start + 31);
    EXPECT_EQ((std::vector<BuzzerEvent>{{start, 330}, {start + 28, 0}, {start + 31, 659}}),
              buzzerEvents);
    EXPECT_EQ(5u, player.octave());
}

TEST_F(NaysPlayerTests, SyncEmitsExpectedFrequencyForEveryNoteAndOctave)
{
    const char* const notes[] = {
        "Do", "re", "Re", "mi", "Mi", "Fa", "so", "So", "la", "La", "si", "Si"
    };

    // Equal-tempered frequencies rounded directly to Hz, from octave 1 to 7.
    const uint16_t frequencies[][12] = {
        {  33,   35,   37,   39,   41,   44,   46,   49,   52,   55,   58,   62},
        {  65,   69,   73,   78,   82,   87,   92,   98,  104,  110,  117,  123},
        { 131,  139,  147,  156,  165,  175,  185,  196,  208,  220,  233,  247},
        { 262,  277,  294,  311,  330,  349,  370,  392,  415,  440,  466,  494},
        { 523,  554,  587,  622,  659,  698,  740,  784,  831,  880,  932,  988},
        {1047, 1109, 1175, 1245, 1319, 1397, 1480, 1568, 1661, 1760, 1865, 1976},
        {2093, 2217, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3729, 3951}
    };

    uint8_t octave = 1;
    for (const auto& octaveFrequencies : frequencies)
    {
        ASSERT_EQ(nullptr, player.setOctave(octave));
        size_t pitch = 0;
        for (const char* note : notes)
        {
            SCOPED_TRACE(::testing::Message() << note << " in octave "
                                             << static_cast<int>(octave));
            ASSERT_EQ(nullptr, player.play(note).errorMessage);
            syncAt(0);
            ASSERT_EQ(1u, buzzerEvents.size());
            EXPECT_EQ(octaveFrequencies[pitch], buzzerEvents.front().second);

            player.stop();
            buzzerEvents.clear();
            ++pitch;
        }
        ++octave;
    }
}
