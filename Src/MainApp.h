#pragma once

#include "DUI/DUI.h"
#include "Recorder.h"
#include "CoverWindow.h"
#include "ToolBar.h"

struct CliOptions;

// 主应用：启动进选区态，选好后弹工具栏，录制完成弹保存对话框。
class MainApp final {
public:
    int run();
    int runCli(const CliOptions& options);

    RecordFormat format() const noexcept { return format_; }
    bool useSpeaker() const noexcept { return useSpeaker_; }
    bool useMic() const noexcept { return useMic_; }
    void setFormat(RecordFormat f) noexcept { format_ = f; }
    void setSpeaker(bool on) noexcept { useSpeaker_ = on; }
    void setMic(bool on) noexcept { useMic_ = on; }

    void onSelectionDone(ScreenRect rect);
    void onCancel();
    void onStart();
    void onStop();

private:
    void onCountdownTick();
    void onRecordTick();
    void saveAndFinish(const std::wstring& tempPath);
    void beginCliRecording();
    void finishCli(const std::wstring& tempPath);
    int effectiveDuration() const noexcept;

    dui::App app_;
    CoverWindow cover_;
    ToolBar toolbar_;
    Recorder recorder_;
    ScreenRect selection_{};
    RecordFormat format_{ RecordFormat::Mp4 };
    bool useSpeaker_{ false }, useMic_{ false }, dialogOpen_{ false }, cliMode_{ false };
    unsigned countdownTimer_{ 0 }, recordTimer_{ 0 }, delayTimer_{ 0 };
    int countdown_{ 0 }, elapsed_{ 0 }, cliDurationSec_{ 0 };
    std::wstring cliOutput_;
};
