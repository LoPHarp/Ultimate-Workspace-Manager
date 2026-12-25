# Windows: what is ready and what is not

The program was written and tested on Linux. The core library, the interface and all settings are portable Qt code. The parts below touch the system directly. A Windows build has not been made yet, so expect small compiler errors on the first try.

| Part | State on Windows | What to write | Where |
| --- | --- | --- | --- |
| Interface, notes, combiner, calculator, code hints, neural lab, CipherSort, password store | portable | nothing | |
| Git guard, downloads, file pocket | portable | check on a real Windows disk: locked files, long paths | `src/core` |
| Discord status | written, not tested | the pipe `\\.\pipe\discord-ipc-0` is already in the code | `src/core/DiscordRpc.cpp` |
| Updates | written, tested on saved output only | `winget upgrade --all` runs from the same button | `src/core/Updates.cpp` |
| Microphone presets | half | the button "Equalizer APO" copies the preset as a ready `config.txt`: gain, low cut, EQ. Writing the file by itself when Discord or Telegram comes to the front: `GetForegroundWindow` plus a rule from the list | `MicSettings`, `AudioModule::apoConfig` |
| Sound outputs | none | a class next to `AudioPulse`: `IMMDeviceEnumerator` for the list, `IPolicyConfig` to change the default one, `IAudioSessionManager2` for volume per program | `src/platform/AudioBackend.h` |
| Global hotkeys | none | a class next to `X11Hotkeys` with `RegisterHotKey` and a native event filter | `src/platform/Hotkeys.cpp` |
| Text of another program, replacing it | none | `SendInput` for Ctrl+C and Ctrl+V. The rest of the logic is shared | `Desktop::sendKeys` |
| Smart Kill | none | list: `CreateToolhelp32Snapshot`, polite closing: `WM_CLOSE` to the windows, then `TerminateProcess` | `src/core/Processes.cpp` |
| Text from screen | half | Tesseract is called the same way, the screenshot goes through `QScreen::grabWindow` | `Desktop::screenshot` |
| Diagnostics | none | `GetSystemTimes`, `GlobalMemoryStatusEx` | `src/app/SystemModules.cpp` |

A module without its system part should only show what it lacks. That has to be checked with the first Windows build.
