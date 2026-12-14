---
name: luping-screen-recorder
version: 1.0.0
display_name: ScreenRecorder
display_name_en: ScreenRecorder
description: Record the Windows desktop, a physical-pixel screen region, or a specific window into MP4 or GIF with optional system/microphone audio using the bundled ScreenRecorder.exe CLI, or just open the recording window for the user to drive interactively. This skill should be used when the user asks to record screen, capture a screen area, make a GIF demo, 录屏, 录制屏幕, 录制区域, 录制窗口, 启动录屏, 打开录屏窗口, or produce a screen video on Windows.
description_zh: 在 Windows 上录制整个桌面、指定矩形区域或某个窗口，输出 MP4 或 GIF，支持系统声音、麦克风声音与录制延迟；也可以只打开录屏窗口让用户自己操作。当用户要求录屏、录制屏幕、录制区域、录制窗口、制作 GIF 演示、启动录屏或打开录屏窗口时使用。仅支持 Windows x64。
description_en: Record the Windows desktop, a physical-pixel screen region, or a specific window into MP4 or GIF with optional system/microphone audio and a start delay, or just open the recording window for the user to drive interactively. Use when the user asks to record a screen, capture a region, make a GIF demo, start the recorder, or produce a screen video. Windows x64 only.
---

# Screen Recorder

## Overview

Bundled `assets/ScreenRecorder.exe` (Windows x64, single file, zero dependency) has two modes: a scriptable CLI and a GUI. Choose the mode before anything else:
- User gave concrete recording parameters -> use the CLI wrapper (`scripts/record.cmd`).
- User only asked to start/launch the recorder -> open the GUI (`scripts/launch.cmd`) and let the user pick the region, format and save location.

Prefer these bundled entry points over hand-written capture code.

## Workflow

### Mode A: user supplied parameters

1. Resolve the recording region. All coordinates are **physical pixels** (negative `x`/`y` allowed on multi-monitor setups):
   - Whole virtual desktop -> `-Region desktop`
   - Fixed rectangle -> `-Region x,y,w,h` with positive `w`/`h`
   - A named window -> read its rectangle with Win32 `GetWindowRect` first; never guess coordinates.
2. Pick `-Format`: `mp4` (default; supports audio) or `gif` (silent loop; audio flags ignored).
3. Pick `-Duration` in seconds. Add `-Delay` when a lead-in is needed.
4. Pick `-Output`: a full path including the filename. Parent directories are created; an existing file is overwritten.
5. Add `-Speaker` and/or `-Mic` for MP4 audio.
6. Add `-Silent` for unattended runs (no windows, no dialogs; failures surface only as exit codes). Without it, the overlay and the "stop recording" toolbar appear; pressing `Esc` stops early and still saves.
7. Run `scripts/record.cmd`, inspect the exit code, then check that the output file exists and is non-empty.

### Mode B: user wants to drive the UI

Run `scripts/launch.cmd`. It starts the executable with no arguments, so the user selects the region, format, duration and output path in the GUI. The command returns immediately; do not wait for recording to finish and do not ask for parameters the user intends to choose on screen.

## Examples

`record.cmd` / `launch.cmd` are the entry points; they bypass restrictive PowerShell execution policies. Call the `.ps1` files directly only when script execution is allowed.

```powershell
# 10-second MP4 of the whole desktop, no UI
& .\scripts\record.cmd -Region desktop -Duration 10 -Output C:\Videos\demo.mp4 -Silent

# GIF of a 1280x720 region after a 5-second delay
& .\scripts\record.cmd -Region '100,80,1280,720' -Duration 8 -Delay 5 -Output D:\capture.gif -Format gif -Silent

# MP4 with system + microphone audio
& .\scripts\record.cmd -Region desktop -Duration 30 -Output C:\Videos\meeting.mp4 -Speaker -Mic -Silent

# Print bundled CLI usage
& .\scripts\record.cmd -Help

# Open the recording window for the user to operate
& .\scripts\launch.cmd
```

## Exit codes

| Code | Meaning |
| ---- | ------- |
| 0 | Success |
| 1 | Argument error (invalid or missing parameter) |
| 2 | Recording failed |
| 3 | Saving the output file failed |
| 4 | Wrapper only: process returned 0 but the output file is missing |

## Constraints and pitfalls

- `-Duration` blocks for that many seconds; for long recordings run the command in the background and poll the output file, respecting tool timeouts.
- Region values are physical pixels, not DIP; account for display scaling when converting user descriptions.
- Interactive mode caps GIF at 6 minutes and MP4 at 120 minutes; CLI mode has no duration cap.
- `-Silent` hides every window and error dialog; rely on the exit code and the output file.
- `-Speaker` / `-Mic` are MP4-only; passing them with GIF has no effect.
- `--help` / `-h` writes usage to the console via `AttachConsole`.
- Windows x64 only, minimum Windows 10 1703 (build 15063).

## Resources

- `scripts/launch.cmd` / `scripts/launch.ps1` — open the GUI with no arguments for interactive use.
- `scripts/record.cmd` — entry point that delegates to the wrapper with execution-policy bypass.
- `scripts/record.ps1` — wrapper exposing every public CLI parameter.
- `references/cli.md` — full CLI contract copied from the implementation.
- `assets/ScreenRecorder.exe` — bundled executable (Windows x64).
