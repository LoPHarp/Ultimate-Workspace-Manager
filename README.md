<div align="center">

**English** · [Русский](README.ru.md) · [Українська](README.uk.md) · [Ελληνικά](README.el.md)

<img src="media/logo.png" width="96" alt="">

# Ultimate Workspace Manager

**One desktop program instead of a dozen small ones: profiles for work, study and games, a clean microphone, guards for your projects, text from the screen and your own neural net.**

![C++20](https://img.shields.io/badge/C%2B%2B20-6c6cf0?style=flat-square&labelColor=12121f)
![Qt 6 Quick](https://img.shields.io/badge/Qt_6-Quick-6c6cf0?style=flat-square&labelColor=12121f)
![libsodium](https://img.shields.io/badge/libsodium-6c6cf0?style=flat-square&labelColor=12121f)
![RNNoise](https://img.shields.io/badge/RNNoise-6c6cf0?style=flat-square&labelColor=12121f)
![Linux | Windows](https://img.shields.io/badge/Linux_|_Windows-6c6cf0?style=flat-square&labelColor=12121f)

<img src="media/en/demo.webp" width="100%" alt="">

<a href="media/en/demo.mp4">▶ Watch the full video</a>

**<a href="https://github.com/LoPHarp/Ultimate-Workspace-Manager/releases/latest">Download for Linux or Windows</a>** · <a href="https://lopharp.github.io/my-site/en/#/works/workspace-manager">Project page</a>

</div>

## Profiles

One hotkey (`Ctrl+Alt+1…9`) prepares the computer: starts what is needed, politely closes the rest, switches the sound output, the microphone preset and the Discord status. The colour of the interface and the figure in the middle change with the profile.

| Deck: every tool on one screen | Studio sound |
| --- | --- |
| ![](media/en/deck.webp) | ![](media/en/sound.webp) |
| **Neural lab** | **Diagnostics** |
| ![](media/en/neural.webp) | ![](media/en/diag.webp) |

<sub>All data in the pictures and video is made up.</sub>

## What's inside

| Module | What it does |
| --- | --- |
| **Profiles** | Starts programs, folders and local servers. Smart Kill closes what is outside the profile's list and never touches system processes. |
| **Sound and mic** | Outputs, volume per program and a virtual microphone with noise removal, gate, equalizer and compressor. One button sets it up by listening to you. |
| **Discord status** | Any text, button and timer in Rich Presence. |
| **Notepad on top** | `Ctrl+Alt+Space` puts a translucent note over everything. |
| **Code combiner** | Ticked files become one text with a tree on top. |
| **Clipboard** | Repairs text copied from PDF and terminals. Passwords never get into the history. |
| **Code hints** | Select `std::lower_bound`, a regex or a cron line anywhere and get a card about it, offline. |
| **Instant math** | Select `150 usd in uah` and the answer replaces it. |
| **Git guard** | No commit for hours? A copy of your work goes to a hidden ref, your branch stays as it is. |
| **Downloads** | Sorts by rules, shows the plan first, can undo. |
| **File pocket** | Drag a file to the edge of the screen, pull it out in another program. |
| **CipherSort** | Sorts lists and encrypts them, compatible with [CipherSort](https://github.com/LoPHarp/CipherSort). |
| **Text from screen** | Frame part of the screen and get text. A trade chat becomes a table of offers with prices. |
| **Updates** | dnf, apt, pacman, zypper, flatpak, snap, npm, pipx and winget behind one button. |
| **Neural lab** | A network written from scratch learns in front of you, another reads digits. Chat with a local model through Ollama. |
| **Diagnostics** | Processor, memory, network, disks and a journal of what the program did. |

## Download and run

Take the archive for your system from the [latest release](https://github.com/LoPHarp/Ultimate-Workspace-Manager/releases/latest), unpack it and run `start.sh` (Linux) or `WorkspaceManager.exe` (Windows). Nothing gets installed, Qt is inside. Linux needs Ubuntu 24.04, Fedora 39 or newer. For text from the screen install Tesseract (`sudo apt install tesseract-ocr`). The interface speaks Russian, Ukrainian and English.

## Build

Fedora (needs Qt 6.5 or newer):

```
sudo dnf install cmake ninja-build gcc-c++ qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtshadertools-devel \
    libsodium-devel pulseaudio-libs-devel libXtst-devel rnnoise-devel tesseract
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build
build/src/uwm
```

## How it is built

- C++20 and Qt 6 Quick, no web view. The figure on the home screen is a shader.
- Global hotkeys go through KDE, so they work on Wayland and X11.
- The neural net, its training and the microphone chain are written for this program; noise removal is RNNoise.
- Lists are encrypted with Argon2id and XChaCha20-Poly1305 (libsodium). There was no outside audit.
- Online on its own only for currency rates and the list of updates.

## Windows

The code also builds on Windows, where [every push is compiled and tested](.github/workflows/windows.yml). It has not been used on a real Windows desktop yet: [what was checked](docs/WINDOWS.md).

## Parts and licences

Qt (LGPL 3), libsodium (ISC), RNNoise (BSD), Tesseract language files (Apache 2.0), fonts Russo One, Onest, JetBrains Mono (OFL 1.1), Phosphor icons (MIT). Digits were learned from the MNIST set.
