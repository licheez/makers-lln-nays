# 🚀 MakersLLN — NAYS

### Non-blocking Melody Player for Arduino

![Arduino AVR](https://img.shields.io/badge/Arduino-AVR-00979D?logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C++-11-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/Build-CMake-064F8C?logo=cmake&logoColor=white)
![Google Test](https://img.shields.io/badge/Testing-Google%20Test-green)
[![License](https://img.shields.io/badge/License-MIT-blue)](LICENSE)

---

## 🎯 Overview

**MakersLlnNays** plays melodies on a passive buzzer using NAYS (Note As You Sing).
Playback is non-blocking, so your sketch can keep doing other work in `loop()`.

## 📦 Installation

- **Arduino IDE, from source.** Download the repository as a ZIP and choose
  **Sketch > Include Library > Add .ZIP Library…**. Open the `BasicMelody`
  sketch from **File > Examples**.
- **Arduino CLI, from a local checkout.** Run this command from the repository root.

  ```sh
  arduino-cli compile --fqbn arduino:avr:nano:cpu=atmega328 --library . examples/BasicMelody
  ```

Once the library is indexed, search for **MakersLlnNays** in Arduino Library
Manager.

## 🧩 Supported Boards

The library declares support for the Arduino AVR architecture (`avr`).
The `BasicMelody` example was compiled for a classic Arduino Nano with an
ATmega328P (`arduino:avr:nano:cpu=atmega328`). The maintainer confirmed on that
board that “Jingle Bells” plays on a passive piezo buzzer. Hardware validation
covers this Nano configuration.

## 🔌 Buzzer Wiring

Connect a **passive piezo buzzer** suitable for direct GPIO drive between
digital pin **D8** and **GND**. If it has a marked positive lead, connect that
lead to D8. To use a different pin, change the value passed to the player
constructor.

## 💡 Quick Start

```cpp
#include <MakersLlnNays.h>

makerslln::nays::NaysPlayer player(8);
const char melody[] = "Mi Mi Mii Mi Mi Mii Mi So Doooh Reh Miiii";

void setup()
{
    Serial.begin(9600);
    if (const char* error = player.begin(120, 4))
    {
        Serial.println(error);
        return;
    }

    const auto result = player.play(melody);
    if (result.errorMessage != nullptr)
    {
        Serial.println(result.errorMessage);
    }
}

void loop()
{
    player.sync();
}
```

The sketch plays the opening phrase of the “Jingle Bells” chorus.
`begin(120, 4)` sets the tempo to 120 quarter notes per minute and starts in
octave 4. Supported tempos range from 20 to 300 BPM. Call `sync()` frequently
to advance playback and keep note timing accurate. The bundled
[BasicMelody example](examples/BasicMelody/BasicMelody.ino) also prints the
zero-based byte offset of a melody error.

## 🎵 NAYS Syntax

Separate instructions with whitespace. Note names are case-sensitive.

| NAYS | `Do` | `re` | `Re` | `mi` | `Mi` | `Fa` | `so` | `So` | `la` | `La` | `si` | `Si` |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Pitch | C | D♭ | D | E♭ | E | F | G♭ | G | A♭ | A | B♭ | B |

- **Rests.** Use `Pa` for silence. Rests follow the same duration rules as notes.
- **Durations.** A bare note or rest lasts one quarter note. Repeat its final
  vowel to add one quarter note per repetition, up to four beats. Append
  lowercase `h` to halve the resulting duration once per `h`. The shortest
  representable duration is a sixty-fourth note. A division that would require
  a fraction of that unit is invalid.
- **Octaves.** Use `>` to go up one octave and `<` to go down one octave.
  Each command is a separate token and consumes no musical time. Octaves range
  from 1 to 7.

| Token | Meaning |
| --- | --- |
| `Mi` | E for one beat |
| `Mii` | E for two beats |
| `Miih` | E for one beat, after halving two beats |
| `Miiih` | E for one and a half beats |
| `Pah` | Rest for half a beat |
| `Doooo` | C for four beats |

`Mi > Mi < Pa` plays E in the current octave, plays E one octave higher, then
returns to the original octave for a rest. Consecutive notes have a short
articulation gap taken from the first note's duration.

## 📝 Melody String Lifetime

`play()` reads a null-terminated string directly from the caller's storage.
Keep that storage alive and its contents unchanged until playback ends,
`stop()` is called, or another valid melody replaces it. A string literal or a
global or static character array works well. A local array in `setup()` goes
out of scope before `loop()` can play it.

`play()` validates the complete string before accepting it. On success,
`PlayResult::errorMessage` is null and playback begins on the next call to
`sync()`. On failure, the result contains a message and a byte offset, and
any current playback continues.
