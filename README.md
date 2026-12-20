# Bird Racer 2.7.0

**Created by Syed Musab** · [Project credits](AUTHORS.md)

On Windows x64, extract the whole archive to a writable folder and open `dist/BirdRacerV2.exe`. The game generates the scenery, bird models, and sound effects at runtime.

If Windows SmartScreen flags the unsigned executable, verify the source first. Only for a copy you trust, choose **More info** then **Run anyway**. You can also build from source below.

## Records and modes

Your last confirmed first bird, course, difficulty and countdown are restored at launch. Track selection shows the fastest human finish across modes. In multiplayer, switch results to the fastest player to see NEW BEST when they beat the old time. Change bird and Change track return to selection after regular races and Time Trials.

**Time Trial** is solo with no bots. Pickups are shuffled in groups of Shield, Boost and Magnet so every item works without opponents. Finish once to save a ghost. The next attempt shows the best trial path in blue, using the current bird model. It cannot collide, draft or collect items. Ghosts are separate from overall records. Each difficulty and course has its own settings.cfg.ghost27-<difficulty>-<course> file. Earlier ghosts stay on disk. Previous course records are kept under their original keys and the longer tracks use best27_ keys.

**Championship** is a single-session solo series against one to seven bots. Choose the opening course. All ten courses follow in internal course order, wrapping around. Each race awards 10, 8, 6, 5, 4, 3, 2 and 1 points from first to eighth. Select Next race to continue and Standings after round ten. Ties keep roster order. Bird and course changes are unavailable during the series. Main menu ends the series.

## Controls and camera

The first race after launch displays the controls for five racing seconds after GO. In split-screen each pilot sees a compact reminder in their own view. Players with both keyboard and controller inputs see the keyboard first and the controller halfway through. Under Audio and Video Settings, open Keyboard controls, select a P1 or P2 action, press Enter or click and press a new key. Esc cancels. Assigning a used key swaps the two actions. Supported keys include letters except P, digits, arrows, Shift, Ctrl, Space, Enter, comma, period and slash. Pause, menu shortcuts and gamepad controls stay fixed.

Field of view sets the base angle from 45 to 90 degrees (default 58). Reduce motion disables speed lines and camera shake. Older settings files still work. Added keys are bird, track, difficulty, countdown, fov, reduce, controls 2 and key0 through key21 (slots 7 and 18 retired) and best0 through best9 in seconds.

## Menus

Any connected gamepad in slots 0–3 can navigate. Use the D-pad or left stick to move, A to confirm, B to go back and Start to pause or resume. Release the stick or button between screens. On the track screen, move up or down to select track, difficulty or countdown, then left or right to change it. A starts the race. On the results screen RB switches players.

On Home, Esc or B highlights **Quit**. Confirm with Enter or A, or click Quit to save settings and close the game.

## Start a race

Choose **Play**, select a player count, choose each bird in turn, then pick a track. Use W/S or the arrow keys and Enter, or click a menu item. Esc goes back. In character selection, use Left/Right to cycle through all ten birds and Up/Down to change rows, or click a card. Confirm with Enter. Click Change bird on the track screen to return to the last player.

Choose **1 Player + Bots**, **2 Players Split-Screen**, or **2 Players Split-Screen + Bots**. Set the bot count with Left/Right or the minus and plus buttons. Bot races start with five opponents and allow one to seven. The two-player duel has none. Each course is a single lap. The results screen shows each player's time, speed and ring statistics. Tab switches players, R restarts a regular race and Esc returns home. A tilde marks a projected AI finish time.

| Action | Player 1 | Player 2 | Gamepad |
| --- | --- | --- | --- |
| Brake or drift while steering | Left Ctrl | Right Ctrl | LT |
| Steer | A / D | Left / Right | Left stick horizontally |
| Use powerup | Left Shift | Right Shift | X |
| Boost | Space | Enter | A |
| Pitch up / down | W / S | Up / Down | Left stick vertically |
| Roll left / right | Q / E | Comma / Period | LB / RB |
| Flight assist | F | Slash | Y |

