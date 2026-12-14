# Screen Recorder Skill

Windows 屏幕录制技能。用自然语言说需求即可，不需要记命令行参数。

开源地址：https://github.com/xland/ScreenRecorder

整个包约 1.5 MB（录屏程序约 1.4 MB），下载安装很快。

## 能做什么

- 录整个虚拟桌面或指定矩形区域，输出 MP4 或 GIF
- MP4 可带系统声音、麦克风声音，可设置录制前延迟
- 默认静默录制（无窗口、无弹窗）；也可显示录制工具条，按 `Esc` 提前停止
- 只说“启动录屏”时，直接打开录屏窗口，由用户自己选区域、格式和保存位置

## 怎么说

- “录整个桌面 10 秒，存到 `C:\Videos\demo.mp4`”
- “把 `(100,80)` 开始、`1280x720` 的区域录成 GIF，延迟 5 秒，存到 `D:\capture.gif`”
- “录 30 秒屏幕，带系统声音和麦克风，保存为 `meeting.mp4`”
- “启动录屏” / “打开录屏窗口，我自己来”

## 需要提供的信息

录什么（整个桌面 / 矩形区域 / 某个窗口）、录多久、文件存哪。格式默认 MP4，想做 GIF 或要声音直接说。

## 限制

- 仅支持 Windows x64，最低 Windows 10 1703；不支持 macOS 或 Linux
- 区域坐标是物理像素，不是缩放后的 DIP
- GIF 不支持声音；系统声音 / 麦克风仅 MP4 有效
- 长时间录制期间命令会等待到结束，属正常现象

## 包内文件

- `SKILL.md` — 技能定义与工作流（供 AI 读取）
- `scripts/record.cmd`、`scripts/record.ps1` — 参数封装入口
- `scripts/launch.cmd`、`scripts/launch.ps1` — 打开录屏窗口（交互式模式）
- `references/cli.md` — 命令行契约
- `assets/ScreenRecorder.exe` — 录制程序
