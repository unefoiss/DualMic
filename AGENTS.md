# DualMic 一键部署 · Agent deployment

[中文说明](docs/INSTALL.md) · [English](docs/EN.md) · [v1.3.2](https://github.com/unefoiss/DualMic/releases/tag/v1.3.2)

仅在用户明确请求安装或升级时运行。每台电脑各执行自己对应的部分。Do not install merely because this file is present. Run only the block for the current machine after the user has requested deployment.

**角色与顺序 / Order**

| 当前环境 / State | 操作 / Action |
| --- | --- |
| 全新 / Fresh | Windows 1.3.2 → 私下转交 Mac-Pair / private transfer → Mac 1.3.1 |
| 双端 1.2 / Both 1.2 | Mac 1.3.1 → Windows 1.3.2. 旧协议不能混用 / Temporary disconnect expected |
| Mac 已装 1.3 / Mac already 1.3 | Skip the Mac installer. Windows 1.3 / 1.3.1 → 1.3.2 only |
| 两端已是目标版本 / Up to date | 只验收，勿重装 / Verify only |

### 操作边界 / Before running

- 先告知用户安装会注册本用户登录项。Windows 托盘可关闭自启并退出，Mac 使用 stop.command。升级包可从 rollback 脚本恢复上版。Explain sign-in startup and the stop or rollback options first.
- 配对只生成一次。勿在聊天或日志中打印密钥，不上传 Mac-Pair、个人证书、运行目录或原始日志。Preserve keys. Never read them into chat, publish them or send them through untrusted channels.
- 遇到重名目录、混合安装、校验失败、驱动缺失或系统拦截先核对。不要绕过系统安全检查、调整代理或开放公网端口。Leave driver licenses and OS approvals to the user. No firewall, proxy or security-policy changes.
- 使用新的本地工作目录。Windows 必须为 x64，Mac 需要 Apple 芯片、macOS 14.2+ 及 [BlackHole 2ch](https://existential.audio/blackhole/)。软件没有商业签名或 Apple 公证。Use a clean staging folder outside the installed program and Git checkout.

## Windows · PowerShell

检查任务栏状态、登录项及目录。当前程序已经是 1.3.2 时只验收。仅在一个标准配对目录存在时运行升级。脚本使用校验过的文件比较版本，避免把 1.3 当成 1.3.2。

```powershell
$ErrorActionPreference = 'Stop'
if ($env:PROCESSOR_ARCHITECTURE -ne 'AMD64') { throw 'Use x64 PowerShell on Windows x64' }
$root = 'https://github.com/unefoiss/DualMic/releases/download/v1.3.2'
$name = 'DualMic-1.3.2-Windows-x64'
$stage = Join-Path $env:TEMP ('DualMic-' + [guid]::NewGuid())
New-Item -ItemType Directory $stage | Out-Null
Set-Location $stage
Invoke-WebRequest -UseBasicParsing "$root/SHA256SUMS.txt" -OutFile SHA256SUMS.txt
Invoke-WebRequest -UseBasicParsing "$root/$name.zip" -OutFile "$name.zip"
$hash = (Get-FileHash "$name.zip" -Algorithm SHA256).Hash.ToLowerInvariant()
if ((Get-Content SHA256SUMS.txt) -notcontains "$hash  $name.zip") { throw 'Checksum mismatch' }
Expand-Archive -LiteralPath "$name.zip" -DestinationPath .
$dirs = @(@("$env:LOCALAPPDATA\ShuangMai",'D:\Programs\ShuangMai') | Where-Object {Test-Path -LiteralPath $_})
if ($dirs.Count -gt 1) { throw 'Ambiguous installation' }
if (!$dirs.Count) {
    & ".\$name\install.cmd" --agent
    if ($LASTEXITCODE) { throw 'Install failed' }
    $d = "$env:LOCALAPPDATA\ShuangMai"
} else {
    $d = $dirs[0]
    foreach ($f in 'me.key','me.crt','peer.crt') {
        if (!(Test-Path -LiteralPath "$d\$f")) { throw 'Preserve incomplete installation for inspection' }
    }
    $installed = Join-Path $d 'ShuangMai13.exe'
    if (!(Test-Path $installed) -or (Get-FileHash $installed).Hash -ne (Get-FileHash ".\$name\ShuangMai13.exe").Hash) {
        & ".\$name\upgrade.cmd" --agent
        if ($LASTEXITCODE) { throw 'Upgrade failed' }
    }
}
Get-Process ShuangMai13 | Select-Object Id,Path
Get-Content -LiteralPath "$d\status13.txt" -Encoding UTF8
```

首次安装只转交 `%LOCALAPPDATA%\ShuangMai\Mac-Pair`，不要复制 Windows 上级目录的同名文件。无授权跨机通道时请用户私下转交。For a first install, transfer only the Mac-Pair subfolder privately. For an upgrade, keep both existing credentials.

## Mac · Bash

用原生 arm64 终端执行。首次部署时将收到的 Mac-Pair 放在下载目录或用 DM_PAIR_DIR 指定路径。已有 Mac 1.3 时不下载、不重装。If the 1.3 receiver already exists, check its status and stop here. An app that has been intentionally disabled should stay disabled.

```bash
set -euo pipefail
umask 077
base="$HOME/Library/Application Support/ShuangMai"
pairdir="${DM_PAIR_DIR:-$HOME/Downloads/Mac-Pair}"
test "$(uname -m)" = arm64
sw_vers -productVersion | awk -F. '{exit !(($1>14)||($1==14&&$2>=2))}'
test -d /Library/Audio/Plug-Ins/HAL/BlackHole2ch.driver
if [[ ! -x "$base/1.3/ShuangMai13" ]]; then
  stage="$(mktemp -d)"
  cd "$stage"
  root=https://github.com/unefoiss/DualMic/releases/download/v1.3.2
  name=DualMic-1.3.1-Mac-arm64
  curl -fsSL "$root/SHA256SUMS.txt" -o SHA256SUMS.txt
  curl -fsSL "$root/$name.zip" -o "$name.zip"
  awk -v n="$name.zip" '$2==n {print}' SHA256SUMS.txt > mac.sha256
  test "$(wc -l < mac.sha256 | tr -d ' ')" = 1
  shasum -a 256 -c mac.sha256
  ditto -x -k "$name.zip" .
  if [[ -e "$base" ]]; then
    test -x "$base/1.2/ShuangMai12"
    "./$name/upgrade.command"
  else
    for f in me.key me.crt peer.crt; do test -s "$pairdir/$f"; done
    ln -s "$pairdir" "$name/Mac-Pair"
    "./$name/install.command"
  fi
fi
launchctl print "gui/$(id -u)/local.shuangmai.v13" | grep 'state = running'
cat "$base/status13.txt"
```

## 验收 / Acceptance

1. Mac 应用选择 BlackHole 2ch 为输入，保留原扬声器。关闭系统「声音 → 输入」页面。Select BlackHole 2ch only for input. Close the input meter.
2. 观察 Windows 的 status13.txt 和 Mac 上的同名文件。Mac 待机只表示没有传音。查看 Windows 托盘的实体麦、本地、Mac 三行，区分本机收音和网络传输。An idle network link does not guarantee an idle microphone.Ask the user to start dictation, speak a short phrase, stop and repeat. Verify idle → streaming → released. Opening the Mac input meter itself can trigger audio.
3. 若常开，用 probe.command 查看输入进程数量。最后一个读者退出才释放。界面静音未必释放设备。Wait for the last reader to close. Frame length and receipt time do not measure end-to-end latency.
4. 仅报告版本、是否自启、连接状态、开关验证和未测项目。不得把连接成功当成听写验证。Report untested steps explicitly. For a failed upgrade, use the matching rollback script. Do not silently revert to continuous capture.
