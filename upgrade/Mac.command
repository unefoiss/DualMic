#!/bin/bash
set -eu
umask 077
cd "$(dirname "$0")"
apps="$HOME/Library/LaunchAgents"
base="$HOME/Library/Application Support/ShuangMai"
ver="$base/1.3"
old="$base/backup-before-1.3"
domain="gui/$(id -u)"
label="local.shuangmai.v13"
agent="$apps/$label.plist"
restore(){
 if [[ ! -f "$old/ready" ]];then echo "尚无升级备份。";return 1;fi
 launchctl bootout "$domain/$label" 2>/dev/null || true
 if [[ -f "$agent" ]];then mv "$agent" "$old/v13-off"; fi
 for saved in "$old"/*.plist; do
  [[ -f "$saved" ]] || continue
  name=$(basename "$saved")
  if [[ ! -f "$apps/$name" ]];then cp -p "$saved" "$apps/$name";fi
  launchctl bootstrap "$domain" "$apps/$name" 2>/dev/null || echo "请重新登录以启动 $name"
 done
 mv "$old" "$base/previous-$(date +%s)"
 echo "已恢复升级前的登录项和程序，配对未更改。"
}
if [[ "$(basename "$0")" == rollback.command ]];then restore; exit 0;fi
if [[ -e "$agent" || -d "$old" || -e "$ver" && ! -d "$ver" ]];then echo "已有 1.3 或未完成的升级。请先查看状态或运行回退。";exit 1;fi
for n in me.crt me.key peer.crt;do
 [[ -s "$base/$n" ]] || { echo "原目录没有找到配对，未做切换。请保留现有版本。";exit 1; }
done
if [[ ! -d /Library/Audio/Plug-Ins/HAL/BlackHole2ch.driver ]];then echo "未检测到 BlackHole 2ch。";exit 1;fi
mkdir -p "$apps" "$ver"
echo "保留原程序和证书。要恢复旧版，双击本包内的回退工具。"
for file in ShuangMai13;do
 /usr/bin/codesign --verify "./$file"
 cp -p "./$file" "$ver/$file"
 chmod 700 "$ver/$file"
done
echo "正在检查配对、输入进程检测、BlackHole 和持续回调。需要 Apple 芯片及 macOS 14.2 或更新版本。"
if ! SM_DATA="$base" "$ver/ShuangMai13" --check;then echo "预检失败，未切换原程序。";exit 1;fi
found=()
for p in "$apps"/*.plist;do
 [[ -f "$p" ]] || continue
 meta=$(/usr/bin/plutil -p "$p" 2>/dev/null || true)
 if [[ "$meta" == *"$base/1.2/ShuangMai12"* && "$meta" == *"local.shuangmai.v12"* ]];then
  found+=("$p")
 fi
done
if [[ "${#found[@]}" -ne 1 ]];then
 echo "未能唯一识别旧版登录项，未停用现有版本。需要核对旧版的启动路径。";exit 1
fi
orig="${found[0]}"
prev=$(/usr/libexec/PlistBuddy -c "Print :Label" "$orig")
[[ -n "$prev" && "$prev" != "$label" ]] || exit 1
stage="$ver/agent.xml"
cat > "$stage" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>Label</key><string>local.shuangmai.v13</string>
<key>ProgramArguments</key><array><string>BIN</string></array>
<key>EnvironmentVariables</key><dict><key>SM_DATA</key><string>BASE</string></dict>
<key>RunAtLoad</key><true/><key>KeepAlive</key><true/>
<key>ThrottleInterval</key><integer>5</integer>
<key>ProcessType</key><string>Interactive</string>
</dict></plist>
PLIST
/usr/bin/plutil -replace ProgramArguments.0 -string "$ver/ShuangMai13" "$stage"
/usr/bin/plutil -replace EnvironmentVariables.SM_DATA -string "$base" "$stage"
/usr/bin/plutil -insert StandardErrorPath -string "$ver/error.log" "$stage"
/usr/bin/plutil -lint "$stage"
mkdir "$old"
cp -p "$orig" "$old/"
touch "$old/ready"
trap 'echo "未完成切换，正在恢复原版本"; restore' EXIT
launchctl bootout "$domain/$prev" 2>/dev/null || true
mv "$orig" "$old/previous-disabled"
sleep 1
cp "$stage" "$ver/job.plist"
cp "$stage" "$agent"
launchctl bootstrap "$domain" "$agent"
echo "如有提示，请允许双麦访问本地网络并接受传入连接。"
sleep 7
launchctl print "$domain/$label" | grep -q 'state = running'
/usr/sbin/lsof -nP -iTCP:46753 -sTCP:LISTEN | grep -q ShuangMai
trap - EXIT
echo "双麦 1.3.1 已启动。请保持 AI 输入为 BlackHole 2ch。平时关闭系统声音输入页面，以免它持续申请收音。"
cat "$base/status13.txt" || true
