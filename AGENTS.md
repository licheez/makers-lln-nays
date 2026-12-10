# AGENTS.md — MakersLLN NAYS

## Purpose and scope

NAYS (Note As You Sing) is a standalone Arduino library for playing melodies on a buzzer using a simple, singable notation. The initial target is the Arduino Nano (ATmega328P). The repository is `makers-lln-nays`, part of the ArduinoLibs initiative at MakersLLN.

## Project workflow

- The initial development workflow uses `main`.
- Use Doxygen for new type, method and interface declarations.

## Technical constraints

- C++11; retain compatibility with Arduino AVR and the Arduino Nano.
- No dynamic memory allocation, unnecessary external dependencies or blocking playback.
- Minimize RAM use; prefer constant-memory algorithms even if they require additional CPU work.
- Use fixed-width integer types where appropriate. Account for unsigned `millis()` rollover in elapsed-time comparisons.
- Do not introduce a dependency on MRW at this stage.
- Maintain a clean separation between parsing, playback orchestration and hardware access. Keep `Arduino.h` out of portable logic; use the existing infrastructure adapter and static linkage rather than runtime dependency injection.
- Use the existing CMake/arduino-cli setup and native-test configuration (`MAKERS_LLN_NATIVE_TESTS`). Preserve both native and AVR builds.

## NAYS parser

- The parser is stateful, pull-based, zero-copy and fail-fast, with constant auxiliary memory.
- Use a single parser implementation for both validation and execution. Validation may traverse the complete input before playback; playback then traverses it again using the same parser. Do not store a pre-parsed sequence of notes.
- The parser advances a cursor through variable-length whitespace-delimited tokens and reports the first error.
- The established public parser operations are `load(const char*)` and `fetch()` in the `makerslln::nays` namespace.
- `NaysTypes.h` contains shared types. Preserve the existing `FetchResult::position` contract and consult the source for exact enum values, fields and grammar.
- Notes, silences and octave commands are distinct actions. Chords are out of scope for the monophonic buzzer.
- Do not invent notation rules or change the accepted grammar without agreement. Existing parser tests are the reference for current syntax.

## NAYS player

- `NaysPlayer` orchestrates asynchronous playback. The buzzer pin is mandatory in its constructor.
- Playback is cooperative and entirely driven by `millis()`. The application repeatedly calls `sync()` from its main loop; do not use `delay()`, busy waits, threads or blocking playback loops.
- Preserve the established API and inspect the headers for exact signatures: `begin()`, `setTempo()`, `setOctave()`, `isPlaying()`, `stop()`, `sync()` and `play()`.
- Keep tempo bounds at 20–300 BPM. Read the actual source for octave limits and default settings rather than inferring them.
- `play()` must report whether the request can be accepted; validation must detect an invalid melody before playback starts. Keep parser mechanics out of the public player API where possible.
- Review existing ownership and lifetime assumptions for melody strings before making changes; zero-copy parsing requires the source to remain valid while in use.

## Verification

- Use Google Test for native tests and maintain the 100% executable-line coverage baseline for the parser and player.
- Verify AVR compilation when feasible, especially after hardware-facing changes.

## Development handoff — 2026-12-10

### Current implementation

- The parser and player are implemented and documented. `play()` returns a `PlayResult` with an error message and byte offset on failure. Validation uses a local parser so an invalid request leaves the current playback intact. A valid request replaces it and starts on the next `sync()` call.
- `sync()` schedules notes and rests using `millis()`. Consecutive notes have a gap of up to 10 ms, capped at 10% of the first note's duration and taken from its time slot. Pitch is rounded to whole hertz after octave scaling.
- `library.properties` declares `MakersLlnNays` version `0.1.0`, maintained by MakersLLN, with `architectures=avr` and `MakersLlnNays.h` as the public include. `examples/BasicMelody/BasicMelody.ino` demonstrates playback on a passive piezo buzzer connected to D8 and GND.

### Completed checks

- The native coverage build passed all 93 Google Test cases. Tests cover validation, playback replacement, rejected requests, articulation, clock rollover, and all 84 note and octave combinations. The parser and player reached 100% of executable lines. The maintainer chose to keep CLion's GCC branch coverage reporting as configured, including compiler-generated exception branches.
- Doxygen 1.14.0 generated HTML from the README and all files under `src/` without warnings in strict mode. The configuration is in `Doxyfile`.
- The AVR library build passed. Arduino CLI 1.6.0 compiled and uploaded the “Jingle Bells” version of `BasicMelody` to a classic Arduino Nano (`arduino:avr:nano:cpu=atmega328`). The sketch used 5,238 bytes of program storage and 477 bytes of global RAM. The maintainer confirmed successful playback on the Nano with a passive piezo buzzer.
- The README covers installation, wiring, a minimal sketch, NAYS syntax, board support and melody string lifetime. The README sketch compiled for the Nano AVR, and the README badges and section icons follow the MakersLLN MRW style.
- The Arduino Library Manager index had no matching library name or repository URL at the availability check. Arduino Lint 1.3.0 passed in strict submission mode with no errors or warnings on a copy without local build artifacts.

### Arduino Library Manager publication

1. Recheck that `MakersLlnNays` is available in the registry. Repeat `arduino-lint --library-manager submit --compliance strict`, the native tests, coverage, Doxygen generation, and Nano sketch compilation on the release candidate.
2. Confirm `0.1.0` with the maintainer before publishing. With explicit authorization, tag and push the verified release, then submit the repository URL in `repositories.txt` via a pull request to [arduino/library-registry](https://github.com/arduino/library-registry/blob/main/README.md).
3. After indexing, install the published version through Arduino Library Manager and recompile `BasicMelody` using that installation.

Update this handoff only after an agreed milestone or explicit request. Distinguish accepted decisions from open proposals. Do not turn unconfirmed discussion into permanent requirements.
