# 双麦 · DualMic

**简体中文** · [English guide](docs/EN.md) · [Install with an agent](docs/EN.md#install-with-an-agent)

Share one microphone between a Windows PC and an Apple silicon Mac on your local network. Both apps can listen at the same time.

**把一支麦克风插在 Windows 上，让同一局域网里的 Mac 同时收音。** 两边的 AI、听写和会议软件各自选择输入设备。想对哪一台说话，就在那台电脑上打开收音。不用移动鼠标到另一块屏幕，也不用来回切换麦克风。

[下载 1.2.0](https://github.com/unefoiss/DualMic/releases/tag/v1.2.0) · [手动安装](docs/INSTALL.md) · [让 Agent 部署](AGENTS.md) · [源码构建和测试](docs/BUILD.md) · [故障排查](docs/INSTALL.md#排查问题)

```text
USB 或无线麦克风接收器
        │
    Windows ──────────────────► Windows 上的 AI（实体麦克风）
        │
        └── 局域网加密传输 ──► Mac 的 BlackHole 2ch ──► Mac 上的 AI
```

| 在哪台电脑上 | 要下载的文件 | 首次运行 |
| --- | --- | --- |
| Windows 11 x64 | [Windows 安装包](https://github.com/unefoiss/DualMic/releases/download/v1.2.0/DualMic-1.2.0-Windows-x64.zip) | 完整解压，双击 `install.cmd`，生成专属的 `Mac-Pair` |
| Apple 芯片 Mac | [Mac 安装包](https://github.com/unefoiss/DualMic/releases/download/v1.2.0/DualMic-1.2.0-Mac-arm64.zip) | 先装 [BlackHole 2ch](https://existential.audio/blackhole/)，把 `Mac-Pair` 放到 `install.command` 旁，再双击该脚本 |

[下载 SHA-256 校验值](https://github.com/unefoiss/DualMic/releases/download/v1.2.0/SHA256SUMS.txt)。Release 里的两个安装包都不需要 Python、Go 或编译器。GitHub 的 Source code 供开发者使用。

## 给 Agent 的一句话

将下面这段分别发给 Windows 和 Mac 上能操作本机的 Agent，先 Windows 后 Mac。详细步骤见 [AGENTS.md](AGENTS.md)。

> 请按 https://github.com/unefoiss/DualMic/blob/v1.2.0/AGENTS.md 在这台电脑部署双麦 1.2.0。先识别系统和已有安装，核对发布包 SHA-256，保留已有配对，配置登录自启并检查连接。不要上传密钥或修改默认扬声器。需要我转交配对文件、确认驱动许可或系统授权时，请明确告诉我该做哪一步。

## 使用边界

- 单向传输，Windows 发送，Mac 接收。仅支持一对设备。Windows 休眠或退出双麦后，Mac 无法继续使用这支麦克风。
- 支持网线、Wi-Fi 和热点。使用私有 IPv4，设备须能互访。自动发现失败时，可在 Windows 托盘手填 Mac 地址。
- 双端 1.2 使用 10 毫秒音频帧，兼容旧协议时为 20 毫秒。帧长和网络回执都不能代表实际收音延迟。
- **连接期间双麦持续传音**，即使 AI 暂停听写。双麦不保存录音，应用收到的声音由该应用自行处理。需要隐私时请硬件静音或退出发送端。
- 配对采用 TLS 1.3 双向证书验证。请勿公开 `Mac-Pair`、`me.key`、证书、日志或安装后的目录。报告问题时只贴脱敏的版本、现象和计数。

## 致谢和许可

局域网实时音频共享的思路参考了 [SonoBus](https://github.com/sonosaurus/sonobus)。双麦独立实现采集、传输与播放，未引入 SonoBus 源码，与其协议不互通。Mac 音频模块延续了本项目早期本地修复版的环形缓冲和持续播放设计。

本项目原创代码使用 [MIT License](LICENSE)。[BlackHole](https://github.com/ExistentialAudio/BlackHole) 是独立安装的虚拟音频驱动，不随包分发。Go、systray、purego、x/sys 和 dbus 等依赖的许可见 [licenses](licenses/)。
