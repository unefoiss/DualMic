# 手动安装双麦 DualMic 1.2

先装 Windows，再装 Mac。推荐 Windows 11 x64 和 Apple 芯片 Mac。已装好且正在正常使用 1.2 的电脑不用重装。首次安装不会替换旧版目录，也不会替你接受驱动许可。

为兼容已有配对和自启配置，内部程序名和安装路径保留旧标识 `ShuangMai`。

## 先下载

在 [v1.2.0 发布页](https://github.com/unefoiss/DualMic/releases/tag/v1.2.0) 的 Assets 下载对应电脑的 ZIP 和 SHA256SUMS.txt。解压前可以在下载目录核对文件。请把下面命令的输出与校验文件同名那一行比较，不一致就停止。

Windows PowerShell

```powershell
Get-FileHash -Algorithm SHA256 .\DualMic-1.2.0-Windows-x64.zip
```

Mac 终端

```bash
shasum -a 256 DualMic-1.2.0-Mac-arm64.zip
```

程序未做 Windows 商业签名或 Apple 开发者公证。保留系统安全检查。遇到拦截，请核对来源和系统提示；若单位安全策略不允许，联系管理员。

## 第一步 · Windows 发送端

1. 把麦克风或它的 USB 接收器插在 Windows。打开「设置 → 系统 → 声音 → 输入」，说话看电平。在 Windows 的 AI 中选同一支麦克风，并允许桌面应用使用麦克风。
2. 完整解压 Windows ZIP，双击 **install.cmd**。安装到当前用户的 `%LOCALAPPDATA%\ShuangMai`，自动启动托盘程序，设置登录自启。如果看到已有安装提示，先看下方升级说明。
3. 在自动打开的文件夹里找到 **Mac-Pair**。只把这个文件夹复制到自己的 Mac，建议用个人 U 盘或已有的可信加密传输方式。不能用父目录替代。两端文件虽然同名，内容不同。
4. 右击任务栏通知区的波形图标查看状态，图标可能藏在「显示隐藏图标」里。蓝色表示待机，绿色表示正在传送。第一次未连 Mac 属正常现象。多支麦克风时程序按设备名优先选择 USB 麦克风，请以托盘显示的名称为准。

## 第二步 · Mac 接收端

1. 从 [官方页面](https://existential.audio/blackhole/) 取得 **BlackHole 2ch**。已经装好 2ch 的用户跳过。自行确认安装许可和权限，按安装器提示重启。16ch 或 64ch 不能替代 2ch。
2. 用访达完整解压 Mac ZIP，打开解压出来的目录。把上一步的 Mac-Pair 放到这里。目录应为

```text
DualMic-1.2.0-Mac-arm64/
├── install.command
├── ShuangMai12
├── audio12.dylib
├── status.command
├── stop.command
└── Mac-Pair/
    ├── me.crt
    ├── me.key
    └── peer.crt
```

3. 双击 **install.command**。程序先测试约三秒静音回调，再安装到 `~/Library/Application Support/ShuangMai`，写入当前用户登录项。按系统提示允许本地网络或入站连接。不要关闭防火墙。
4.「系统设置 → 声音 → 输入」选 **BlackHole 2ch**。「输出」保留耳机或扬声器。AI 如果有单独的输入选项也选 BlackHole 2ch，并允许 AI 使用麦克风。
5. 双击 **status.command**。显示「正在运行」或收到帧后，对着实体麦说几句话，看系统输入电平是否同步起伏。关闭状态窗口不影响后台。首次验证后妥善保管 Mac-Pair，避免留在共享目录。

## 第三步 · 验收

- 连续说话 30 秒，停顿 10 秒后继续，确认 Mac 输入电平能恢复。然后在 Windows 和 Mac 分别测试听写，再同时开启两边听写说同一句话。两边听写内容正确即可。
- 不要只看「已连接」。接收峰值代表网络数据，回调峰值代表程序交给播放队列的数据。只有 BlackHole 的系统电平和目标应用实测能验证最终收音。
- 两台电脑都登录后自动连接。网络切换可能短暂中断。关闭 Windows 发送端会停止传音。避免两台 AI 同时外放引起回声，建议戴耳机。

## 排查问题

| 现象 | 怎么查 |
|---|---|
| Windows 一直等待麦克风 | 检查实体输入、静音、桌面应用麦克风权限和独占占用。拔掉不需要的麦克风后再看托盘设备名。 |
| 自动找不到 Mac | 在 Mac「系统设置 → 网络 → 当前连接 → 详细信息 → TCP/IP」看 IPv4。右击 Windows 托盘图标 → 手动填写 Mac IP。地址变动后可点「恢复自动发现」。 |
| 手填仍连不上 | 检查是否是访客网络、客户端隔离或不同网段。接收端使用 TCP 46753，UDP 46753 用于发现。只允许两台电脑在可信局域网互访，不做公网端口映射。检查是否混用两套配对。 |
| 有回执，电平却不动 | 确认选中 2ch 输入而非输出。检查 status.command 的接收峰值和回调峰值，若回调有峰值而系统没反应，检查驱动及输入音量。 |
| 经常卡顿 | 右击托盘查看发送节奏，观察丢弃和补静音是否持续增加。用网线接同一路由器或交换机做对照。 |
| 显示 20ms | 与旧版或本地 Python 接收端连接时会退回 20ms。核对两端进程和版本，避免旧登录项占用端口。 |

## 停用、卸载和升级

**Windows 首次安装版** 在托盘取消「登录时自动启动」后选择「退出双麦」。需要恢复时运行安装目录的 ShuangMai12.exe 并重新勾选。卸载可在退出并备份配对后自行移走安装目录。

**Mac 首次安装版** 双击 stop.command 停用登录项，保留程序和配对。把系统声音输入改回原设备。要重新启用，在终端执行

```bash
p="$HOME/Library/LaunchAgents/local.shuangmai.v12.plist"
cp -n "$HOME/Library/Application Support/ShuangMai/1.2/job.plist" "$p" && launchctl bootstrap "gui/$(id -u)" "$p"
```

停用后如需卸载，可自行移走双麦的 Application Support 目录。BlackHole 由其他应用共享，如不再使用可参照[官方卸载说明](https://github.com/ExistentialAudio/BlackHole/wiki/Uninstallation)。

**旧版 1.0 或 1.1 用户** 仅适用于 Windows 原目录为 `D:\Programs\ShuangMai`、Mac 原目录为 `~/Library/Application Support/ShuangMai` 且有唯一可识别旧登录项的安装。先在 Mac 双击 legacy-update.command，验证原 Windows 连入后再在 Windows 双击 legacy-update.cmd。保留原配对与驱动。回退时先运行 Windows 的「回退旧版.cmd」，再运行 Mac 的「回退旧版.command」。如果本地修复版没有独立登录项或位置不同，请先保留能用的版本，不要强行覆盖。
