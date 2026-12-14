# ScreenRecorder.exe CLI contract

Source of truth: `Src/Cli.cpp` in the ScreenRecorder repository.

## Invocation

```text
ScreenRecorder.exe [options]
```

With no arguments the GUI starts. Any recognized option switches to CLI mode. `--help` / `-h` prints usage and exits 0.

## Options

| Option | Value | Default | Semantics |
| ------ | ----- | ------- | --------- |
| `--region` | `desktop` or `x,y,w,h` | required | `desktop` = whole virtual desktop (`SM_XVIRTUALSCREEN` / `SM_CXVIRTUALSCREEN`). Rectangle values are physical pixels, `x`/`y` may be negative; `w` and `h` must be > 0. |
| `--duration` | integer seconds | required | Must be > 0. Recording runs for exactly this long in CLI mode. |
| `--output` | path string | required | Full path including filename. Normalized with `GetFullPathNameW` (MAX_PATH). Parent directories are created via `SHCreateDirectoryExW`. An existing file is overwritten. |
| `--format` | `mp4` / `gif` | `mp4` | Case-insensitive. Other values are rejected. |
| `--delay` | integer seconds | `0` | Must be >= 0. Wait before recording starts. |
| `--silent` | flag | off | No windows, no dialogs, no error boxes. Errors are reported only by exit code. |
| `--speaker` | flag | off | Record system audio. MP4 only; ignored for GIF. |
| `--mic` | flag | off | Record microphone audio. MP4 only; ignored for GIF. |
| `--help`, `-h` | flag | - | Print usage to console (attaches to parent console when needed) and exit 0. |

## Parsing rules

- Arguments are case-insensitive and use `--key=value` form; flags are bare.
- Unknown arguments, malformed integers, invalid regions/formats, negative duration, negative delay, and empty output all produce exit code 1.
- Missing any of `--region`, `--duration`, `--output` produces exit code 1 with a diagnostic on stderr.
- Relative `--output` paths are resolved against the process working directory.

## Exit codes

| Code | Meaning |
| ---- | ------- |
| 0 | Success (or `--help`) |
| 1 | Command-line argument error |
| 2 | Recording failed |
| 3 | Saving the output file failed |

## Execution modes

- **Silent CLI** (`--silent`): sleeps `--delay`, starts the recorder, sleeps `--duration`, stops, writes the output file, deletes the temp file. Nothing is displayed.
- **Non-silent CLI**: no selection or countdown UI; after `--delay` the recording overlay and a "stop recording" toolbar appear. Recording stops automatically at `--duration`; `Esc` stops early and still saves.
- **GUI mode** (no options): user selects region interactively. GIF is capped at 6 minutes and MP4 at 120 minutes; CLI mode has no such cap.

## Platform

Windows x64, minimum Windows 10 1703 (build 15063). Single executable, no runtime dependencies.
