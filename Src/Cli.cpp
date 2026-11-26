#include "pch.h"
#include "Cli.h"
#include "MainApp.h"
#include "Recorder.h"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <shellapi.h>
#include <shlobj.h>
#include <thread>

namespace {

void EnsureStderr() {
    if (GetConsoleWindow() == nullptr && AttachConsole(ATTACH_PARENT_PROCESS)) {
        FILE* stream = nullptr;
        freopen_s(&stream, "CONOUT$", "w", stderr);
    }
}

void PrintUsage() {
    EnsureStderr();
    fwprintf(stderr, L"Usage: ScreenRecorder.exe [options]\n\n");
    fwprintf(stderr, L"  --region=x,y,w,h  录制区域（物理像素，多屏可为负；x,y 为左上角）\n");
    fwprintf(stderr, L"  --region=desktop  录制整个虚拟桌面\n");
    fwprintf(stderr, L"  --duration=N      录制时长（秒，可超过界面上限）\n");
    fwprintf(stderr, L"  --output=PATH     完整输出路径（含文件名）\n");
    fwprintf(stderr, L"  --format=mp4|gif  录制格式，默认 mp4\n");
    fwprintf(stderr, L"  --delay=N         多少秒后开始录制，默认 0\n");
    fwprintf(stderr, L"  --silent          静默录制，不显示任何窗口；错误只返回退出码\n");
    fwprintf(stderr, L"  --speaker         录制系统声音（仅 MP4）\n");
    fwprintf(stderr, L"  --mic             录制麦克风（仅 MP4）\n");
    fwprintf(stderr, L"  --help            显示帮助\n");
}

bool ParseInt(const wchar_t* s, int& out) {
    if (s == nullptr || *s == L'\0') return false;
    wchar_t* end = nullptr;
    const long v = wcstol(s, &end, 10);
    if (end == s || *end != L'\0' || v < INT_MIN || v > INT_MAX) return false;
    out = static_cast<int>(v);
    return true;
}

const wchar_t* MatchKey(const wchar_t* arg, const wchar_t* key) {
    const size_t n = wcslen(key);
    if (_wcsnicmp(arg, key, n) == 0 && arg[n] == L'=') return arg + n + 1;
    return nullptr;
}

ScreenRect ResolveRegion(const CliOptions& options) {
    if (options.regionKind == CliOptions::RegionKind::Desktop) {
        const long x = GetSystemMetrics(SM_XVIRTUALSCREEN);
        const long y = GetSystemMetrics(SM_YVIRTUALSCREEN);
        return { x, y, x + GetSystemMetrics(SM_CXVIRTUALSCREEN),
                 y + GetSystemMetrics(SM_CYVIRTUALSCREEN) };
    }
    return options.region;
}

void SleepSeconds(int seconds) {
    auto remain = std::chrono::seconds(seconds);
    while (remain.count() > 0) {
        const long long chunk = std::min<long long>(remain.count(), 3600);
        Sleep(static_cast<DWORD>(chunk) * 1000u);
        remain -= std::chrono::seconds(chunk);
    }
}

int RunSilentCli(const CliOptions& options) {
    const ScreenRect rect = ResolveRegion(options);
    Recorder recorder;
    recorder.setSilent(true);

    if (options.delaySec > 0) SleepSeconds(options.delaySec);
    recorder.start(options.format,
                   RECT{ rect.left, rect.top, rect.right, rect.bottom },
                   options.speaker, options.mic);
    SleepSeconds(options.durationSec);

    const std::wstring temp = recorder.stop();
    if (temp.empty()) return 2;
    if (!WriteCliOutput(temp, options.output)) {
        DeleteFileW(temp.c_str());
        return 3;
    }
    DeleteFileW(temp.c_str());
    return 0;
}

}  // namespace

