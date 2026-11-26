#include "MainApp.h"
#include "Cli.h"

#include "DUI/Core/Dispatcher.h"
#include <algorithm>
#include <cstdio>
#include <dwmapi.h>

namespace {

std::wstring defaultFileName(const wchar_t* ext) {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t name[48];
    swprintf_s(name, L"%04u%02u%02u%02u%02u%02u%03u.%s",
        static_cast<unsigned>(st.wYear), static_cast<unsigned>(st.wMonth),
        static_cast<unsigned>(st.wDay), static_cast<unsigned>(st.wHour),
        static_cast<unsigned>(st.wMinute), static_cast<unsigned>(st.wSecond),
        static_cast<unsigned>(st.wMilliseconds), ext);
    return name;
}

}  // namespace

int MainApp::effectiveDuration() const noexcept {
    return cliDurationSec_ > 0 ? cliDurationSec_ : Recorder::limitSeconds(format_);
}

void MainApp::onSelectionDone(ScreenRect rect) {
    selection_ = rect;
    cover_.layer()->setLocked(true);          // 停止高亮吸附
    cover_.layer()->setStage(SelectionLayer::Stage::Adjust);
    cover_.layer()->setSelection(rect);
    // 未开始录制前整窗接收鼠标（可调整选区），不穿透。
    ToolBar* tb = &toolbar_;
    tb->showSetting();
    tb->position(rect);
    tb->show();
}

void MainApp::onCancel() {
    if (dialogOpen_) return;   // 保存对话框里的 Esc 交给对话框自己处理
    if (cliMode_) {
        if (recorder_.isRecording()) onStop();
        else app_.Quit(0);
        return;
    }
    recorder_.stop();
    app_.Quit(0);
}

void MainApp::onStart() {
    if (!cover_.layer()->hasRect() || recorder_.isRecording()) return;
    selection_ = cover_.layer()->selection();   // 同步调整后的选区
    toolbar_.hide();
    cover_.layer()->setStage(SelectionLayer::Stage::Countdown);
    cover_.setMouseThrough(true);             // 开始录制后整窗鼠标穿透，工具栏由独立窗口接收
    // 宿主不设 WDA_EXCLUDEFROMCAPTURE：ScreenCapture 也避免对整屏窗口用这个标记，
    // DXGI 桌面复制会把它整块摘空；四块纱在录制区外，裁剪本来就取不到。
    countdown_ = 3;
    cover_.layer()->setCountdown(countdown_);
    countdownTimer_ = cover_.SetTimer(1000, [this] { onCountdownTick(); });
}

void MainApp::onCountdownTick() {
    --countdown_;
    if (countdown_ > 0) {
        cover_.layer()->setCountdown(countdown_);
        return;
    }
    cover_.KillTimer(countdownTimer_);
    countdownTimer_ = 0;
    cover_.layer()->setStage(SelectionLayer::Stage::Recording);
    // 覆盖层全程保留：四块纱持续绘制；录制裁剪只在选区内，纱不会进成品；
    // 鼠标穿透也一直保持。

    elapsed_ = 0;
    ToolBar* tb = &toolbar_;
    tb->showRecording(0, effectiveDuration());
    tb->position(selection_);
    tb->show();

    // 清掉的倒计时数字要等下一轮 RenderFrame 提交、DWM 合成完成后才从屏幕消失。
    // Drain 在渲染之前，故投递两次：第一次在本轮 Drain（渲染前）执行并再投第二次，
    // 第二次在下一轮 Drain（上一轮已 Present）执行，DwmFlush 等合成结束后才抓屏。
    const RECT recordRect{ selection_.left, selection_.top, selection_.right, selection_.bottom };
    const RecordFormat format = format_;
    const bool useSpeaker = format == RecordFormat::Mp4 && useSpeaker_;
    const bool useMic = format == RecordFormat::Mp4 && useMic_;
    dui::Dispatcher::Shared().Post([this, recordRect, format, useSpeaker, useMic] {
        dui::Dispatcher::Shared().Post([this, recordRect, format, useSpeaker, useMic] {
            DwmFlush();
            recorder_.start(format, recordRect, useSpeaker, useMic);
            recordTimer_ = cover_.SetTimer(1000, [this] { onRecordTick(); });
        });
    });
}

void MainApp::onRecordTick() {
    ++elapsed_;
    toolbar_.updateTimer(elapsed_, effectiveDuration());
    if (elapsed_ >= effectiveDuration()) onStop();
}

void MainApp::onStop() {
    toolbar_.hide();   // 点击后立即收起工具条，随后等编码收尾并弹保存对话框
    if (recordTimer_) { cover_.KillTimer(recordTimer_); recordTimer_ = 0; }
    const std::wstring path = recorder_.stop();
    if (cliMode_) finishCli(path);
    else saveAndFinish(path);
}

