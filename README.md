<div align="center">

**English** · [Русский](README.ru.md)

<img src="media/logo.png" width="96" alt="">

# Ultimate Workspace Manager

**One desktop program instead of a dozen small ones.**

![C++20](https://img.shields.io/badge/C%2B%2B20-6c6cf0?style=flat-square&labelColor=12121f)
![Qt 6 Quick](https://img.shields.io/badge/Qt_6-Quick-6c6cf0?style=flat-square&labelColor=12121f)
![libsodium](https://img.shields.io/badge/libsodium-6c6cf0?style=flat-square&labelColor=12121f)
![RNNoise](https://img.shields.io/badge/RNNoise-6c6cf0?style=flat-square&labelColor=12121f)
![Linux | Windows](https://img.shields.io/badge/Linux_|_Windows-6c6cf0?style=flat-square&labelColor=12121f)

<img src="media/en/demo.webp" width="100%" alt="Switching profiles, studio sound, Discord status, text from the screen and a neural net learning">

[Full quality video](media/en/demo.mp4) · all data in the video and pictures is made up

**[Download for Linux or Windows](https://github.com/LoPHarp/Ultimate-Workspace-Manager/releases/latest)**

</div>

## Why

It switches the whole workplace between coding, study and games, keeps a clean copy of the microphone, guards uncommitted work, reads text off the screen and answers from any window by a hotkey. C++20 and Qt 6 Quick, no web view. Linux (KDE Plasma, Wayland and X11) and Windows. Russian, Ukrainian and English inside.

| | |
| --- | --- |
| ![](media/en/deck.webp) | ![](media/en/sound.webp) |
| ![](media/en/neural.webp) | ![](media/en/diag.webp) |

## Profiles

| Coding | Study | Gaming |
| --- | --- | --- |
| ![](docs/screens/deck.webp) | ![](docs/screens/deck-study.webp) | ![](docs/screens/deck-gaming.webp) |

A profile is a JSON file: what to start, what to close, which sound output and microphone preset to use, what Discord should say. `Ctrl+Alt+1…9` switches it. The colour of the interface and the shape of the core in the middle change with the profile: eight colours, each with its own figure. The core moves to the music and warms up with the processor, and Settings has a demo mode that shows it all on its own.

## Modules

| Module | What it does |
| --- | --- |
| **Profiles** | Starts programs, folders and local servers. Smart Kill closes everything outside of the profile's own list: it asks politely first, and it never touches system processes. |
| **Sound and mic** | Outputs, volume per program, and a virtual microphone "UWM Clean Mic": low cut, RNNoise, gate, EQ, compressor, limiter. A studio view has a draggable equalizer curve and meters, and one button sets the microphone up by listening to the room and the voice. The preset follows the program that listens. |
| **Discord status** | Rich Presence with any text, button and timer. |
| **Notepad on top** | `Ctrl+Alt+Space` puts a translucent note over everything, Esc hides it. |
| **Code combiner** | Ticked files become one text with a tree on top, ready for a review or a chat. Understands `.gitignore`, can hand the job to your own Python script. |
| **Clipboard** | Repairs text copied from PDF and terminals, joins the last copies. Keys and passwords never go into the saved history. |
| **Code hints** | Select `std::lower_bound`, a regular expression, a timestamp, a JWT or a cron line in any program and get a card about it. Works offline. |
| **Instant math** | Select `150 usd in uah` and the answer replaces it. Units, percents, number systems, graphs. |
| **Git guard** | No commit for four hours? A copy of the working tree goes to a hidden ref. Branch, index and files stay as they are. |
| **Downloads** | Sorts by rules, shows the plan first, undoes the last run. |
| **File pocket** | Drag a file to the edge of the screen, pull it out in another program. |
| **CipherSort** | Sorts lists line by line and encrypts them. Files open in [CipherSort 3](https://github.com/LoPHarp/CipherSort) and the other way round. |
| **Text from screen** | Frames a part of the screen, reads it with Tesseract. A trade chat becomes a table of offers with prices, a log becomes a table by level. |
| **Updates** | dnf, apt, pacman, zypper, flatpak, snap, npm, pipx and winget behind one button. |
| **Neural lab** | A network written from scratch learns in front of you, another one made with the same engine reads digits. Chat with a local model through Ollama. |
| **Diagnostics** | Processor, memory, network, disks, a journal of everything the program did. |

| | |
| --- | --- |
| ![Clean microphone](docs/screens/audio.webp) | ![Git guard](docs/screens/git.webp) |
| ![Profiles and Smart Kill](docs/screens/profiles.webp) | ![Neural lab](docs/screens/neural.webp) |
| ![Trade chat read from the screen](docs/screens/ocr.webp) | ![Instant math](docs/screens/calc.webp) |

All data in the pictures is made up.

## Build

Fedora:

```
sudo dnf install cmake ninja-build gcc-c++ qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtshadertools-devel \
    libsodium-devel pulseaudio-libs-devel libXtst-devel rnnoise-devel tesseract
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build
build/src/uwm
```

Needs Qt 6.5 or newer. libsodium 1.0.19 or newer is taken from the system, and where it is older CMake builds its own copy. RNNoise, Tesseract, Git and the language packs of Tesseract are optional: without them only their own module is limited, and it says so.

`tools/pack-linux.sh build <prefix with Qt> out` makes a folder that runs without installing anything.

## Commands

The running copy listens, so any shortcut of the system or a script can use it:

```
uwm --profile gaming     uwm --scratchpad     uwm --calc
uwm --page git           uwm --ocr            uwm --hidden
```

## How it is built

```
src/core       logic without a window: calculator, neural net, Git copies, microphone, ciphers
src/platform   what every system does its own way: sound, global hotkeys, clipboard, screenshots
src/app        one controller per module, painted items, settings, tray
src/qml        interface: home, pages, overlays, controls, shaders
tests          the core and the system layer
```

- The core on the home screen is a fragment shader: signed distance fields, one pass, no textures. It slows down to 20 frames a second when another window is active and stops when nobody sees it.
- Global hotkeys go through KGlobalAccel, so they work on Wayland and can be changed in the system settings too.
- The clean microphone is a PulseAudio null sink with a remapped source. PipeWire speaks the same protocol.
- Copies of Git guard are commits made with a separate index (`GIT_INDEX_FILE`) and stored in `refs/uwm/wip/<branch>`.
- Lists are encrypted with Argon2id and XChaCha20-Poly1305 from libsodium. There was no outside audit.

On its own the program goes online for two things: currency rates of the National Bank of Ukraine and the list of updates. The online search for code hints and Discord status start only when switched on.

## Windows

The program builds for Windows too: every push is compiled there, tested, started and photographed by [a workflow](.github/workflows/windows.yml). Sound goes through WASAPI, the microphone is cleaned by Equalizer APO, hotkeys and Smart Kill use the Windows API. Hotkeys over other programs did not pass the automatic try yet. It has not been used on a real Windows desktop yet, [docs/WINDOWS.md](docs/WINDOWS.md) says what was checked and what was not.

## Licences of the parts

Qt (LGPL 3), libsodium (ISC), RNNoise (BSD), fonts Russo One, Onest and JetBrains Mono (OFL 1.1), Phosphor icons (MIT). Digits were learned from the MNIST set.