int ParseCommandLine(const wchar_t*, CliOptions& options) {
    int argc = 0;
    // 使用完整命令行（含 argv[0]），与下面从 argc=1 开始的循环配套。
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv == nullptr) return 1;

    for (int i = 1; i < argc; ++i) {
        const wchar_t* arg = argv[i];
        if (_wcsicmp(arg, L"--help") == 0 || _wcsicmp(arg, L"-h") == 0) {
            options.help = true;
            LocalFree(argv);
            PrintUsage();
            return 0;
        }
        if (_wcsicmp(arg, L"--silent") == 0) {
            options.enabled = options.silent = true;
            continue;
        }
        if (_wcsicmp(arg, L"--speaker") == 0) {
            options.enabled = options.speaker = true;
            continue;
        }
        if (_wcsicmp(arg, L"--mic") == 0) {
            options.enabled = options.mic = true;
            continue;
        }

        if (const wchar_t* v = MatchKey(arg, L"--region")) {
            options.enabled = true;
            if (_wcsicmp(v, L"desktop") == 0) {
                options.regionKind = CliOptions::RegionKind::Desktop;
                continue;
            }
            int x = 0, y = 0, w = 0, h = 0;
            if (swscanf_s(v, L"%d,%d,%d,%d", &x, &y, &w, &h) != 4 || w <= 0 || h <= 0) {
                LocalFree(argv);
                EnsureStderr();
                fwprintf(stderr, L"Invalid --region: %ls\n", v);
                return 1;
            }
            options.regionKind = CliOptions::RegionKind::Rect;
            options.region = { x, y, x + w, y + h };
            continue;
        }
        if (const wchar_t* v = MatchKey(arg, L"--duration")) {
            options.enabled = true;
            if (!ParseInt(v, options.durationSec) || options.durationSec <= 0) {
                LocalFree(argv);
                EnsureStderr();
                fwprintf(stderr, L"Invalid --duration: %ls\n", v);
                return 1;
            }
            continue;
        }
        if (const wchar_t* v = MatchKey(arg, L"--output")) {
            options.enabled = true;
            if (*v == L'\0') {
                LocalFree(argv);
                return 1;
            }
            options.output = v;
            continue;
        }
        if (const wchar_t* v = MatchKey(arg, L"--format")) {
            options.enabled = true;
            if (_wcsicmp(v, L"mp4") == 0) options.format = RecordFormat::Mp4;
            else if (_wcsicmp(v, L"gif") == 0) options.format = RecordFormat::Gif;
            else {
                LocalFree(argv);
                EnsureStderr();
                fwprintf(stderr, L"Invalid --format: %ls\n", v);
                return 1;
            }
            continue;
        }
        if (const wchar_t* v = MatchKey(arg, L"--delay")) {
            options.enabled = true;
            if (!ParseInt(v, options.delaySec) || options.delaySec < 0) {
                LocalFree(argv);
                EnsureStderr();
                fwprintf(stderr, L"Invalid --delay: %ls\n", v);
                return 1;
            }
            continue;
        }

        LocalFree(argv);
        EnsureStderr();
        fwprintf(stderr, L"Unknown argument: %ls\n", arg);
        return 1;
    }
    LocalFree(argv);

    if (!options.enabled) return 0;
    if (options.regionKind == CliOptions::RegionKind::None ||
        options.durationSec <= 0 || options.output.empty()) {
        EnsureStderr();
        fwprintf(stderr, L"--region, --duration and --output are required.\n");
        return 1;
    }

    wchar_t full[MAX_PATH]{};
    if (GetFullPathNameW(options.output.c_str(), MAX_PATH, full, nullptr) == 0) {
        EnsureStderr();
        fwprintf(stderr, L"Invalid --output path.\n");
        return 1;
    }
    options.output = full;
    return 0;
}

bool WriteCliOutput(const std::wstring& tempPath, const std::wstring& outputPath) {
    if (tempPath.empty() || outputPath.empty()) return false;
    const size_t slash = outputPath.find_last_of(L"\\/");
    if (slash != std::wstring::npos) {
        const std::wstring dir = outputPath.substr(0, slash);
        if (!dir.empty()) {
            const int rc = SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
            if (rc != ERROR_SUCCESS && rc != ERROR_ALREADY_EXISTS) return false;
        }
    }
    return CopyFileW(tempPath.c_str(), outputPath.c_str(), TRUE) != FALSE;
}

int RunCli(const CliOptions& options) {
    if (options.help) return 0;
    if (options.silent) return RunSilentCli(options);
    MainApp app;
    return app.runCli(options);
}
