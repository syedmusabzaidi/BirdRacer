# Bird Racer 2.7.0 audit

Run these commands from the project root with CMake 3.24 or newer.

```sh
cmake -S . -B build -DBIRD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

On a machine without a display, select only the simulations.

```sh
ctest --test-dir build -C Release -R "^(Balance|FlightLogic)$" --output-on-failure --no-tests=error
```

Linux CI runs the full suite under Xvfb with Mesa. Windows and macOS CI build the game and both simulation targets. Run Flight locally on a desktop with OpenGL 3.3. Controls uses linker wrapping on Linux with GCC or Clang.

- Balance compares invalid difficulty values with Easy and Hard. It also checks 300 races for finite motion, bot impacts and finishes. Win rates are diagnostic.
- FlightLogic runs the bird, powerup, steering, boost and ring tests across all ten courses without opening a window.
- Flight also initializes the game and draws the menu, courses, HUD and results in a hidden window.
- Controls simulates keyboard and gamepad input, disconnects, settings, solo pickups, ghost playback, malformed frames and Championship progression. Warnings for intentionally damaged replays are expected.

## Extended race matrix

Build this optional target on a machine with an OpenGL 3.3 display. It opens a hidden window. On Linux without a desktop, use the same Xvfb setup as Flight. The test passes an empty settings path to avoid changing personal records.

```sh
cmake --build build --config Release --target BirdMatrix --parallel
./build/BirdMatrix
```

For a multi-configuration Windows build, run `build\Release\BirdMatrix.exe`. Pass a single mode number from 0 to 6 to isolate one set of 100 races. The mode order is solo with bots, duel, two with bots, three with bots, four with bots, Time Trial and Championship.

The matrix runs all ten birds as P1 on all ten tracks per mode. Other player slots rotate through the roster. Bot modes use seven bots. Difficulty and graphics settings vary across cases. Inputs are scripted, with boost, roll and pickup use. The simulation advances every physics tick and draws a sample during each race. Pixel checks catch blank player views. The program also checks finish times, energy, ring accounting, projected bot finishes and championship point totals. Each successful case prints one PASS line. This does not measure real-time performance.

## Visual regressions

- Start with countdown disabled. All panels should appear immediately after the starting card. Check player labels and control reminders with four players and seven bots.
- Pass a pickup in one panel. It should disappear in that view and remain visible for players behind it.
- Compare the blue replay with the same bird in a Time Trial. Check the wingspan and transparency.
- Have one player finish early. Check that water or lava remains visible during the finish orbit.
- Click a pause slider label and confirm volume stays unchanged. Drag the slider to change volume.
- From Results, change track, then back out to mode selection. Check the menu camera.

## Desktop checks

- Start with existing settings and confirm volume, bindings, records and frame cap survive a restart. Try F11 and Alt+Enter, then check mouse selection in a resized window.
- Switch water reflections off and on. Check a water track, Lava Falls and split-screen. Only a single view on water should allocate a 640 by 360 reflection. Check that the texture is released on leaving that view.
- Disconnect P3 while holding A in a four-player race. Check the pause message, reconnect on a different slot and resume. P4 should keep the same pad.
- Try P while rebinding a key. The game should wait for a valid key or Esc.
- Complete a Time Trial twice. Check that the ghost loads and the best time survives a slower run. Switch to a regular race and verify all six pickups are available.
- Finish a Championship, checking the course record as each round ends and the final standings after round ten.
- Listen through a music transition and check pause volume, engine pitch and pickup sounds with real speakers.

## Course checks

FlightLogic checks the ten course lengths, reverse headings, minimum feature gaps, decreasing ring and item counts and boost messages on all three difficulties.

- Follow both hairpins in solo and split-screen. Compare the mint route and close-range markers with racer positions.
- Look for beacon-marked obstacles, round rings and rotating diamond items. Cross a checkpoint, chain three rings, then miss one and check the next boost.
- Swap positions using Teleport and check the displaced pilot gets the message.
- Run Time Trial twice, then change difficulty. The saved ghost should only appear on the matching course and difficulty. Check that pre-2.7 times remain in settings.cfg and do not appear on these courses.

## HUD and pickup checks

- With Race stats Off, the left diagnostics must stay hidden in every race mode. Set it to 3 seconds and check that it appears only after GO and disappears after three race seconds. Press F3 to preview it again or hide it immediately. Restart a race and confirm the timer resets. The usual speedometer stays visible. Controls checks the default, settings save/load, F3 and the timer across all seven modes.

- Compare the home version with the CMake project version. Watch the menu bird fly past an obstacle row.
- Start a race and trigger slipstream during the first five seconds. Check both popup rows stay clear of controls and each queued message gets 1.5 seconds.
- Swap with another player and a bot. Check the user's target name, the displaced player's message and a blocked attempt.
- Fly through a diamond holding another item. Check the full-slot message, then spend the item and compare the next diamond icon with the HUD.
- Check the start, ring dots, checkpoints, heading arrow, finish and nearest-rival distance at both viewport widths.
- FlightLogic checks horizontal travel, ring coverage and repeatable pickups across all courses and difficulties. Flight also checks full-slot feedback.

## Music, rings and camera

- Check a five-song shuffle in menus and across races. Confirm Duvet, How to Pretend, Kills, Lost Souls and Sloppy Joe play. Cocoa and Cancun should stay silent.
- Fly through pairs and triples and miss one ring on a second pass. Only complete groups should announce Ultimate Boost!
- Compare Balanced and High on a water course, a night course and Lava Falls. Toggle MSAA and bloom independently. Check the finish stripe and edge lights.
- Confirm one cinematic view during split-screen countdown and separate views at GO. Test disabled countdown and Reduce motion.
- Finish at different times. Check clips in player order, three camera angles, both skip buttons, results, and a second race with replays off. Check the saved settings after relaunch.
