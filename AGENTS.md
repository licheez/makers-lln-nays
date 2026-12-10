# AGENTS.md — MakersLLN NAYS

## Purpose and scope

NAYS (Note As You Sing) is a standalone Arduino library for playing melodies on a buzzer using a simple, singable notation. The initial target is the Arduino Nano (ATmega328P). The repository is `makers-lln-nays`, part of the ArduinoLibs initiative at MakersLLN.

## Collaboration and development style

- Discuss design and naming with the maintainer in French. Write source identifiers, Doxygen documentation and code comments in English.
- Act as a critical engineering partner: challenge weak assumptions, explain trade-offs and suggest simpler alternatives. Do not agree merely for the sake of agreement.
- The maintainer owns architectural decisions. Discuss API changes, new abstractions and significant design changes before implementing them. For design-only requests, do not edit files.
- Work incrementally, one coherent change at a time. Avoid speculative features, unrelated refactoring and unnecessary dependencies.
- Inspect the existing implementation and tests before proposing changes. Preserve established naming, formatting, file layout, namespaces and local coding idioms. Do not impose a new style.
- Prefer simple, explicit contracts, clear names, guard clauses and limited responsibilities. Mandatory construction-time dependencies belong in the constructor.
- Document each new type, method and interface declaration immediately in English using Doxygen, consistent with the existing documentation. Update affected documentation when contracts change.
- Keep Git changes reviewable. The initial development workflow uses `main`; do not create branches, commit or push without the maintainer's explicit request.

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

- Use Google Test for native tests. Prefer exhaustive black-box tests exercising public behavior, including boundary values, malformed input, state transitions and error paths.
- Maintain the existing 100% measured coverage baseline. Do not claim coverage or a successful build unless actually measured in the relevant configuration. Report unavailable tooling or untested targets explicitly.
- Run relevant native tests and coverage after changes. Verify AVR compilation when feasible, especially after hardware-facing changes.
- Do not weaken existing tests merely to make a change pass. Fix defects or discuss changes to the specification with the maintainer.

## Development handoff — 2026-12-10

### Current implementation

- The parser and player are implemented and documented. `play()` returns a `PlayResult` with an error message and byte offset on failure. Validation uses a local parser so an invalid request leaves the current playback intact. A valid request replaces it and starts on the next `sync()` call.
- `sync()` schedules notes and rests using `millis()`. Consecutive notes have a gap of up to 10 ms, capped at 10% of the first note's duration and taken from its time slot. Pitch is rounded to whole hertz after octave scaling.
- `library.properties` declares `MakersLlnNays` version `0.1.0`, maintained by MakersLLN, with `architectures=avr` and `NaysPlayer.h` as the public include. `examples/BasicMelody/BasicMelody.ino` demonstrates playback on a passive piezo buzzer connected to D8 and GND.

### Completed checks

- The native coverage build passed all 93 Google Test cases. Tests cover validation, playback replacement, rejected requests, articulation, clock rollover, and all 84 note and octave combinations. The parser and player reached 100% of executable lines. The maintainer chose to keep CLion's GCC branch coverage reporting as configured, including compiler-generated exception branches.
- Doxygen 1.14.0 generated HTML from the README and all files under `src/` without warnings in strict mode. The configuration is in `Doxyfile`.
- The AVR library build passed. Arduino CLI 1.6.0 compiled `BasicMelody` with the local library for `arduino:avr:nano:cpu=atmega328`. The sketch used 5,218 bytes of program storage and 457 bytes of global RAM. Playback on physical hardware is still pending.

### Arduino Library Manager publication

1. Complete the README with installation, wiring, a minimal playback example, NAYS syntax, supported boards, and melody string lifetime. Upload and listen to `BasicMelody` on a Nano with a passive buzzer.
2. Verify that `MakersLlnNays` is available in the registry. Run `arduino-lint --library-manager submit --compliance strict` and repeat the native tests, coverage, Doxygen generation, and Nano sketch compilation on the release candidate.
3. Confirm `0.1.0` with the maintainer before publishing. With explicit authorization, tag and push the verified release, then submit the repository URL in `repositories.txt` via a pull request to [arduino/library-registry](https://github.com/arduino/library-registry/blob/main/README.md).
4. After indexing, install the published version through Arduino Library Manager and recompile `BasicMelody` using that installation.

Update this handoff only after an agreed milestone or explicit request. Distinguish accepted decisions from open proposals. Do not turn unconfirmed discussion into permanent requirements.
