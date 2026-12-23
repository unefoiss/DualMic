# 双麦 DualMic 1.2 · 让 Agent 一键部署

[English instructions and agent prompt](docs/EN.md#install-with-an-agent) · Use only the command block for the current OS. Preserve existing pairing data and verify release checksums.

把 README 里的提示词分别交给两台电脑上的本地 Agent，先执行 Windows 部分，再执行 Mac 部分。这里的「一键」指每台电脑一次部署请求。没有经过授权的跨机文件通道时，配对文件需要用户自己转交。驱动许可和系统授权仍由用户处理。

## 部署前

1. 仅在用户明确要求安装时执行。识别系统架构。支持 Windows x64 发送、Apple Silicon Mac 接收。不要调换角色。若两端已经正常运行 1.2，只检查状态。
2. 先说明会增加本用户登录项，如何停用见 [手动说明](docs/INSTALL.md)。检查 Windows 的 `%LOCALAPPDATA%\ShuangMai`、旧目录 `D:\Programs\ShuangMai` 和登录项 ShuangMai，Mac 的 `~/Library/Application Support/ShuangMai` 和双麦 LaunchAgent。已有配对不可重建或覆盖。旧版只在用户要求升级并符合旧目录条件时走 legacy-update 脚本。
3. 从固定发布页 https://github.com/unefoiss/DualMic/releases/tag/v1.2.0 获取安装包与 SHA256SUMS.txt。下面的命令在空工作目录执行。校验不通过、系统安全拦截、已有端口冲突时停止该步，报告具体问题。不要关闭安全检查、修改系统代理或开放公网端口。

## Windows 首次部署

PowerShell，普通用户。确认正在使用的 USB 或无线麦克风有系统电平。下面脚本只安装在当前用户目录。

```powershell
$ErrorActionPreference = 'Stop'
$root = 'https://github.com/unefoiss/DualMic/releases/download/v1.2.0'
$name = 'DualMic-1.2.0-Windows-x64'
if ((Test-Path "$env:LOCALAPPDATA\ShuangMai") -or (Test-Path 'D:\Programs\ShuangMai')) { throw '已有安装，请先检查版本' }
Invoke-WebRequest "$root/SHA256SUMS.txt" -OutFile SHA256SUMS.txt
Invoke-WebRequest "$root/$name.zip" -OutFile "$name.zip"
$hash = (Get-FileHash "$name.zip" -Algorithm SHA256).Hash.ToLowerInvariant()
if ((Get-Content SHA256SUMS.txt) -notcontains "$hash  $name.zip") { throw '校验失败' }
Expand-Archive -LiteralPath "$name.zip" -DestinationPath .
& ".\$name\install.cmd" --agent
if ($LASTEXITCODE -ne 0) { throw '未安装，请查看上方说明' }
Start-Sleep 4
Get-Process ShuangMai12 | Select-Object Id,Path
Get-ItemPropertyValue HKCU:\Software\Microsoft\Windows\CurrentVersion\Run -Name ShuangMai
Get-Content "$env:LOCALAPPDATA\ShuangMai\status.txt" -Encoding UTF8
```

将 `%LOCALAPPDATA%\ShuangMai\Mac-Pair` **整个目录**用用户认可的私密方式交给目标 Mac。只有这个目录要转交。不要读取、打印或上传密钥内容，不要将 Windows 端的 me.key 交给 Mac，不要在 Mac 上重新生成证书。

## Mac 首次部署

确认已有 BlackHole 2ch，若缺少则打开 [官方安装页](https://existential.audio/blackhole/)，由用户选择 2ch 并完成安装。以下示例假定收到的文件夹位于 `~/Downloads/Mac-Pair`。若实际位置不同，只修改 pairdir。不要将证书复制到仓库。

```bash
set -eu
umask 077
root=https://github.com/unefoiss/DualMic/releases/download/v1.2.0
name=DualMic-1.2.0-Mac-arm64
pairdir="$HOME/Downloads/Mac-Pair"
test "$(uname -m)" = arm64
test ! -e "$HOME/Library/Application Support/ShuangMai"
test -d /Library/Audio/Plug-Ins/HAL/BlackHole2ch.driver
test -s "$pairdir/me.key"
test ! -e "$name"
curl -fLsS "$root/SHA256SUMS.txt" -o SHA256SUMS.txt
curl -fLsS "$root/$name.zip" -o "$name.zip"
awk -v n="$name.zip" '$2==n {print}' SHA256SUMS.txt > mac.sha256
test "$(wc -l < mac.sha256 | tr -d ' ')" = 1
shasum -a 256 -c mac.sha256
ditto -x -k "$name.zip" .
cp -R "$pairdir" "$name/Mac-Pair"
"./$name/install.command"
launchctl print "gui/$(id -u)/local.shuangmai.v12" | grep 'state = running'
cat "$HOME/Library/Application Support/ShuangMai/status.txt"
```

若有本地网络、麦克风或驱动授权提示，请用户处理。只在目标 AI 的输入中选择 BlackHole 2ch，或经用户同意把它设为系统声音输入。保留扬声器输出，说明如何还原原输入设备。

## 验收与交付

- 两端都安装后，检查 Windows 的 status.txt、timing.txt 以及 Mac 的 status.txt，至少对比两次采样。观察连接、帧长、采集峰值、回调数与补静音时长。不要把网络回执当成端到端延迟。
- 让用户在两台 AI 里各打开听写，说同一句话，检查 Mac 输入电平和听写结果。只验证了连接时要明确说明，不能声称收音已经通过。
- 交付版本、安装位置、登录自启状态、未通过项目和停用方法。排障请参照 [手动安装说明](docs/INSTALL.md)。
