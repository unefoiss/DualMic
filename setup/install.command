#!/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
base="$HOME/Library/Application Support/ShuangMai"
ver="$base/1.2"
apps="$HOME/Library/LaunchAgents"
agent="$apps/local.shuangmai.v12.plist"
domain="gui/$(id -u)"
echo "双麦 1.2 · 首次安装。将为当前用户开启登录自启，可用 stop.command 停用。"
if [[ -e "$base" || -e "$agent" || -e "$apps/local.shuangmai.receiver.plist" ]];then
 echo "检测到已有双麦，保留原配对并停止安装。";exit 1
fi
[[ "$(sysctl -n hw.optional.arm64 2>/dev/null || echo 0)" == 1 ]] || { echo "需要 Apple 芯片 Mac。";exit 1; }
[[ -d /Library/Audio/Plug-Ins/HAL/BlackHole2ch.driver ]] || { echo "请先安装 BlackHole 2ch，按驱动说明重启后再运行。";exit 1; }
for f in me.key me.crt peer.crt;do
 [[ -s "Mac-Pair/$f" ]] || { echo "请把 Windows 生成的 Mac-Pair 文件夹放在本脚本旁边。";exit 1; }
done
for f in ShuangMai12 audio12.dylib;do /usr/bin/codesign --verify "$f";done
echo "检查配对文件和 BlackHole 回调，约需三秒。"
SM_DATA="$PWD/Mac-Pair" ./ShuangMai12 --check || { echo "检查没有通过。请确认驱动已加载，且配对文件完整。";exit 1; }
mkdir -p "$apps" "$HOME/Library/Application Support"
mkdir "$base"
mkdir "$ver"
for f in me.key me.crt peer.crt;do /usr/bin/install -m 600 "Mac-Pair/$f" "$base/$f";done
for f in ShuangMai12 audio12.dylib;do /usr/bin/install -m 700 "$f" "$ver/$f";done
cat > "$ver/job.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>Label</key><string>local.shuangmai.v12</string>
<key>ProgramArguments</key><array><string>BIN</string></array>
<key>EnvironmentVariables</key><dict><key>SM_DATA</key><string>BASE</string></dict>
<key>RunAtLoad</key><true/><key>KeepAlive</key><true/>
<key>ThrottleInterval</key><integer>5</integer>
<key>ProcessType</key><string>Interactive</string>
</dict></plist>
PLIST
/usr/bin/plutil -replace ProgramArguments.0 -string "$ver/ShuangMai12" "$ver/job.plist"
/usr/bin/plutil -replace EnvironmentVariables.SM_DATA -string "$base" "$ver/job.plist"
/usr/bin/plutil -insert StandardErrorPath -string "$ver/error.log" "$ver/job.plist"
/usr/bin/plutil -lint "$ver/job.plist"
cp "$ver/job.plist" "$agent"
launchctl bootstrap "$domain" "$agent"
sleep 4
launchctl print "$domain/local.shuangmai.v12" | grep 'state = running' >/dev/null || { echo "启动失败，请查看 error.log 和系统提示。";exit 1; }
cat "$base/status.txt" || true
echo "在系统设置 → 声音 → 输入选择 BlackHole 2ch。输出保留耳机或扬声器。"