The first two connected pads in slot order control P1 and P2 alongside their keyboard controls. In the additional three- and four-player modes, P1 and P2 use the keyboard and the first two connected pads control P3 and P4. If a required pad disconnects and there is no spare, the race pauses. Reconnect a controller and resume. Solo accepts both keyboard layouts for all actions. Esc or P pauses the race. Losing focus also pauses racing. The cursor returns on pause. Minimum window size is 640×360. F3 shows the optional diagnostics panel for three race seconds; press it again to hide the panel immediately.

Throttle is automatic. In solo, the arrows also steer and pitch. Hold Ctrl to brake and steer to drift. The boost meter starts at 35%. Each ring gives a speed burst and adds energy, with a bigger reward for a center hit. Hold Space or Enter to spend the stored energy. Regular ring positions are spaced by 84, 108 or 132 units on Easy, Medium or Hard respectively and cycle through blue, green, purple, orange, pink and yellow.

Hold brake while steering to drift. At drift skill 3 the charge meter fills in 1.65 seconds. Its sparks change from blue to orange to pink. Release the brake or stop steering to spend the charge on a burst lasting up to 2.3 seconds.

## Birds

Each bird has six ratings. Speed sets cruise and maximum speed. Acceleration changes how quickly you build speed. Handling changes the pitch and turn rates. Capacity determines how long a full meter lasts. Drift skill affects charge time. Weight reduces speed loss and steering deflection on impact. Everyone has the same collision radius.

| Bird | Perk | Flaw |
| --- | --- | --- |
| Snowy Owl | Heavy and steady on impact | Slow acceleration |
| Peregrine Falcon | High straight-line speed | Wide turns |
| Golden Eagle | A full boost lasts 34% longer than average | Slowest acceleration |
| Kingfisher | 50% more speed from ring surges before speed limits | Timed items last 25% less |
| Sparrow | Tight turns | Lowest top speed |
| Hummingbird | Quickest acceleration | Loses more speed on impact |
| Raven | Charges drift 40% faster than average | Dirt slows it for 50% longer |
| Phoenix | Gains a 1.6-second burst after an unblocked collision, Dirt or Pulse hit | Lower cruising speed |
| Albatross | Highest top speed | Slowest turning |
| Pelican | A full boost lasts 66% longer than average | Passive energy refill is 45% slower |

Every eighth position, starting with the fifth, holds a group of two or three rings spaced eight units apart. Collect the whole group for Ultimate Boost! The combined burst and ring surge respect the existing speed limit. A miss breaks the chain. The nearest pickup is at least 34 units from any ring.

## Powerups

Each HUD has a circular slot that pulses on pickup and shows the item icon, color and name. An empty circle means no item. Fly through a rotating diamond every 168, 216 or 264 units on Easy, Medium or Hard to fill an empty slot. Press Left Shift for P1, Right Shift for P2 or X on a controller. Bots use the same items. The order is shuffled with a fixed seed per course. The symbol on a nearby diamond matches your HUD. A full slot keeps the held item.

| Diamond | Item | Effect |
| --- | --- | --- |
| Cyan | Shield | Blocks one collision or hostile powerup. |
| Cream | Boost | Adds a 2.4-second burst without spending meter energy. |
| Copper | Dirt | Drops a cloud six units behind you. It slows the first racer to touch it for two seconds and expires after ten seconds. |
| Lavender | Teleport | Swaps positions with the closest unfinished racer ahead. You keep the item if there is no target. Skipped rings count as misses. Each ring scores once, and a swap cannot let you collect an earlier powerup or launch gate again. |
| Coral | Magnet | Pulls you toward ring centers for five seconds. |
| Mint | Pulse | Slows opponents within 24 course units for 1.35 seconds. |

## Race presentation