void MainApp::saveAndFinish(const std::wstring& tempPath) {
    if (tempPath.empty()) {
        app_.Quit(0);
        return;
    }
    static const dui::FileTypeFilter mp4Filters[] = { { L"MP4 视频", L"*.mp4" } };
    static const dui::FileTypeFilter gifFilters[] = { { L"GIF 动图", L"*.gif" } };
    const bool isMp4 = format_ == RecordFormat::Mp4;
    const std::wstring defaultName = defaultFileName(isMp4 ? L"mp4" : L"gif");
    // 只给文件名，不设目录：Common Item Dialog 自己会沿用上次使用的目录。

    dialogOpen_ = true;
    auto result = cover_.SaveFile(dui::SaveFileOptions{
        .title = L"保存录制",
        .initialPath = defaultName.c_str(),
        .filters = isMp4 ? std::span<const dui::FileTypeFilter>(mp4Filters)
                         : std::span<const dui::FileTypeFilter>(gifFilters),
        .defaultExtension = isMp4 ? L"mp4" : L"gif" });
    dialogOpen_ = false;
    if (result.IsOk()) {
        CopyFileW(tempPath.c_str(), result.Value().c_str(), FALSE);
    }
    DeleteFileW(tempPath.c_str());
    app_.Quit(0);
}

void MainApp::beginCliRecording() {
    if (delayTimer_) { cover_.KillTimer(delayTimer_); delayTimer_ = 0; }

    cover_.layer()->setLocked(true);
    cover_.layer()->setSelection(selection_);
    cover_.layer()->setStage(SelectionLayer::Stage::Recording);
    cover_.coverDesktop();
    cover_.setMouseThrough(true);
    cover_.Show();

    toolbar_.showRecording(0, effectiveDuration());
    toolbar_.position(selection_);
    toolbar_.show();

    const RECT recordRect{ selection_.left, selection_.top, selection_.right, selection_.bottom };
    recorder_.start(format_, recordRect, useSpeaker_, useMic_);
    recordTimer_ = cover_.SetTimer(1000, [this] { onRecordTick(); });
}

void MainApp::finishCli(const std::wstring& tempPath) {
    if (tempPath.empty()) {
        app_.Quit(2);
        return;
    }
    if (!WriteCliOutput(tempPath, cliOutput_)) {
        DeleteFileW(tempPath.c_str());
        app_.Quit(3);
        return;
    }
    DeleteFileW(tempPath.c_str());
    app_.Quit(0);
}

int MainApp::runCli(const CliOptions& options) {
    cliMode_ = true;
    cliOutput_ = options.output;
    cliDurationSec_ = options.durationSec;
    format_ = options.format;
    useSpeaker_ = options.speaker;
    useMic_ = options.mic;

    const dui::Rect virtualBounds = dui::Screen::VirtualBounds();
    g_desktop = {
        static_cast<long>(virtualBounds.x), static_cast<long>(virtualBounds.y),
        static_cast<long>(virtualBounds.Right()), static_cast<long>(virtualBounds.Bottom()) };
    if (options.regionKind == CliOptions::RegionKind::Desktop) {
        selection_ = g_desktop;
    } else {
        selection_ = options.region;
    }

    if (!app_.AddWindow(cover_)) return 1;
    cover_.coverDesktop();
    if (!app_.AddWindow(toolbar_)) return 1;
    toolbar_.excludeFromCapture();
    toolbar_.setHost(this);
    toolbar_.SetTopmost(true);
    cover_.setOnEscape([this] { onCancel(); });
    cover_.Hide();
    toolbar_.Hide();

    if (options.delaySec > 0) {
        delayTimer_ = app_.SetTimer(options.delaySec * 1000, [this] { beginCliRecording(); });
    } else {
        beginCliRecording();
    }
    return app_.Run();
}

int MainApp::run() {
    // 必须在任何窗口创建前初始化：coverDesktop() 首次读取 g_desktop。
    const dui::Rect virtualBounds = dui::Screen::VirtualBounds();
    g_desktop = {
        static_cast<long>(virtualBounds.x), static_cast<long>(virtualBounds.y),
        static_cast<long>(virtualBounds.Right()), static_cast<long>(virtualBounds.Bottom()) };

    if (!app_.AddWindow(cover_)) return 1;
    cover_.coverDesktop();
    if (!app_.AddWindow(toolbar_)) return 1;
    toolbar_.Hide();
    toolbar_.excludeFromCapture();
    toolbar_.setHost(this);
    toolbar_.SetTopmost(true);   // 独立窗口压在覆盖层之上，接收工具栏鼠标
    cover_.setOnEscape([this] { onCancel(); });
    cover_.layer()->setOnSelected([this](ScreenRect r) { onSelectionDone(r); });
    cover_.layer()->setOnAdjust([this](bool begin) {
        ToolBar* tb = &toolbar_;
        if (begin) {
            tb->hide();                         // 调整期间隐藏工具条
        } else {
            selection_ = cover_.layer()->selection();
            tb->position(selection_);           // 重新定位
            tb->show();
        }
    });
    cover_.layer()->setOnCancel([this] { onCancel(); });
    cover_.initWindowRects();
    return app_.Run();
}
