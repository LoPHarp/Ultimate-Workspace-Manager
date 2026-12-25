# Windows: what works and what was checked

The program is written on Linux. Every push builds it for Windows on GitHub, runs the tests, starts the collected folder and takes pictures of it: [windows.yml](../.github/workflows/windows.yml), [check-windows.ps1](../tools/check-windows.ps1). The finished folder is in the run, under Artifacts.

The machine there has no sound card, no microphone, no Discord and no games, so "written" below means exactly that: the code compiles, nobody has used it on a real Windows computer yet.

| Part | State | How it is done | Where |
| --- | --- | --- | --- |
| Interface, notes, combiner, code hints, neural lab, CipherSort, password store | starts and opens its pages without errors, tests pass; the look of the pages was not reviewed | portable Qt | |
| Global hotkeys | written. **The automatic try over Notepad failed**: Ctrl+Alt+E left `150*2+7` as it was. Not clear yet whether the program or the script is at fault | `RegisterHotKey` | `src/platform/Hotkeys.cpp` |
| Text of another program, replacing it | written, same failed try | `SendInput`: Ctrl+C, Ctrl+V | `Desktop::sendKeys` |
| Git guard, downloads, file pocket | tests pass | portable | `src/core` |
| Diagnostics | written, the numbers were not compared | `NtQuerySystemInformation`, `GlobalMemoryStatusEx`, `GetIfTable2` | `src/app/SystemModules.cpp` |
| Smart Kill | list and closing by force: tests pass; closing by WM_CLOSE: written | Toolhelp, `WM_CLOSE`, then `TerminateProcess`. Programs come from the shortcuts of the start menu | `src/core/Processes.cpp` |
| Sound outputs, volume per program | written | `IMMDeviceEnumerator`, `IPolicyConfig`, `IAudioSessionManager2` | `src/platform/AudioWasapi.cpp` |
| Microphone presets | written | the preset goes to `uwm-mic.txt` next to `config.txt` of Equalizer APO, `config.txt` gets one line `Include: uwm-mic.txt`. Presets change with the program that listens to the microphone | the same file |
| Autostart | written | the `Run` key of the user in the registry | `src/app/App.cpp` |
| Discord status | tests pass with a stand-in for Discord | the pipe `\\.\pipe\discord-ipc-0` | `src/core/DiscordRpc.cpp` |
| Updates | reading the answer is tested, the button is not | `winget upgrade --all` | `src/core/Updates.cpp` |
| Text from screen | written | Tesseract must be installed, the picture comes from `QScreen::grabWindow` | `Desktop::screenshot` |

Start here: open the picture `hotkey.png` from the artifact `shots` of the last run, it shows what happened in Notepad.

What Windows does not have:

- the second microphone "UWM Clean Mic" with its spectrum. A virtual microphone needs a signed driver there, so Equalizer APO does the work;
- the temperature of the processor: Windows gives it only to drivers of the manufacturers.

## Build it yourself

Visual Studio 2022 (C++), CMake, Ninja, Qt 6.5 or newer with Qt Shader Tools. In the "x64 Native Tools" prompt with `bin` of Qt in `PATH`:

```
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build
powershell -File tools\pack-windows.ps1 build out\WorkspaceManager
```

libsodium is downloaded and built by CMake.
