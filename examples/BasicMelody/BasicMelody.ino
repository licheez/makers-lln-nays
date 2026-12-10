#include <MakersLlnNays.h>

// Connect a passive piezo buzzer between digital pin 8 and GND.
constexpr uint8_t buzzerPin = 8;
makerslln::nays::NaysPlayer player(buzzerPin);

// Opening phrase of the Jingle Bells chorus. Keep the source alive for playback.
const char melody[] = "Mi Mi Mii Mi Mi Mii Mi So Doooh Reh Miiii";

void setup()
{
    Serial.begin(9600);

    const char* error = player.begin(120, 4);
    if (error != nullptr)
    {
        Serial.println(error);
        return;
    }

    const makerslln::nays::PlayResult result = player.play(melody);
    if (result.errorMessage != nullptr)
    {
        Serial.print(F("Melody error at byte "));
        Serial.print(result.errorPosition);
        Serial.print(F(": "));
        Serial.println(result.errorMessage);
    }
}

void loop()
{
    // Call sync() frequently and avoid delays to keep the notes on time.
    player.sync();
}