The starting card shows the selected track and P1 bird before the optional countdown. All players share the flyover, ring approach and chase shot. Racing and the clock start at GO.

Finish replay is on by default. Once all humans finish, each player gets a slow-motion clip in player order. The game uses the last two seconds of recorded poses and keeps results and Time Trial ghosts independent. Enter or gamepad A skips all remaining clips. Reduce motion uses a short static card and the regular countdown view, and skips finish replays.

Graphics quality defaults to High with more detailed local birds, denser scenery and 960×540 reflections on supported solo tracks. Balanced uses 640×360 reflections and lighter geometry. Split-screen keeps its existing reduced rendering cost. MSAA, reflections and bloom still have separate switches. The new settings.cfg keys are quality and finishReplay (0 or 1).

## Courses

Choose a course with Left/Right, Tab, Shift+Tab, the number keys or the mouse. Up/Down changes difficulty. C toggles the countdown. Press Enter to race. The preview shows the course through the race camera with the first player's bird.

All ten courses are twice their original length and 54 units wide. Each has S-bends, three chicanes and two hairpins. Obstacle counts refer to rows, which can include pairs. Counts are shown in Easy / Medium / Hard order.

| Key | Course | Length (m) | Rings | Items | Obstacles and landmarks |
| --- | --- | ---: | --- | --- | --- |
| 1 | Jungle Run | 5507 | 77 / 60 / 49 | 32 / 25 / 21 | 26 / 20 / 16 fallen trunks. Tropical canopy, palms and waterfalls |
| 2 | Antarctica | 5579 | 78 / 60 / 49 | 33 / 26 / 21 | 26 / 20 / 17 icebergs. Icebergs, blue glaciers and white sea ice |
| 3 | Lava Falls | 5651 | 79 / 61 / 51 | 33 / 26 / 21 | 26 / 20 / 17 basalt pillars. Molten river, basalt towers and volcanic slopes |
| 4 | Sakura Bay | 5418 | 76 / 59 / 48 | 32 / 25 / 20 | 25 / 19 / 16 shrine posts. Blossoms, drifting petals and red gates |
| 5 | Sunset Dunes | 5612 | 78 / 61 / 50 | 33 / 26 / 21 | 26 / 20 / 17 sandstone pillars. Pyramids, obelisks and oasis palms |
| 6 | Forest River | 5145 | 73 / 56 / 46 | 30 / 24 / 19 | 24 / 18 / 15 fallen firs. Pine forest and turquoise water |
| 7 | Alpine Village | 5773 | 80 / 64 / 51 | 34 / 27 / 22 | 27 / 21 / 17 timber towers. Chalets, docks and low river bends |
| 8 | Ridge Pass | 5234 | 74 / 57 / 46 | 31 / 24 / 20 | 24 / 19 / 15 stone stacks. High cliffs, striped balloons and steep descents |
| 9 | Arctic Night | 5535 | 77 / 60 / 50 | 33 / 25 / 21 | 26 / 20 / 16 aurora ice columns. Moonlight, northern lights and ice floes |
| 0 | Ice Tunnels | 6159 | 86 / 67 / 55 | 36 / 28 / 23 | 29 / 22 / 18 ice spires. Ice vaults, hanging icicles and open lagoons |

The map traces your progress in mint. Gold marks bots, blue marks human rivals and a white square marks the finish. The mint circle marks the start, white dots mark rings, orange dots mark checkpoints and the arrow shows your heading. NEAR shows nearby racers relative to your lane. The distance below compares you with the nearest rival along the course. Consecutive rings double then triple the duration of the ring boost. Missing a ring resets the chain.

Every track has a repeatable ring layout. Fly around the posts or over their tops. Fallen trunks also leave space below. Shields, rolls and active boost protect against impacts.

Each course uses its own sky gradient, light tint, water color and distance fog. By default the renderer adds bloom before drawing the HUD. The game requests 4x MSAA for the window and creates a separate multisample framebuffer for each race view where supported. It falls back to single-sample rendering on hardware without the required support.

