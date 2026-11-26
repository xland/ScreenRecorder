# ScreenRecorder

<p align="center">
  <img src="./Doc/banner.png">
</p>

一款小巧、高性能的屏幕录制工具。仅支持 Windows 操作系统。

## 特性

- 仅一个exe文件，零依赖
- 体积很小：1.4MB
- 支持 GIF 与 MP4 格式
- 支持录制指定窗口，支持自选任意录制区域
- 支持录制鼠标光标
- MP4 视频支持录制系统声音、麦克风声音
- 多种命令行参数支持

## 限制

- 最低支持 Windows 10 1703（build 15063），x64
- 交互模式下 GIF 录制时长最长 6 分钟，MP4 录制时长最长 120 分钟；命令行模式可指定任意时长

## 命令

| 参数                | 说明                                                                 |
| ------------------- | -------------------------------------------------------------------- |
| `--region=x,y,w,h`  | 录制区域，`x,y` 为左上角，`w,h` 为宽高；物理像素，多屏允许负数       |
| `--region=desktop`  | 录制整个虚拟桌面                                                     |
| `--duration=N`      | 录制时长（秒），可超过交互模式上限                                   |
| `--output=PATH`     | 完整输出路径（含文件名）；父目录不存在会自动创建，已存在文件会被覆盖 |
| `--format=mp4\|gif` | 录制格式，默认 `mp4`                                                 |
| `--delay=N`         | 多少秒后开始录制，默认 `0`                                           |
| `--silent`          | 静默录制，不显示任何窗口；错误只返回退出码                           |
| `--speaker`         | 录制系统声音（仅 MP4 有效）                                          |
| `--mic`             | 录制麦克风（仅 MP4 有效）                                            |
| `--help`            | 显示帮助                                                             |

- `--region`、`--duration`、`--output` 是必填项。
- 非静默命令行模式：不显示选区和倒计时；`--delay` 结束后直接显示录制覆盖层和“结束录制”工具条，到时长自动停止，按 `Esc` 可提前停止并保存。
- 静默命令行模式：不显示任何窗口、不弹保存对话框、不弹错误框；直接写入 `--output`，错误只返回退出码。

| 退出码 | 含义           |
| ------ | -------------- |
| `0`    | 成功           |
| `1`    | 命令行参数错误 |
| `2`    | 录制失败       |
| `3`    | 保存失败       |

**示例**

```bat
ScreenRecorder.exe --region=0,0,1920,1080 --duration=10 --output=C:\Videos\demo.mp4 --format=mp4

ScreenRecorder.exe --region=desktop --duration=60 --delay=5 --output=D:\capture.gif --format=gif --silent
```

## 赞助

<table>
  <tr>
    <td align="center">
      <img alt="支付宝赞助" src="./Doc/alipay.jpg" width="160" height="160">
      <p>支付宝赞助</p>
    </td>
    <td align="center">
      <img alt="微信赞助" src="./Doc/wechat.png" width="160" height="160">
      <p>微信赞助</p>
    </td>
    <td align="center">
      <img alt="作者微信" src="./Doc/author.jpg" width="160" height="160">
      <p>作者微信</p>
    </td>
    <td align="center">
      <img alt="公众号二维码" src="./Doc/gongzhonghao.jpg" width="160" height="160">
      <p>公众号：桌面软件</p>
    </td>
  </tr>
</table>
