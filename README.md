# 双麦 · DualMic

**一支麦克风，两台电脑按需收音。** 麦克风插在 Windows，Mac 上的应用读取 BlackHole 2ch 时，双麦才启动 Windows 麦克风。最后一个 Mac 应用释放输入后，双麦停止传音。Windows 应用仍可独立使用麦克风。两边也可以同时听写。

**One microphone, two computers.** Your Mac requests audio from Windows only while an app is using the BlackHole 2ch input. The sender stops streaming after the last Mac reader stops. Windows apps can still use the mic locally.

[中文手动安装](docs/INSTALL.md) · [English guide](docs/EN.md) · [Agent 一键部署](AGENTS.md) · [Build & test](docs/BUILD.md) · [Release v1.3.2](https://github.com/unefoiss/DualMic/releases/tag/v1.3.2)

## 查看收音状态 / Microphone status

鼠标悬停或右击 Windows 托盘图标，查看三项状态。状态检查只读取音频会话信息，不会为检查打开麦克风。

| 项目 | 显示内容 |
| --- | --- |
| 实体麦克风 | 双麦占用、本机应用占用、两边都占用或空闲。无法核实时会明确提示。 |
| Windows 本地 | 其他应用是否正在使用双麦选中的同一支麦克风。只统计 Windows 能报告的活动会话。 |
| Mac 传输 | 区分已连接但未传音、请求收音、正在发送、断开。控制心跳不算音频。 |

Hover over or right-click the Windows tray icon. The three rows show the selected microphone, other local capture sessions and audio sent to Mac. The observer never opens an input stream. A network send does not verify playback on the Mac. Use the Windows tray for device use, including when an older Mac receiver says the mic was released.

## 下载 / Downloads

| 设备 / Platform | 安装包 / ZIP | 用途 / Role |
| --- | --- | --- |
| Windows 11 x64 | [Windows 1.3.2](https://github.com/unefoiss/DualMic/releases/download/v1.3.2/DualMic-1.3.2-Windows-x64.zip) | 发送端 · Sender |
| Apple silicon · macOS 14.2+ | [Mac 1.3.1](https://github.com/unefoiss/DualMic/releases/download/v1.3.2/DualMic-1.3.1-Mac-arm64.zip) | 接收端 · Receiver |

[SHA-256 校验文件 / Checksums](https://github.com/unefoiss/DualMic/releases/download/v1.3.2/SHA256SUMS.txt) · [BlackHole 2ch 驱动 / Driver](https://existential.audio/blackhole/)

**Windows 1.3.2 搭配 Mac 1.3.1。** Mac 已装 1.3 的用户只需升级 Windows。要在旧版 Mac 上查看修正后的文字，直接运行新 Mac 包中的 `status.command`，无需重装。1.2 与 1.3 协议不互通。安装包不需要 Python 或开发工具，程序菜单为中文。

### 第一次使用 / First installation

1. Windows 解压后运行 `install.cmd`，只把新生成的 **Mac-Pair** 文件夹私下复制到自己的 Mac。
2. Mac 装好 BlackHole 2ch，把 Mac-Pair 放在解压出的 `install.command` 旁边，双击该脚本。
3. 在 Mac 的 AI 中选 BlackHole 2ch 输入，Windows 的 AI 选实体麦克风。**关闭系统输入电平页面**，日常只点 AI 自己的收音按钮。

On Windows, extract the ZIP and run `install.cmd`. Transfer only **Mac-Pair** privately. On Mac, install BlackHole 2ch, place Mac-Pair next to `install.command` and run it. Select BlackHole 2ch as your app's input, keep the usual speakers and close the system input meter.

### 已有安装 / Upgrade

- **两端 1.2**　先在 Mac 运行 `upgrade.command`，再在 Windows 运行 `upgrade.cmd`。中间短暂断开是正常现象。保留现有配对。
- **Mac 1.3 + Windows 1.3 或 1.3.1**　只运行 Windows 的 `upgrade.cmd`。已装 1.3.2 则跳过。
- **Already paired?** Upgrade the Mac first if it is still on 1.2. Then run `upgrade.cmd` on Windows. Keep Mac 1.3. Never regenerate a working pair.

### 交给 Agent / Delegate to an agent

把下面一段发给各自电脑上的 Agent。全新安装先 Windows，旧版升级先 Mac。

> 请按 https://github.com/unefoiss/DualMic/blob/v1.3.2/AGENTS.md 在本机部署双麦。识别已有版本和角色，核对 SHA-256，保留配对及当前声音输出。空闲、开麦、关麦都要验证。不要显示或上传密钥。需要我转交 Mac-Pair、同意驱动许可或处理系统权限时告诉我。

> Follow https://github.com/unefoiss/DualMic/blob/v1.3.2/AGENTS.md on this computer. Detect its role and version, verify checksums, preserve pairing and speakers, then test idle, capture and release. Never show or upload keys. Leave private file transfer, license acceptance and OS consent to me.

## 使用与隐私 / Behavior and privacy

- Windows 右键蓝色麦克风图标，调节发往 Mac 的音量。默认 **+9 dB**，可选原声、+6、+9 或 +12 dB。本机音量不变。图标固定，悬停查看状态。
- 空闲时保留加密控制连接，不预录。点击后硬件唤醒需要时间。采集前说出的内容无法补录。10 ms 是分帧长度，不代表端到端延迟。
- 只要应用持有输入流，哪怕界面静音，也可能继续传音。系统输入电平表、浏览器和会议软件也可能触发。需要确保静音时请按硬件静音或退出发送端。
- The trigger is an **active input stream**. A muted app or the system meter can keep that stream open. No audio pre-roll or recording files. Hardware wake-up takes time. Network receipts are not end-to-end latency.
- TLS 1.3 双向验证，支持有线、Wi-Fi、热点和手动 IP。不要公开 Mac-Pair、证书或运行目录。安装包未做 Windows 商业签名或 Apple 公证。

## 源码与致谢 / Source and credits

本版源码在 [core/](core/)，由 [build.py](build.py) 构建。仓库根目录的 Go 文件、[native/](native/) 和 [pair/](pair/) 是 1.2 历史实现，不用于本次构建。Current builds use the C sources under **core/**. The older Go implementation remains available for reference.

[MIT License](LICENSE) · 本项目的局域网传音思路受 [SonoBus](https://github.com/sonosaurus/sonobus) 启发，独立实现，协议不互通。受益于早期 Mac 本地修复版的环形缓冲设计。Mbed TLS 3.6.8 按 [Apache 2.0](core/MbedTLS-LICENSE.txt) 使用。[BlackHole](https://github.com/ExistentialAudio/BlackHole) 由用户单独安装。