## Music and effects

Keep `assets/audio` beside the executable. Sloppy Joe, Lost Soul x The Lost Souls Down, Duvet, Kills and How to Pretend share a shuffled playlist. The game picks a new song at GO, on returning to menus or results, and when a song ends. Pausing keeps the track playing. Every available track gets a turn before the next shuffle. Race transitions crossfade over one second. Music defaults to 35% and effects to 100%. Existing settings take priority.

The game looks for sloppy_joe, lost_souls, duvet, kills, how_to_pretend, engine, boost, ring, powerup, drift, collision and countdown with WAV, OGG, MP3 or FLAC extensions. Missing songs are skipped. If none load, a generated melody plays. Missing effects use generated sounds. The source assets live in `assets/audio` and the Windows copy lives in `dist/assets/audio`.

Before redistributing any MP3, confirm you have redistribution rights for that recording. Add verified artist credits in the Music section of `src/Credits.hpp` with the required credits. If you do not have permission, remove the affected files from both audio folders before packaging.

## Settings and credits

Settings and new ghosts share a BirdRacer folder under %APPDATA% on Windows, ~/Library/Application Support on macOS, and $XDG_CONFIG_HOME or ~/.config on Linux. On first launch, an existing settings.cfg beside the executable is copied into that folder. If the folder cannot be created the game uses the original location.

Choose **Audio and Video Settings**. Use W/S or Up/Down to select a row and A/D or Left/Right to adjust it. You can also drag sliders, click a choice or use the gamepad. Enter or A switches between the two choices on video rows. Brightness is neutral at 50%. Race stats is Off by default. Choose 3 seconds to show the left-hand diagnostics panel briefly after GO in every mode. This does not change the normal speedometer or boost meter. The pause menu has separate Master, SFX and Music sliders. If no playback device is available the game continues silently.

New installs start in borderless fullscreen. F11 or Alt+Enter switches to a resizable window and back. The 1280×720 layout scales with black bars as needed. Existing settings override the default. The picture keeps its aspect ratio and the mouse follows the scaled layout. The frame cap applies to all players. Simulation stays at 120 Hz.

The game saves `settings.cfg` in the user folder when you leave settings or close the game. Existing `master`, `music`, `sfx` and `brightness` values use the same 0–1 scale. Missing keys use defaults.

| Key | Values | Default |
| --- | --- | --- |
| fullscreen | 0 windowed, 1 fullscreen | 1 |
| fps | 30 or 60 | 60 |
| msaa | 0 off, 4 for 4x when supported | 4 |
| reflections | 0 off, 1 on for supported solo views | 1 |
| bloom | 0 off, 1 on | 1 |
| raceStats | 0 hidden, 1 visible for three seconds after GO | 0 |

The credits scroll automatically. Edit the lines in `src/Credits.hpp` and rebuild to change the story.

## Build from source

Extract the ZIP and open a terminal in the BirdRacer folder containing CMakeLists.txt. Use CMake 3.24 or newer, a C++20 compiler and an OpenGL 3.3 capable graphics driver. Keep the cmake folder with the project. It contains the patched Raylib audio module used for both build paths.

CMake uses the included Raylib 5.0 sources offline. If vendor/raylib is absent, FetchContent downloads the pinned source archive from GitHub and verifies its SHA-256 hash. To request a fresh download with the bundled folder present, add `-DBIRD_BUNDLED=OFF` to the configure command in a new build directory. No separate Raylib installation is required.

### Windows x64

To play the supplied build, open `dist/BirdRacerV2.exe` after extracting the whole ZIP. The dist/assets folder must stay beside the executable.

