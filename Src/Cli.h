#pragma once

#include <string>

#include "Recorder.h"
#include "ToolBar.h"

struct CliOptions {
    bool enabled{ false };
    bool help{ false };
    bool silent{ false };
    bool speaker{ false };
    bool mic{ false };
    int delaySec{ 0 };
    int durationSec{ 0 };
    RecordFormat format{ RecordFormat::Mp4 };
    enum class RegionKind { None, Desktop, Rect } regionKind{ RegionKind::None };
    ScreenRect region{};
    std::wstring output;
};

// 解析失败返回 1；--help 返回 0 且 options.help = true。
int ParseCommandLine(const wchar_t* cmdline, CliOptions& options);

// 把录制临时文件写到命令行指定位置；成功 true。
bool WriteCliOutput(const std::wstring& tempPath, const std::wstring& outputPath);

// 命令行模式入口：静默分支不创建任何窗口，非静默分支走 MainApp::runCli。
int RunCli(const CliOptions& options);
