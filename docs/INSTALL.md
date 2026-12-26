# 双麦安装与使用

[返回首页](../README.md) · [English](EN.md) · [Agent 部署](../AGENTS.md)

## 先选对入口

| 你现在的情况 | 先做 | 然后做 |
| --- | --- | --- |
| 首次安装 | Windows 运行 `install.cmd` | 转交 Mac-Pair，Mac 运行 `install.command` |
| 两边都是 1.2 | Mac 运行 `upgrade.command` | Windows 运行 `upgrade.cmd` |
| Mac 已装 1.3、Windows 仍是 1.3 或 1.3.1 | 保留 Mac | Windows 运行 `upgrade.cmd` |
| Windows 1.3.2、Mac 1.3 | 不用安装 | 直接做收音测试 |

从 [发布页](https://github.com/unefoiss/DualMic/releases/tag/v1.3.2) 的 Assets 下载对应 ZIP 和 SHA256SUMS.txt。Source code 是源码。Windows 适用 Windows 11 x64，Mac 适用 Apple 芯片和 macOS 14.2 以上。需要同一可互访的 IPv4 局域网。

**核验文件。** 在下载目录分别运行下面的命令，结果应与 SHA256SUMS.txt 对应行一致。程序没有 Windows 商业签名或 Apple 公证。遇到系统阻止时请核实来源，不要关闭安全检查。

Windows PowerShell

```powershell
Get-FileHash .\DualMic-1.3.2-Windows-x64.zip -Algorithm SHA256
```

Mac 终端

```bash
shasum -a 256 DualMic-1.3.1-Mac-arm64.zip
```

## 首次安装

### Windows 发送端

1. 插入麦克风或无线接收器。打开「设置 → 系统 → 声音 → 输入」，说话确认电平正常，然后关闭该页面。允许桌面应用访问麦克风。建议只连接一支麦克风，程序按设备名优先选 USB 麦克风。
2. 把 Windows 包完整解压，双击 **install.cmd**。它会在当前用户的 `%LOCALAPPDATA%\ShuangMai` 下生成专属配对文件、启动程序并设置登录自启。若已有安装，脚本会停止。
3. 在弹出的文件夹里，只把 **Mac-Pair 整个文件夹**私下复制到自己的 Mac，例如使用个人 U 盘。不要复制上一级同名文件。不要把密钥发到聊天、网盘公开链接或 GitHub。
4. Windows 的 AI 仍直接选择实体麦克风。右下角蓝色麦克风图标可能在「显示隐藏的图标」里。鼠标悬停或右击可查看实体麦占用、Windows 本地收音、Mac 传输。详情中保留首帧和回执数据。

### Mac 接收端

1. 从 [BlackHole 官网](https://existential.audio/blackhole/) 安装 **BlackHole 2ch**。自行确认许可和系统授权，按安装器提示重启。已有 2ch 可跳过。16ch 或 64ch 无法代替它。
2. 用访达完整解压 Mac 包。把 Windows 生成的 Mac-Pair 放到 **install.command 同一层**，保持文件夹完整。

```text
DualMic-1.3.1-Mac-arm64/
├── install.command
├── ShuangMai13
├── probe.command
├── status.command
└── Mac-Pair/
    ├── me.crt
    ├── me.key
    └── peer.crt
```

3. 双击 **install.command**。安装器检查驱动和音频回调，用现有配对文件创建当前用户的登录项。按 macOS 提示允许本地网络及入站连接。
4. 在目标 AI 的麦克风设置中选 **BlackHole 2ch**。如果 AI 只能跟随系统，就到「系统设置 → 声音 → 输入」选择它。输出保留耳机或扬声器。允许 AI 使用麦克风。设置完要关闭输入电平页面。
5. 运行目录为 `~/Library/Application Support/ShuangMai/1.3`。内部文件名沿用旧标识以兼容旧版。验证成功后妥善保管配对文件，勿留在共享位置。

## 怎么验证按需收音

- **待机**　关掉 Mac 的系统输入电平页和录音应用。Windows 托盘的 Mac 行应显示未传音。本机应用仍可能在收音，查看实体麦和 Windows 两行。其他软件直接使用同一设备时，以系统可见的收音会话为准。Mac 双击 `probe.command` 应显示 0。检测工具只观察进程，不主动录音。
- **开始**　在 Mac 的 AI 点收音并按平常节奏说“一二三四五”。进程数应大于 0，Windows 显示传送中。双麦没有额外提示音或确认按钮。只在 Windows 本机点听写，不会触发 Mac 传输。
- **结束**　最后一个应用释放输入后，进程数应回到 0。间隔三秒再试，检查是否漏字。软件静音不一定释放输入。需要确保静音时用硬件静音或退出双麦。
- **观察**　Mac 双击 `status.command`，核对首帧、启动播放、待播、丢弃及补静音。关闭窗口不影响后台。Windows 的首帧与 Mac 的首帧计时起点不同，不能相加。回执包含控制报文等待时间，不能代表完整听感延迟。

## 日常设置与排障

| 现象 | 处理办法 |
| --- | --- |
| Mac 声音偏小或偏大 | 右击 Windows 蓝色麦克风，选 Mac 原声、+6、+9 或 +12 dB。默认 +9 dB，仅调传往 Mac 的信号。 |
| 一直待机 | 用 probe.command 检查 AI 是否真的打开 BlackHole 2ch。若为负数，检查 macOS 版本和驱动。 |
| 停止听写后仍传音 | 关闭系统输入页、会议软件和浏览器录音标签。有多个读者时需全部释放。 |
| 找不到 Mac | 查 Mac 当前局域网 IPv4。Windows 右击图标选「手动填写 Mac IP」，记事本只写一个地址，保存并选「重新连接」。恢复自动发现可清除固定地址。 |
| 配对失败 | 先查两端版本。1.2 不能与 1.3 混用。确认配对来自同一次生成，检查系统时间。勿重建一侧证书。 |
| 热点波动或断连 | 检查客户端隔离。UDP 46753 用于发现，TCP 46753 用于加密传音。不要映射公网端口。可改用同一交换机测试。 |
| 开头偶尔缺失 | 双麦不预录。应用先打开输入、Windows 再唤醒硬件，采集前的声音不能恢复。观察实际首帧和听写结果。 |

## 升级、停用与回退

**升级前**　在两边都退出听写，保留旧程序和证书。仅支持标准 1.2 或 1.3 目录。Windows 会检查 `%LOCALAPPDATA%\ShuangMai` 和 `D:\Programs\ShuangMai`。Mac 1.2 升级需要唯一的原登录项。遇到多套安装先核实目录，不要覆盖。

**回退**　只在用过升级脚本后才使用对应包的 rollback.cmd 或 rollback.command。两端原来都是 1.2 时先回退 Windows，再回退 Mac。1.2 会恢复连接后持续采集的旧行为。若仅将 Windows 退回旧版 1.3 系列，Mac 仍保留 1.3。

**停用**　Windows 托盘取消登录自启后退出。Mac 首次安装版运行 stop.command，保留配对和驱动。恢复首次安装版时，在 Mac 终端运行

```bash
p="$HOME/Library/LaunchAgents/local.shuangmai.v13.plist"
cp -n "$HOME/Library/Application Support/ShuangMai/1.3/job.plist" "$p" && launchctl bootstrap "gui/$(id -u)" "$p"
```

升级版 Mac 保留旧启动项备份，需彻底停用时可先回退，再按原版本的步骤停用。卸载前切回原输入，确认不再使用、备份好认证文件后自行移走安装目录。BlackHole 独立管理。