To rebuild, install Visual Studio 2022 with Desktop development with C++ and a Windows SDK. Install CMake and add it to PATH. Run `build_windows.bat` or use PowerShell.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
cmake --install build --config Release --prefix dist --component BirdRacerV2Runtime
.\dist\BirdRacerV2.exe
```

For MinGW-w64 with GCC, G++ and Ninja on PATH, use a fresh directory and configure with `cmake -S . -B build-mingw -G Ninja -DCMAKE_BUILD_TYPE=Release`. Substitute build-mingw for build in the two remaining CMake commands.

### Linux (Debian or Ubuntu)

```sh
sudo apt update
sudo apt install build-essential cmake libasound2-dev libgl1-mesa-dev libglu1-mesa-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev libxext-dev
cmake --version
```

If the system CMake is older than 3.24, install a newer CMake first. Use the shared commands below.

### macOS

Install the Command Line Tools if needed. Install CMake from its installer or with Homebrew if Homebrew is available.

```sh
xcode-select --install
brew install cmake
```

### Linux and macOS build commands

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
cmake --install build --config Release --prefix dist --component BirdRacerV2Runtime
./dist/BirdRacerV2
```

### Tests

```sh
cmake -S . -B build -DBIRD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

For the extended 700-race check, build BirdMatrix and follow the instructions in Tests/QA.md.

FlightLogic runs the bird and course checks without opening a window. Balance runs all ten birds against seven bots on each track and difficulty without a display. Use the same compiler and generator as the first configure. Flight and Controls open a hidden OpenGL window and need a working display. Flight checks every bird and course, shields, ring scoring, AI finishes and results. Linux builds with GCC or Clang also include Controls, which simulates two sets of keyboard and gamepad inputs. Controls also checks menu navigation, repeat timing, pause music, settings and quitting. The default frame cap is 60 FPS with VSync requested. Saved 30 FPS settings still apply. Hardware determines the actual frame rate.

## Project layout

```text
BirdRacer/
    CMakeLists.txt
    build_windows.bat
    README.md
    src/                    Game code and shaders
    assets/audio/           Seven instrumentals and optional effect files
    cmake/raudio.c          Patched Raylib 5.0 audio implementation
    vendor/raylib/          Offline dependency and license
    Tests/
        Smoke.cpp
        Input.cpp
        QA.md
    dist/
        BirdRacerV2.exe     Prebuilt Windows x64 game
        assets/audio/       Runtime copy of the music
    .github/workflows/      Build workflow
    build/                  Created by CMake locally
```

## Where to edit

| Files | Purpose |
| --- | --- |
| src/main.cpp | Window and main loop |
| src/Game.hpp and src/Game.cpp | Player, input, transitions, race updates and split screen |
| src/MenuInput.hpp | Gamepad menu input and scaled mouse coordinates |
| src/Menu.cpp and src/Credits.hpp | Home flight, mode menu, settings and credits |
| src/UI.hpp and src/UI.cpp | Screen names, character and track selection, HUD, pause and results |
| src/Bird.hpp and src/Bird.cpp | Flight, boost, shields, rings and collisions |
| src/AI.hpp and src/AI.cpp | Computer pilots, drafting and placement |
| src/Track.hpp and src/Track.cpp | Course paths and obstacles |
| src/Renderer.hpp, src/Renderer.cpp and src/Plumage.hpp | Cameras, 3D scenery, birds and effects |
| src/Audio.hpp and src/Audio.cpp | Music streaming, pooled effects and procedural sounds |
| src/Roster.hpp | The ten profiles, ratings, perks, flaws and bird colors |
| src/Climate.hpp | Sky, fog, light and water settings per course |
| src/Post.hpp and src/Post.cpp | Multisampling, resolve and bloom |
| src/Config.hpp | Physics, rating multipliers and timing |
| Tests/Smoke.cpp, Tests/Input.cpp and Tests/QA.md | Automated tests and release checks |
| CMakeLists.txt | Build targets and asset installation |

## License

The MIT license in LICENSE covers original Bird Racer code and documentation only. It excludes music and third-party components. See THIRD_PARTY_NOTICES and the bundled upstream licenses.
