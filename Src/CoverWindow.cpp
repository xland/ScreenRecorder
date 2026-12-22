#include "CoverWindow.h"

#include <commctrl.h>

CoverWindow::CoverWindow()
    : dui::Window(dui::WindowOptions{
          .title = L"ScreenRecorder", .width = 800.f, .height = 600.f,
          .frameless = true, .transparent = true,
          .center = false, .resizable = false, .doubleClickMaximize = false,
          .topmost = true, .toolWindow = true, .noActivate = true,
          .corner = dui::WindowCorner::NoRound }) {}

void CoverWindow::initWindowRects() { layer_->initWindowRects(NativeHandle()); }

bool CoverWindow::OnNcHitTest(dui::Vec2, dui::HitTestCode& hit) {
    if (!mouseThrough_) return false;
    hit = static_cast<dui::HitTestCode>(-1);   // HTTRANSPARENT，ScreenCapture 同款
    return true;
}

void CoverWindow::setMouseThrough(bool v) {
    mouseThrough_ = v;
    SetMouseThrough(v);
    // 切换穿透会带 SWP_FRAMECHANGED 重算窗口框架：重设整窗 rgn 并强制重绘遮罩，
    // 避免扩展样式变化后透明区未被遮罩覆盖/重绘而露出白底。
    coverDesktop();
}

void CoverWindow::coverDesktop() {
    SetBoundsPx(dui::Rect{ static_cast<float>(g_desktop.left), static_cast<float>(g_desktop.top),
                           static_cast<float>(g_desktop.width()), static_cast<float>(g_desktop.height()) });
    // 全屏 transparent 窗必须设整窗矩形 rgn，否则 DWM 把透明区合成成白板。
    // 新 API 收 DIP 绝对几何：物理尺寸换算回 DIP，尺寸变化由 coverDesktop 重设。
    const float s = Scale();
    SetRectRegion(dui::Rect{ 0.f, 0.f,
                             static_cast<float>(g_desktop.width()) / s,
                             static_cast<float>(g_desktop.height()) / s });
    if (layer_) layer_->refresh();   // rgn 设置会重建合成，强制重绘遮罩
}

LRESULT CALLBACK CoverWindow::hotkeySubclass(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                             UINT_PTR, DWORD_PTR ref) {
    auto* self = reinterpret_cast<CoverWindow*>(ref);
    if (msg == WM_HOTKEY && wp == 1) {
        if (self->onEscape_) self->onEscape_();
        return 0;
    }
    if (msg == WM_NCDESTROY) UnregisterHotKey(hwnd, 1);
    return DefSubclassProc(hwnd, msg, wp, lp);
}

void CoverWindow::OnCreate() {
    RegisterHotKey(NativeHandle(), 1, 0, VK_ESCAPE);
    SetWindowSubclass(NativeHandle(), &CoverWindow::hotkeySubclass, 1,
                      reinterpret_cast<DWORD_PTR>(this));
    dui::Panel* root = Root();
    root->SetStyle(dui::Style().FlexDirection(dui::FlexDirection::Column));
    layer_ = root->AddChild<SelectionLayer>(dui::Style()
        .FlexGrow(1.f).Cursor(dui::Cursor::Crosshair));
    digit_ = root->AddChild<dui::Text>(L"", dui::Style()
        .Position(dui::Position::Absolute)
        .Width(96.f).Height(96.f)
        .FontSize(48.f).Color(kWhite)
        .TextAlign(dui::TextAlign::Center));
    layer_->bindDigit(digit_);

    // 启动时序：先枚举可见窗口并用当前光标确定高亮区域，再铺满桌面让首帧绘制遮罩。
    // OnCreate 时窗口尚未显示（AddWindow 会在首帧渲染之后才 Show），因此首帧可见时
    // 已经是带高亮挖空的全屏遮罩，不会先以默认尺寸/空选区显示而闪烁。
    layer_->initWindowRects(NativeHandle());
    POINT pt{};
    if (GetCursorPos(&pt)) {
        const float s = Scale();
        layer_->highlightAt(dui::Vec2{
            static_cast<float>(pt.x - g_desktop.left) / s,
            static_cast<float>(pt.y - g_desktop.top) / s });
    }
    coverDesktop();
}

void CoverWindow::OnDpiChanged(const dui::DpiChanged&) { coverDesktop(); }
